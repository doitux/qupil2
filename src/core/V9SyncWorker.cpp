// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9SyncWorker.h"

#include "V9BatchEnvelopeCodec.h"
#include "V9HistoryContextProvider.h"
#include "V9ReceiveService.h"
#include "Database.h"
#include "Store.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

constexpr int kBatchSize = 2000;

bool validText(const QString &text)
{
    return !text.isEmpty() && text.trimmed() == text;
}

} // namespace

V9SyncWorker::V9SyncWorker(Store *store, RemoteFolder *remote, QByteArray groupKey,
                           V9BatchTransportPayload::ExpectedContext expected, QString root)
    : m_store(store)
    , m_groupKey(std::move(groupKey))
    , m_expected(std::move(expected))
    , m_adapter(remote, store, m_groupKey, m_expected, std::move(root))
{
}

V9SyncWorker::Result V9SyncWorker::sync()
{
    Result result;
    const auto reject = [&result](Status status, Reason reason, const QString &error) {
        result.status = status;
        result.reason = reason;
        result.error = error;
        return result;
    };

    if (!m_store)
        return reject(Status::Rejected, Reason::InvalidArgument, u"The V9 sync worker has no store."_s);
    Database *db = m_store->database();
    if (!db)
        return reject(Status::Rejected, Reason::InvalidArgument, u"The V9 sync worker has no local database."_s);
    if (db->schemaVersion() != V9HistoryGate::SchemaVersion) {
        return reject(Status::Rejected, Reason::DatabaseNotV9,
                      u"The local database is not an opened V9 schema."_s);
    }
    if (m_groupKey.size() != V9BatchTransportPayload::KeySize)
        return reject(Status::Rejected, Reason::InvalidKey, u"The V9 group key must be 32 bytes."_s);

    const auto context = V9HistoryContextProvider::read(*db);
    if (!context.loaded)
        return reject(Status::Rejected, Reason::ContextRejected, context.error);
    if (context.context.state != V9HistoryGate::State::V9Active) {
        return reject(Status::Rejected, Reason::ContextRejected,
                      u"The local V9 context is not in the active receive state."_s);
    }
    if (context.context.groupId != m_expected.groupId
        || context.context.historyId != m_expected.historyId
        || context.context.baselineId != m_expected.baselineId) {
        return reject(Status::Rejected, Reason::ContextMismatch,
                      u"The local V9 context does not match the expected group, history or baseline."_s);
    }

    // A read failure must not look like an empty change log.
    {
        QSqlQuery probe(db->connection());
        if (!probe.exec(u"SELECT 1 FROM change_log LIMIT 1"_s))
            return reject(Status::Error, Reason::LocalReadFailed, probe.lastError().text());
    }

    const auto validateOrigins = [&](const VersionVector &versions) {
        for (auto it = versions.cbegin(); it != versions.cend(); ++it) {
            if (it.value() <= 0)
                continue;
            if (context.context.closedV8Origins.contains(it.key())
                || !context.context.activeOrigins.contains(it.key())) {
                return Reason::UnexpectedOrigin;
            }
        }
        return Reason::None;
    };
    if (const Reason reason = validateOrigins(m_store->versionVector()); reason != Reason::None) {
        return reject(Status::Rejected, reason,
                      u"A closed or unknown origin has active change log rows."_s);
    }

    // Receive before uploading, so conflicts in visible remote files stop the run
    // before any new local content is published.
    const auto received = m_adapter.receiveAll();
    result.remoteFiles = received.files;
    result.receivedPackets = received.packetsAccepted;
    result.appliedChanges = received.changesApplied;
    if (!received.ok) {
        switch (received.reason) {
        case V9BatchFileAdapter::Reason::Conflict:
            return reject(Status::Conflict, Reason::Conflict, received.error);
        case V9BatchFileAdapter::Reason::ContextMismatch:
            return reject(Status::Rejected, Reason::ContextMismatch, received.error);
        case V9BatchFileAdapter::Reason::InvalidContext:
            return reject(Status::Rejected, Reason::ContextRejected, received.error);
        case V9BatchFileAdapter::Reason::InvalidKey:
            return reject(Status::Rejected, Reason::InvalidKey, received.error);
        default:
            return reject(Status::Error, Reason::ReceiveFailed, received.error);
        }
    }

    const VersionVector afterReceive = m_store->versionVector();
    if (const Reason reason = validateOrigins(afterReceive); reason != Reason::None) {
        return reject(Status::Rejected, reason,
                      u"A received change has a closed or unknown origin."_s);
    }

    QStringList origins = context.context.activeOrigins.values();
    std::sort(origins.begin(), origins.end());

    // Collect all actual local log rows before uploading anything. A version
    // vector alone is not a coverage proof.
    QList<QPair<QString, QList<Change>>> local;
    for (const QString &origin : std::as_const(origins)) {
        const qint64 maxSeq = afterReceive.value(origin, 0);
        if (maxSeq == 0)
            continue;
        qint64 afterSeq = 0;
        qint64 lastSeq = 0;
        QList<Change> changes;
        while (afterSeq < maxSeq) {
            const QList<Change> batch = m_store->changesOf(origin, afterSeq, kBatchSize);
            if (batch.isEmpty()) {
                return reject(Status::Error, Reason::LocalReadFailed,
                              u"Local change rows are incomplete for origin %1."_s.arg(origin));
            }
            for (const Change &change : batch) {
                if (change.origin != origin || change.seq <= afterSeq) {
                    return reject(Status::Error, Reason::LocalReadFailed,
                                  u"A local change log row is inconsistent."_s);
                }
                if (change.seq != lastSeq + 1) {
                    return reject(Status::Error, Reason::SequenceGap,
                                  u"The active V9 history has an unexplained sequence gap for origin %1."_s.arg(origin));
                }
                if (change.schema != V9HistoryGate::SchemaVersion) {
                    return reject(Status::Rejected, Reason::UnexpectedSchema,
                                  u"A local active change does not have schema origin 9."_s);
                }
                lastSeq = change.seq;
                changes.append(change);
            }
            const qint64 batchLast = batch.last().seq;
            if (batchLast <= afterSeq || batchLast > maxSeq) {
                return reject(Status::Error, Reason::LocalReadFailed,
                              u"The local change log does not match its version vector."_s);
            }
            afterSeq = batchLast;
        }
        if (afterSeq != maxSeq) {
            return reject(Status::Error, Reason::LocalReadFailed,
                          u"The local change log is incomplete for origin %1."_s.arg(origin));
        }
        local.append({ origin, changes });
    }

    const QByteArray hashKey = V9BatchTransportPayload::hashKeyForGroupKey(m_groupKey);
    if (hashKey.isEmpty())
        return reject(Status::Rejected, Reason::InvalidKey, u"The V9 group key must be 32 bytes."_s);

    struct BuiltBatch
    {
        V9HistoryGate::Packet packet;
        QByteArray hash;
    };
    QList<BuiltBatch> batches;
    for (const auto &[origin, changes] : std::as_const(local)) {
        for (int offset = 0; offset < changes.size(); offset += kBatchSize) {
            BuiltBatch built;
            built.packet.formatVersion = V9HistoryGate::FormatVersion;
            built.packet.schemaVersion = V9HistoryGate::SchemaVersion;
            built.packet.groupId = m_expected.groupId;
            built.packet.historyId = m_expected.historyId;
            built.packet.baselineId = m_expected.baselineId;
            built.packet.changes = changes.mid(offset, kBatchSize);
            V9BatchEnvelopeCodec::Reason codecReason = V9BatchEnvelopeCodec::Reason::None;
            QString codecError;
            built.hash = V9BatchEnvelopeCodec::contentHash(built.packet, hashKey, &codecReason, &codecError);
            if (built.hash.isEmpty()) {
                return reject(Status::Error, Reason::EncodingFailed,
                              codecError.isEmpty() ? u"Could not encode a local V9 batch."_s : codecError);
            }
            batches.append(built);
        }
    }

    QSet<QByteArray> published;
    for (const QByteArray &hash : received.verifiedContentHashes)
        published.insert(hash);

    for (const BuiltBatch &built : std::as_const(batches)) {
        if (published.contains(built.hash)) {
            ++result.existingBatches;
            continue;
        }
        const auto uploaded = m_adapter.upload(built.packet);
        if (!uploaded.ok) {
            result.status = Status::Error;
            result.reason = Reason::UploadFailed;
            result.error = uploaded.error;
            return result;
        }
        if (uploaded.contentHash != built.hash) {
            result.status = Status::Error;
            result.reason = Reason::UploadFailed;
            result.error = u"The uploaded V9 batch has an unexpected content hash."_s;
            return result;
        }
        published.insert(built.hash);
        ++result.uploadedBatches;
    }

    result.status = Status::Ok;
    result.reason = Reason::None;
    result.error.clear();
    return result;
}

QString V9SyncWorker::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid worker argument"_s;
    case Reason::InvalidKey: return u"invalid group key"_s;
    case Reason::DatabaseNotV9: return u"database is not V9"_s;
    case Reason::ContextRejected: return u"local V9 context rejected"_s;
    case Reason::ContextMismatch: return u"group, history or baseline mismatch"_s;
    case Reason::UnexpectedOrigin: return u"unexpected or closed origin has active changes"_s;
    case Reason::UnexpectedSchema: return u"unexpected schema origin in local changes"_s;
    case Reason::LocalReadFailed: return u"could not read the local change log completely"_s;
    case Reason::SequenceGap: return u"unexplained sequence gap in the active V9 history"_s;
    case Reason::ReceiveFailed: return u"remote receive failed"_s;
    case Reason::Conflict: return u"same origin and sequence has different content"_s;
    case Reason::UploadFailed: return u"remote upload failed"_s;
    case Reason::EncodingFailed: return u"could not encode a local batch"_s;
    }
    return u"unknown sync worker failure"_s;
}

} // namespace Qupil
