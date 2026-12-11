// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9Baseline.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QIODevice>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>

#include <algorithm>

#include "Database.h"
#include "Schema.h"
#include "Store.h"
#include "V9BaselineInitializer.h"

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

std::function<void()> s_captureHook;

bool addBlock(QCryptographicHash &hash, const QByteArray &data)
{
    QByteArray length;
    QDataStream stream(&length, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << quint32(data.size());
    if (stream.status() != QDataStream::Ok)
        return false;
    hash.addData(length);
    hash.addData(data);
    return true;
}

bool addInt(QCryptographicHash &hash, qint64 value)
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << value;
    return stream.status() == QDataStream::Ok && addBlock(hash, bytes);
}

bool addValue(QCryptographicHash &hash, const QVariant &value)
{
    if (value.isNull())
        return addBlock(hash, QByteArrayLiteral("n"));
    switch (value.typeId()) {
    case QMetaType::Int:
    case QMetaType::LongLong:
    case QMetaType::UInt:
    case QMetaType::ULongLong:
        return addBlock(hash, QByteArrayLiteral("i") + QByteArray::number(value.toLongLong()));
    case QMetaType::Double:
        return addBlock(hash, QByteArrayLiteral("d") + QByteArray::number(value.toDouble(), 'g', 17));
    default:
        return addBlock(hash, QByteArrayLiteral("s") + value.toString().toUtf8());
    }
}

bool addChange(QCryptographicHash &hash, const Change &change, int schema)
{
    return addBlock(hash, QByteArrayLiteral("held"))
           && addBlock(hash, change.origin.toUtf8())
           && addInt(hash, change.seq)
           && addInt(hash, change.time)
           && addBlock(hash, change.entity.toUtf8())
           && addBlock(hash, change.rowId.toUtf8())
           && addBlock(hash, Store::encodeFields(change.fields).toUtf8())
           && addInt(hash, schema);
}

bool isHeldBack(const Change &change, int schema)
{
    const EntityDef *def = Schema::entityForVersion(change.entity, schema);
    if (!def)
        return true;
    for (auto it = change.fields.cbegin(); it != change.fields.cend(); ++it)
        if (!def->hasField(it.key()))
            return true;
    return false;
}

QStringList sortedOrigins(const VersionVector &versions)
{
    QStringList origins = versions.keys();
    std::sort(origins.begin(), origins.end());
    return origins;
}

} // namespace

bool V9Baseline::Snapshot::valid() const
{
    return value.isValid() && schemaVersion >= 1 && syncFormat >= 1 && dataDigest.size() == 32
           && value.dataHash == dataDigest;
}

std::optional<V9Baseline::Snapshot> V9Baseline::capture(Store &store, QString *error)
{
    Database *db = store.database();
    if (!db || !db->isOpen()) {
        if (error)
            *error = u"the database is not open"_s;
        return std::nullopt;
    }
    const int schema = db->schemaVersion();
    if (schema < 1) {
        if (error)
            *error = u"the database schema is unknown"_s;
        return std::nullopt;
    }

    // A read transaction gives every SELECT the same SQLite snapshot. Without
    // it, a concurrent writer could produce a mixture of two states.
    if (!db->transaction()) {
        if (error)
            *error = u"the baseline read transaction could not start"_s;
        return std::nullopt;
    }
    const auto fail = [&](const QString &message) -> std::optional<V9Baseline::Snapshot> {
        db->rollback();
        if (error)
            *error = message;
        return std::nullopt;
    };

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!addBlock(hash, QByteArrayLiteral("qupil-v9-baseline-v2"))
        || !addInt(hash, schema)
        || !addInt(hash, schema >= 9 ? 3 : 2))
        return fail(u"the baseline digest could not be built"_s);
    // V9 devices also bind the archived V8 history that produced their active
    // origins. Two devices with the same visible rows but different old
    // histories must not look identical.
    if (schema >= 9 && !db->meta(V9BaselineInitializer::BaselineHashKey).isEmpty()) {
        if (!addBlock(hash, QByteArrayLiteral("v8-baseline"))
            || !addBlock(hash, db->meta(V9BaselineInitializer::BaselineHashKey).toUtf8()))
            return fail(u"the baseline digest could not be built"_s);
    }

    Snapshot snapshot;
    snapshot.schemaVersion = schema;
    snapshot.syncFormat = schema >= 9 ? 3 : 2;
    snapshot.versions = store.versionVector();
    if (s_captureHook)
        s_captureHook();

    const QList<EntityDef> entities = Schema::entitiesForVersion(schema);
    for (const EntityDef &entity : entities) {
        if (!addBlock(hash, QByteArrayLiteral("entity")) || !addBlock(hash, entity.name.toUtf8()))
            return fail(u"the baseline digest could not be built"_s);
        QStringList columns { u"id"_s };
        columns += entity.fieldNames();
        columns << u"deleted"_s;
        QSqlQuery q(db->connection());
        if (!q.exec(u"SELECT %1 FROM %2 ORDER BY id"_s.arg(columns.join(u", "_s), entity.name)))
            return fail(q.lastError().text());
        while (q.next()) {
            if (!addBlock(hash, QByteArrayLiteral("row")))
                return fail(u"the baseline digest could not be built"_s);
            for (int i = 0; i < columns.size(); ++i) {
                if (!addBlock(hash, columns.at(i).toUtf8()) || !addValue(hash, q.value(i)))
                    return fail(u"the baseline digest could not be built"_s);
            }
        }
    }

    // Changes that this schema cannot show are not in the entity rows. They
    // still belong to the synchronized state and must affect the baseline.
    {
        const bool v9 = schema >= 9;
        QSqlQuery q(db->connection());
        const QString sql = v9
            ? u"SELECT c.origin, c.seq, c.time, c.entity, c.row_id, c.data, c.schema "
              "FROM change_log c ORDER BY c.origin, c.seq"_s
            : u"SELECT c.origin, c.seq, c.time, c.entity, c.row_id, c.data "
              "FROM change_log c ORDER BY c.origin, c.seq"_s;
        if (!q.exec(sql))
            return fail(q.lastError().text());
        int held = 0;
        while (q.next()) {
            Change change;
            change.origin = db->originId(q.value(0).toInt());
            change.seq = q.value(1).toLongLong();
            change.time = q.value(2).toLongLong();
            change.entity = q.value(3).toString();
            change.rowId = q.value(4).toString();
            change.fields = Store::decodeFields(q.value(5).toString());
            change.schema = v9 ? q.value(6).toInt() : Change::SchemaUnknown;
            if (!isHeldBack(change, schema))
                continue;
            if (!addChange(hash, change, change.schema))
                return fail(u"the baseline digest could not be built"_s);
            ++held;
        }
        if (!addInt(hash, held))
            return fail(u"the baseline digest could not be built"_s);
    }

    snapshot.dataDigest = hash.result();
    snapshot.value.dataHash = snapshot.dataDigest;
    snapshot.value.versionVectorHash = EpochBaseline::hashVersionVector(snapshot.versions);
    snapshot.value.schemaVersion = schema;
    if (!snapshot.valid())
        return fail(u"the baseline snapshot is incomplete"_s);
    if (!db->commit())
        return fail(u"the baseline read transaction could not be committed"_s);
    return snapshot;
}

V9Baseline::Comparison V9Baseline::preflight(const QString &localDevice, const Snapshot &local,
                                             const QMap<QString, Snapshot> &peers,
                                             const QStringList &expectedDevices)
{
    Comparison result;
    if (localDevice.isEmpty() || !local.valid() || expectedDevices.isEmpty()
        || !expectedDevices.contains(localDevice)) {
        result.status = Status::Invalid;
        result.error = u"the local baseline or expected device set is incomplete"_s;
        return result;
    }
    QSet<QString> seen;
    for (const QString &device : expectedDevices) {
        if (device.isEmpty() || seen.contains(device)) {
            result.status = Status::Invalid;
            result.error = u"the expected device set is invalid"_s;
            return result;
        }
        seen.insert(device);
    }

    for (const QString &device : expectedDevices) {
        if (device == localDevice)
            continue;
        const auto it = peers.constFind(device);
        if (it == peers.cend() || !it->valid()) {
            result.missing << device;
            continue;
        }
        if (it->dataDigest != local.dataDigest || it->value.versionVectorHash != local.value.versionVectorHash
            || it->schemaVersion != local.schemaVersion || it->syncFormat != local.syncFormat)
            result.different << device;
    }
    std::sort(result.missing.begin(), result.missing.end());
    std::sort(result.different.begin(), result.different.end());

    if (!result.missing.isEmpty()) {
        result.status = Status::Missing;
        result.error = u"not every expected device has published its baseline"_s;
    } else if (!result.different.isEmpty()) {
        result.status = Status::Different;
        result.error = u"the expected devices are not on the same baseline"_s;
    } else {
        result.status = Status::Equal;
    }
    return result;
}

void V9Baseline::setCaptureHookForTest(std::function<void()> hook)
{
    s_captureHook = std::move(hook);
}

QString V9Baseline::statusText(Status status)
{
    switch (status) {
    case Status::Equal: return u"equal baselines"_s;
    case Status::Missing: return u"missing peer baseline"_s;
    case Status::Different: return u"different baseline"_s;
    case Status::Invalid: return u"invalid baseline input"_s;
    }
    return u"unknown"_s;
}

} // namespace Qupil
