// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BatchFileAdapter.h"

#include "V9BatchEnvelopeCodec.h"
#include "V9ReceiveService.h"
#include "Crypto.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

constexpr int kMaxUploadAttempts = 8;
constexpr int kMaxOriginLength = 128;

bool safeRoot(const QString &root)
{
    if (root.isEmpty() || root.startsWith(u'/') || root.endsWith(u'/') || root.contains(u'\\'))
        return false;
    const QStringList parts = root.split(u'/');
    for (const QString &part : parts) {
        if (part.isEmpty() || part == u"."_s || part == u".."_s)
            return false;
        for (const QChar c : part)
            if (c.unicode() < 0x20)
                return false;
    }
    return true;
}

bool validText(const QString &text)
{
    return !text.isEmpty() && text.trimmed() == text;
}

bool safeOrigin(const QString &origin)
{
    static const QRegularExpression pattern(u"^[A-Za-z0-9_-]{1,128}$"_s);
    return origin.size() <= kMaxOriginLength && pattern.match(origin).hasMatch();
}

struct ParsedName
{
    qint64 first = 0;
    qint64 last = 0;
    QByteArray hash;
    QString uploadId;
};

bool parseFileName(const QString &name, ParsedName *parsed, QString *error)
{
    static const QRegularExpression pattern(u"^([0-9]+)_([0-9]+)_([0-9a-f]{64})_([0-9a-f]{32})\\.bin$"_s);
    const QRegularExpressionMatch match = pattern.match(name);
    if (!match.hasMatch()) {
        *error = u"A V9 batch file name has an invalid form."_s;
        return false;
    }
    bool firstOk = false;
    bool lastOk = false;
    const qint64 first = match.captured(1).toLongLong(&firstOk);
    const qint64 last = match.captured(2).toLongLong(&lastOk);
    if (!firstOk || !lastOk || first <= 0 || last < first
        || match.captured(1) != QString::number(first) || match.captured(2) != QString::number(last)) {
        *error = u"A V9 batch file name has an invalid sequence range."_s;
        return false;
    }
    const QByteArray hash = QByteArray::fromHex(match.captured(3).toLatin1());
    if (hash.size() != V9BatchTransportPayload::HashSize) {
        *error = u"A V9 batch file name has an invalid content hash."_s;
        return false;
    }
    parsed->first = first;
    parsed->last = last;
    parsed->hash = hash;
    parsed->uploadId = match.captured(4);
    return true;
}

QString fileName(qint64 first, qint64 last, const QByteArray &hash, const QString &uploadId)
{
    return QString::number(first) + u'_' + QString::number(last) + u'_'
           + QString::fromLatin1(hash.toHex()) + u'_' + uploadId + u".bin"_s;
}

QString changeKey(const QString &origin, qint64 seq)
{
    return origin + QChar(0) + QString::number(seq);
}

} // namespace

V9BatchFileAdapter::V9BatchFileAdapter(RemoteFolder *remote, Store *store, QByteArray groupKey,
                                       V9BatchTransportPayload::ExpectedContext expected, QString root)
    : m_remote(remote)
    , m_store(store)
    , m_groupKey(std::move(groupKey))
    , m_expected(std::move(expected))
    , m_root(std::move(root))
{
}

V9BatchFileAdapter::UploadResult V9BatchFileAdapter::upload(const V9HistoryGate::Packet &packet)
{
    UploadResult result;
    const auto reject = [&result](Reason reason, const QString &error) {
        result.ok = false;
        result.reason = reason;
        result.error = error;
        return result;
    };

    if (!m_remote)
        return reject(Reason::InvalidArgument, u"The V9 file adapter has no remote folder."_s);
    if (m_groupKey.size() != V9BatchTransportPayload::KeySize)
        return reject(Reason::InvalidKey, u"The V9 group key must be 32 bytes."_s);
    if (!safeRoot(m_root))
        return reject(Reason::InvalidPath, u"The configured V9 root path is invalid."_s);
    if (packet.groupId != m_expected.groupId || packet.historyId != m_expected.historyId
        || packet.baselineId != m_expected.baselineId) {
        return reject(Reason::ContextMismatch, u"The packet does not match the expected local V9 context."_s);
    }
    if (packet.changes.isEmpty())
        return reject(Reason::InvalidPacket, u"The V9 batch contains no changes."_s);

    QString origin = packet.changes.first().origin;
    qint64 first = packet.changes.first().seq;
    qint64 last = first;
    for (const Change &change : std::as_const(packet.changes)) {
        if (change.origin != origin || change.seq <= 0)
            return reject(Reason::InvalidPacket, u"A V9 file batch must contain one origin with positive sequences."_s);
        first = std::min(first, change.seq);
        last = std::max(last, change.seq);
    }
    if (!safeOrigin(origin))
        return reject(Reason::InvalidPath, u"The V9 origin is not a safe path segment."_s);

    const auto sealed = V9BatchTransportPayload::seal(packet, m_groupKey);
    if (!sealed.ok) {
        Reason reason = Reason::InvalidPacket;
        switch (sealed.reason) {
        case V9BatchTransportPayload::Reason::InvalidKey: reason = Reason::InvalidKey; break;
        case V9BatchTransportPayload::Reason::InvalidContext: reason = Reason::InvalidContext; break;
        case V9BatchTransportPayload::Reason::TooLarge: reason = Reason::WriteFailed; break;
        default: reason = Reason::InvalidPacket; break;
        }
        return reject(reason, sealed.error);
    }

    const QString base = m_root + u"/changes/"_s + origin;
    if (!m_remote->makeFolder(m_root) || !m_remote->makeFolder(m_root + u"/changes"_s)
        || !m_remote->makeFolder(base)) {
        return reject(Reason::WriteFailed, m_remote->lastError());
    }

    QString path;
    for (int attempt = 0; attempt < kMaxUploadAttempts; ++attempt) {
        const QString uploadId = QString::fromLatin1(Crypto::randomBytes(16).toHex());
        const QString candidate = base + u'/' + fileName(first, last, sealed.contentHash, uploadId);
        const auto existing = m_remote->read(candidate);
        if (existing)
            continue;   // never blindly overwrite an existing path
        if (!m_remote->lastErrorWasNotFound())
            return reject(Reason::ReadFailed, m_remote->lastError());
        path = candidate;
        break;
    }
    if (path.isEmpty())
        return reject(Reason::WriteFailed, u"Could not find a free V9 upload path."_s);

    if (!m_remote->write(path, sealed.bytes))
        return reject(Reason::WriteFailed, m_remote->lastError());

    const auto stored = m_remote->read(path);
    if (!stored)
        return reject(Reason::WriteUnconfirmed, u"The V9 batch was not readable after writing."_s);
    if (*stored != sealed.bytes)
        return reject(Reason::WriteUnconfirmed, u"The stored V9 batch differs from the written bytes."_s);

    const auto verified = V9BatchTransportPayload::open(*stored, m_groupKey, m_expected);
    if (!verified.ok || verified.contentHash != sealed.contentHash) {
        return reject(Reason::WriteUnconfirmed,
                      verified.ok ? u"The stored V9 batch has the wrong content hash."_s
                                  : verified.error);
    }

    result.ok = true;
    result.reason = Reason::None;
    result.error.clear();
    result.path = path;
    result.contentHash = sealed.contentHash;
    return result;
}

V9BatchFileAdapter::ReceiveResult V9BatchFileAdapter::receiveAll()
{
    ReceiveResult result;
    const auto reject = [&result](Reason reason, const QString &error) {
        result.ok = false;
        result.reason = reason;
        result.error = error;
        return result;
    };

    if (!m_remote || !m_store)
        return reject(Reason::InvalidArgument, u"The V9 file adapter needs a remote folder and a store."_s);
    if (m_groupKey.size() != V9BatchTransportPayload::KeySize)
        return reject(Reason::InvalidKey, u"The V9 group key must be 32 bytes."_s);
    if (!safeRoot(m_root))
        return reject(Reason::InvalidPath, u"The configured V9 root path is invalid."_s);
    if (!validText(m_expected.groupId) || !validText(m_expected.historyId)
        || !validText(m_expected.baselineId)) {
        return reject(Reason::InvalidContext, u"The expected local V9 context is invalid."_s);
    }

    struct Entry
    {
        QString path;
        V9HistoryGate::Packet packet;
        QByteArray contentHash;
    };
    QList<Entry> entries;
    QHash<QString, QByteArray> seen;

    const QString changesPath = m_root + u"/changes"_s;
    const auto origins = m_remote->list(changesPath);
    if (!origins)
        return reject(Reason::ListFailed, m_remote->lastError());

    for (const QString &originEntry : *origins) {
        if (!originEntry.endsWith(u'/'))
            return reject(Reason::InvalidPath, u"Unexpected file directly under the V9 changes root."_s);
        const QString origin = originEntry.chopped(1);
        if (!safeOrigin(origin))
            return reject(Reason::InvalidPath, u"A V9 origin directory is not a safe path segment."_s);

        const QString originPath = changesPath + u'/' + origin;
        const auto files = m_remote->list(originPath);
        if (!files)
            return reject(Reason::ListFailed, m_remote->lastError());
        for (const QString &file : *files) {
            if (file.endsWith(u'/'))
                return reject(Reason::InvalidFilename, u"A nested directory is not a V9 batch file."_s);
            ParsedName parsed;
            if (!parseFileName(file, &parsed, &result.error))
                return reject(Reason::InvalidFilename, result.error);

            const QString path = originPath + u'/' + file;
            const auto data = m_remote->read(path);
            if (!data)
                return reject(Reason::ReadFailed, u"A listed V9 batch file could not be read."_s);

            const auto opened = V9BatchTransportPayload::open(*data, m_groupKey, m_expected);
            if (!opened.ok) {
                Reason reason = Reason::DecodeFailed;
                switch (opened.reason) {
                case V9BatchTransportPayload::Reason::InvalidKey: reason = Reason::InvalidKey; break;
                case V9BatchTransportPayload::Reason::InvalidContext: reason = Reason::InvalidContext; break;
                case V9BatchTransportPayload::Reason::ContextMismatch: reason = Reason::ContextMismatch; break;
                case V9BatchTransportPayload::Reason::CryptoFailed: reason = Reason::CryptoFailed; break;
                case V9BatchTransportPayload::Reason::HashMismatch: reason = Reason::HashMismatch; break;
                default: reason = Reason::DecodeFailed; break;
                }
                return reject(reason, opened.error);
            }
            if (opened.contentHash != parsed.hash)
                return reject(Reason::FilenameMismatch, u"The V9 file name does not match the payload hash."_s);
            if (opened.packet.changes.isEmpty())
                return reject(Reason::InvalidFilename, u"A V9 batch file contains no changes."_s);

            qint64 minSeq = opened.packet.changes.first().seq;
            qint64 maxSeq = minSeq;
            for (const Change &change : std::as_const(opened.packet.changes)) {
                if (change.origin != origin)
                    return reject(Reason::FilenameMismatch, u"A V9 change does not match the origin in its path."_s);
                minSeq = std::min(minSeq, change.seq);
                maxSeq = std::max(maxSeq, change.seq);
            }
            if (minSeq != parsed.first || maxSeq != parsed.last)
                return reject(Reason::FilenameMismatch, u"The V9 file name does not cover the contained sequences."_s);

            for (const Change &change : std::as_const(opened.packet.changes)) {
                Reason hashReason = Reason::None;
                QString hashError;
                const QByteArray changeDigest = changeHash(change, &hashReason, &hashError);
                if (changeDigest.isEmpty())
                    return reject(hashReason == Reason::Conflict ? Reason::Conflict : Reason::InvalidPacket,
                                  hashError);
                const QString key = changeKey(change.origin, change.seq);
                if (seen.contains(key)) {
                    if (seen.value(key) != changeDigest) {
                        return reject(Reason::Conflict,
                                      u"Two V9 files contain different content for the same origin and sequence."_s);
                    }
                } else {
                    seen.insert(key, changeDigest);
                }

                // Compare with an already stored local change of the same active origin.
                const QList<Change> local = m_store->changesOf(change.origin, change.seq - 1, 1);
                if (!local.isEmpty() && local.first().seq == change.seq) {
                    Reason localReason = Reason::None;
                    QString localError;
                    const QByteArray localDigest = changeHash(local.first(), &localReason, &localError);
                    if (localDigest.isEmpty() || localDigest != changeDigest) {
                        return reject(Reason::Conflict,
                                      u"A stored local change contradicts the same origin and sequence in the V9 file."_s);
                    }
                }
            }

            entries.append(Entry { path, opened.packet, opened.contentHash });
            result.verifiedContentHashes.append(opened.contentHash);
            result.files++;
        }
    }

    result.ok = true;
    result.reason = Reason::None;
    result.error.clear();
    for (const Entry &entry : std::as_const(entries)) {
        const auto received = V9ReceiveService::receive(*m_store, entry.packet);
        if (received.status != V9ReceiveService::Status::Applied) {
            result.ok = false;
            result.reason = Reason::ApplyFailed;
            result.error = received.error;
            return result;
        }
        ++result.packetsAccepted;
        result.changesApplied += received.applied;
    }
    return result;
}

QByteArray V9BatchFileAdapter::changeHash(const Change &change, Reason *reason, QString *error) const
{
    const auto reject = [reason, error](Reason value, const QString &text) {
        if (reason)
            *reason = value;
        if (error)
            *error = text;
        return QByteArray();
    };
    const QByteArray hashKey = V9BatchTransportPayload::hashKeyForGroupKey(m_groupKey);
    if (hashKey.isEmpty())
        return reject(Reason::InvalidKey, u"The V9 group key must be 32 bytes."_s);

    V9HistoryGate::Packet one;
    one.formatVersion = V9HistoryGate::FormatVersion;
    one.schemaVersion = V9HistoryGate::SchemaVersion;
    one.groupId = m_expected.groupId;
    one.historyId = m_expected.historyId;
    one.baselineId = m_expected.baselineId;
    one.changes = { change };
    V9BatchEnvelopeCodec::Reason codecReason = V9BatchEnvelopeCodec::Reason::None;
    QString codecError;
    const QByteArray digest = V9BatchEnvelopeCodec::contentHash(one, hashKey, &codecReason, &codecError);
    if (digest.isEmpty()) {
        if (codecReason == V9BatchEnvelopeCodec::Reason::InvalidKey)
            return reject(Reason::InvalidKey, codecError);
        return reject(Reason::InvalidPacket, codecError);
    }
    if (reason)
        *reason = Reason::None;
    if (error)
        error->clear();
    return digest;
}

QString V9BatchFileAdapter::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid adapter argument"_s;
    case Reason::InvalidKey: return u"invalid group key"_s;
    case Reason::InvalidContext: return u"invalid expected local context"_s;
    case Reason::InvalidPacket: return u"invalid V9 packet"_s;
    case Reason::InvalidPath: return u"invalid V9 file path"_s;
    case Reason::InvalidFilename: return u"invalid V9 batch file name"_s;
    case Reason::ListFailed: return u"could not list V9 files"_s;
    case Reason::ReadFailed: return u"could not read a V9 file"_s;
    case Reason::ContextMismatch: return u"group, history or baseline mismatch"_s;
    case Reason::CryptoFailed: return u"authenticated payload failed"_s;
    case Reason::DecodeFailed: return u"canonical payload decode failed"_s;
    case Reason::HashMismatch: return u"content hash mismatch"_s;
    case Reason::FilenameMismatch: return u"file name does not match content"_s;
    case Reason::Conflict: return u"same origin and sequence has different content"_s;
    case Reason::WriteFailed: return u"could not write the V9 batch"_s;
    case Reason::WriteUnconfirmed: return u"written V9 batch could not be verified"_s;
    case Reason::ApplyFailed: return u"V9 receive service failed"_s;
    }
    return u"unknown file adapter failure"_s;
}

} // namespace Qupil
