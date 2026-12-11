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

bool EpochQuarantine::append(int sourceEpoch, const QList<Change> &changes, QString *error)
{
    if (sourceEpoch < 0) {
        if (error)
            *error = u"the quarantined stream number is invalid"_s;
        return false;
    }
    QSet<QString> known;
    for (const Batch &entry : std::as_const(m_batches)) {
        for (const Change &change : entry.changes)
            known.insert(change.origin + u'#' + QString::number(change.seq));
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
        if (known.contains(key)) {
            // A repeated change is harmless. The same sequence number with
            // different content is a conflict and must stay visible.
            for (const Batch &entry : std::as_const(m_batches)) {
                for (const Change &existing : entry.changes) {
                    if (existing.origin != change.origin || existing.seq != change.seq)
                        continue;
                    if (existing.time != change.time || existing.entity != change.entity
                        || existing.rowId != change.rowId || existing.fields != change.fields) {
                        m_conflict = true;
                        m_conflictText = u"the old stream contains two different changes with the same sequence number"_s;
                        if (error)
                            *error = m_conflictText;
                        return false;
                    }
                }
            }
            continue;
        }
        known.insert(key);
        added.changes << change;
    }
    if (!added.changes.isEmpty())
        m_batches << added;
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
    return QJsonDocument(QJsonObject { { u"v"_s, FormatVersion }, { u"batches"_s, batches } })
        .toJson(QJsonDocument::Compact);
}

std::optional<EpochQuarantine> EpochQuarantine::decode(const QByteArray &data, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != FormatVersion) {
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
