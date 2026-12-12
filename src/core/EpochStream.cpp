// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "EpochStream.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>

#include <algorithm>

#include "FolderSync.h"

using namespace Qt::StringLiterals;

namespace Qupil {

QString EpochStreamLayout::prefixForEpoch(int epoch) const
{
    if (epoch <= 0)
        return {};
    return u"epochs/%1"_s.arg(epoch);
}

EpochStreamRouter::EpochStreamRouter(int activeEpoch)
    : m_activeEpoch(std::max(0, activeEpoch))
{
}

EpochStreamDecision EpochStreamRouter::classify(int sourceEpoch) const
{
    if (sourceEpoch == m_activeEpoch)
        return EpochStreamDecision::ApplyActive;
    if (sourceEpoch < m_activeEpoch)
        return EpochStreamDecision::QuarantineLegacy;
    return EpochStreamDecision::RejectFuture;
}

QString EpochStreamRouter::decisionText(EpochStreamDecision decision)
{
    switch (decision) {
    case EpochStreamDecision::ApplyActive: return u"apply to the active stream"_s;
    case EpochStreamDecision::QuarantineLegacy: return u"keep in quarantine, do not apply"_s;
    case EpochStreamDecision::RejectFuture: return u"reject a stream that is not active here"_s;
    }
    return u"unknown"_s;
}

namespace {

QString changePayload(const Change &change)
{
    return QString::fromLatin1(SyncFormat::encode({ change }).toBase64());
}

std::optional<Change> changeFromPayload(const QJsonValue &value)
{
    if (!value.isString())
        return std::nullopt;
    const QByteArray payload = QByteArray::fromBase64(value.toString().toLatin1());
    const auto changes = SyncFormat::decode(payload);
    if (!changes || changes->size() != 1)
        return std::nullopt;
    return changes->first();
}

} // namespace

bool EpochQuarantine::append(int sourceEpoch, const QList<Change> &changes, QString *error)
{
    if (sourceEpoch < 0) {
        if (error)
            *error = u"the quarantined stream number is invalid"_s;
        return false;
    }
    QMap<QString, Change> known;
    for (const Batch &entry : std::as_const(m_batches)) {
        for (const Change &change : entry.changes)
            known.insert(change.origin + u'#' + QString::number(change.seq), change);
    }

    Batch added;
    added.sourceEpoch = sourceEpoch;
    added.receivedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    for (const Change &change : changes) {
        if (change.origin.isEmpty() || change.seq <= 0) {
            if (error)
                *error = u"a quarantined change has no origin or sequence number"_s;
            return false;
        }
        const QString key = change.origin + u'#' + QString::number(change.seq);
        const auto existing = known.constFind(key);
        if (existing != known.cend()) {
            if (existing->time == change.time && existing->entity == change.entity
                && existing->rowId == change.rowId && existing->fields == change.fields)
                continue;   // the same change was already seen
            m_conflictText = u"the old stream contains two different changes with the same sequence number"_s;
            bool alreadyRecorded = false;
            for (const Conflict &recorded : std::as_const(m_conflicts)) {
                if (recorded.existing.origin == existing->origin && recorded.existing.seq == existing->seq
                    && recorded.incoming.time == change.time && recorded.incoming.entity == change.entity
                    && recorded.incoming.rowId == change.rowId && recorded.incoming.fields == change.fields) {
                    alreadyRecorded = true;
                    break;
                }
            }
            if (!alreadyRecorded) {
                m_conflicts << Conflict {
                    sourceEpoch,
                    QDateTime::currentDateTimeUtc().toString(Qt::ISODate),
                    *existing,
                    change,
                    m_conflictText,
                };
            }
            if (!added.changes.isEmpty())
                m_batches << added;
            if (error)
                *error = m_conflictText;
            return false;
        }
        known.insert(key, change);
        added.changes << change;
    }
    if (!added.changes.isEmpty())
        m_batches << added;
    return true;
}

bool EpochQuarantine::appendAndSave(const QString &path, int sourceEpoch,
                                     const QList<Change> &changes, QString *error)
{
    QString appendError;
    const bool appended = append(sourceEpoch, changes, &appendError);
    QString saveError;
    const bool saved = save(path, &saveError);
    if (!saved) {
        if (error)
            *error = saveError.isEmpty() ? u"the epoch quarantine could not be saved"_s
                                         : saveError;
        return false;
    }
    if (!appended) {
        if (error)
            *error = appendError.isEmpty() ? u"the epoch quarantine rejected a change"_s
                                            : appendError;
        return false;
    }
    return true;
}

int EpochQuarantine::storedChanges() const
{
    int count = 0;
    for (const Batch &entry : m_batches)
        count += int(entry.changes.size());
    return count;
}

QByteArray EpochQuarantine::encode() const
{
    QJsonArray batches;
    for (const Batch &entry : m_batches) {
        batches.append(QJsonObject {
            { u"epoch"_s, entry.sourceEpoch },
            { u"receivedAt"_s, entry.receivedAt },
            { u"payload"_s, QString::fromLatin1(SyncFormat::encode(entry.changes).toBase64()) },
        });
    }
    QJsonArray conflicts;
    for (const Conflict &conflict : m_conflicts) {
        conflicts.append(QJsonObject {
            { u"epoch"_s, conflict.sourceEpoch },
            { u"receivedAt"_s, conflict.receivedAt },
            { u"existing"_s, changePayload(conflict.existing) },
            { u"incoming"_s, changePayload(conflict.incoming) },
            { u"reason"_s, conflict.reason },
        });
    }
    return QJsonDocument(QJsonObject { { u"v"_s, FormatVersion }, { u"batches"_s, batches },
                                       { u"conflicts"_s, conflicts } })
        .toJson(QJsonDocument::Compact);
}

std::optional<EpochQuarantine> EpochQuarantine::decode(const QByteArray &data, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    const int version = document.object().value(u"v"_s).toInt();
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || (version != 1 && version != FormatVersion)) {
        if (error)
            *error = u"the epoch quarantine is malformed"_s;
        return std::nullopt;
    }
    EpochQuarantine quarantine;
    for (const QJsonValue &value : document.object().value(u"batches"_s).toArray()) {
        const QJsonObject object = value.toObject();
        const int epoch = object.value(u"epoch"_s).toInt(-1);
        const QByteArray payload = QByteArray::fromBase64(object.value(u"payload"_s).toString().toLatin1());
        const auto changes = SyncFormat::decode(payload);
        if (epoch < 0 || !changes) {
            if (error)
                *error = u"the epoch quarantine contains an unreadable batch"_s;
            return std::nullopt;
        }
        Batch entry;
        entry.sourceEpoch = epoch;
        entry.receivedAt = object.value(u"receivedAt"_s).toString();
        entry.changes = *changes;
        quarantine.m_batches << entry;
    }
    for (const QJsonValue &value : document.object().value(u"conflicts"_s).toArray()) {
        const QJsonObject object = value.toObject();
        const auto existing = changeFromPayload(object.value(u"existing"_s));
        const auto incoming = changeFromPayload(object.value(u"incoming"_s));
        if (!existing || !incoming || object.value(u"epoch"_s).toInt(-1) < 0) {
            if (error)
                *error = u"the epoch quarantine contains an unreadable conflict"_s;
            return std::nullopt;
        }
        Conflict conflict;
        conflict.sourceEpoch = object.value(u"epoch"_s).toInt();
        conflict.receivedAt = object.value(u"receivedAt"_s).toString();
        conflict.existing = *existing;
        conflict.incoming = *incoming;
        conflict.reason = object.value(u"reason"_s).toString();
        quarantine.m_conflicts << conflict;
        quarantine.m_conflictText = conflict.reason;
    }
    return quarantine;
}

bool EpochQuarantine::save(const QString &path, QString *error) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QByteArray data = encode();
    if (file.write(data) != data.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

std::optional<EpochQuarantine> EpochQuarantine::load(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.exists())
        return EpochQuarantine();
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return std::nullopt;
    }
    return decode(file.readAll(), error);
}

} // namespace Qupil
