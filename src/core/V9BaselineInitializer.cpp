// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BaselineInitializer.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QIODevice>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>

#include <algorithm>

#include "Database.h"
#include "Ids.h"
#include "V9HistoryContextProvider.h"
#include "V9HistoryGate.h"

using namespace Qt::StringLiterals;

namespace Qupil {

const QString V9BaselineInitializer::ChangeArchiveTable = u"v8_change_archive"_s;
const QString V9BaselineInitializer::BaselineHashKey = u"v9_baseline_hash"_s;

namespace {

V9BaselineInitializer::Result failure(V9BaselineInitializer::Reason reason, const QString &error)
{
    V9BaselineInitializer::Result result;
    result.reason = reason;
    result.error = error;
    return result;
}

bool addHashField(QCryptographicHash &hash, const QByteArray &value)
{
    QByteArray length;
    QDataStream stream(&length, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << quint32(value.size());
    if (stream.status() != QDataStream::Ok)
        return false;
    hash.addData(length);
    hash.addData(value);
    return true;
}

bool addHashInt(QCryptographicHash &hash, qint64 value)
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << value;
    return stream.status() == QDataStream::Ok && addHashField(hash, bytes);
}

bool validText(const QString &text)
{
    return !text.isEmpty() && text.trimmed() == text && !text.contains(u'\n')
           && !text.contains(u'\r');
}

} // namespace

V9BaselineInitializer::Result V9BaselineInitializer::initialize(
    Database &db, const V8MigrationArchive::Result &archiveProof, const Options &options)
{
    if (db.schemaVersion() != V9HistoryGate::SchemaVersion)
        return failure(Reason::DatabaseNotV9, u"The test copy is not an opened V9 schema."_s);
    if (db.meta(u"schema_version"_s) != QString::number(V9HistoryGate::SchemaVersion))
        return failure(Reason::DatabaseNotV9, u"The stored schema version is not V9."_s);

    // A second initialisation or a database that already contains V9 history
    // must never be treated as a fresh V8 baseline.
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT COUNT(*) FROM meta WHERE key LIKE 'v9_%'"_s) || !q.next())
            return failure(Reason::HistoryReadFailed, q.lastError().text());
        if (q.value(0).toInt() != 0)
            return failure(Reason::AlreadyInitialized, u"The V9 context is already initialized."_s);
        q.finish();
    }
    if (db.connection().tables().contains(ChangeArchiveTable))
        return failure(Reason::AlreadyInitialized, u"The V8 history archive already exists."_s);

    if (!validText(options.groupId) || !validText(options.historyId))
        return failure(Reason::InvalidOptions, u"Group and history id must be non-empty."_s);
    if (!options.baselineId.isEmpty() && !validText(options.baselineId))
        return failure(Reason::InvalidOptions, u"The baseline id is invalid."_s);

    if (!archiveProof.ok || !archiveProof.archiveVerified || !archiveProof.restoreVerified)
        return failure(Reason::ArchiveProofMissing,
                       u"The V8 archive has no successful archive and restore proof."_s);
    if (archiveProof.header.schemaVersion != 8
        || archiveProof.header.deviceId.isEmpty()
        || archiveProof.header.deviceId != db.deviceId()) {
        return failure(Reason::ArchiveMismatch,
                       u"The V8 archive does not belong to this device and schema."_s);
    }

    QSet<QString> oldOrigins;
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT num, id FROM origin ORDER BY num"_s))
            return failure(Reason::OriginReadFailed, q.lastError().text());
        while (q.next()) {
            const int number = q.value(0).toInt();
            const QString id = q.value(1).toString();
            if (number <= 0 || !validText(id) || oldOrigins.contains(id))
                return failure(Reason::OriginReadFailed, u"The old origin table is inconsistent."_s);
            oldOrigins.insert(id);
        }
    }
    if (!validText(db.deviceId()))
        return failure(Reason::OriginReadFailed, u"The database has no valid old device id."_s);
    oldOrigins.insert(db.deviceId());
    const QString localId = options.newDeviceId.isEmpty() ? newId() : options.newDeviceId;
    if (!validText(localId) || oldOrigins.contains(localId))
        return failure(Reason::InvalidOrigin, u"The new V9 origin is invalid or reused from V8."_s);

    QStringList active = options.activeOrigins;
    if (active.isEmpty())
        active << localId;
    {
        QSet<QString> seen;
        for (const QString &origin : std::as_const(active)) {
            if (!validText(origin))
                return failure(Reason::InvalidOrigin, u"The active origin list contains an invalid id."_s);
            if (seen.contains(origin))
                return failure(Reason::InvalidOrigin, u"The active origin list contains a duplicate."_s);
            if (oldOrigins.contains(origin))
                return failure(Reason::ActiveOriginConflict,
                               u"An old V8 origin cannot become an active V9 origin."_s);
            seen.insert(origin);
        }
        if (!seen.contains(localId))
            return failure(Reason::InvalidOptions,
                           u"The new local device is not in the active origin list."_s);
        active = seen.values();
        std::sort(active.begin(), active.end());
    }

    QStringList closed = oldOrigins.values();
    std::sort(closed.begin(), closed.end());
    if (closed.contains(localId))
        return failure(Reason::ActiveOriginConflict, u"The new V9 origin is also closed."_s);

    // A missing origin mapping would silently lose the identity of a log row.
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT COUNT(*) FROM change_log c LEFT JOIN origin o ON o.num = c.origin "
                    "WHERE o.id IS NULL"_s)
            || !q.next()) {
            return failure(Reason::HistoryReadFailed, q.lastError().text());
        }
        if (q.value(0).toInt() != 0)
            return failure(Reason::HistoryReadFailed, u"A V8 log row has no origin identity."_s);
        q.finish();
        if (!q.exec(u"SELECT COUNT(*) FROM field_clock f LEFT JOIN origin o ON o.num = f.origin "
                    "WHERE o.id IS NULL"_s)
            || !q.next()) {
            return failure(Reason::HistoryReadFailed, q.lastError().text());
        }
        if (q.value(0).toInt() != 0)
            return failure(Reason::HistoryReadFailed, u"A V8 field clock has no origin identity."_s);
        q.finish();
        if (!q.exec(u"SELECT COUNT(*) FROM change_log WHERE schema <> -1"_s) || !q.next())
            return failure(Reason::HistoryReadFailed, q.lastError().text());
        if (q.value(0).toInt() != 0)
            return failure(Reason::UnexpectedV9History,
                           u"The active change log already contains V9 history."_s);
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!addHashField(hash, QByteArrayLiteral("qupil-v8-baseline-v1")))
        return failure(Reason::BaselineHashFailed, u"The baseline hash could not be built."_s);
    for (const QString &origin : std::as_const(closed)) {
        if (!addHashField(hash, QByteArrayLiteral("origin"))
            || !addHashField(hash, origin.toUtf8())) {
            return failure(Reason::BaselineHashFailed, u"The baseline hash could not be built."_s);
        }
    }

    qint64 archivedRows = 0;
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT o.id, c.seq, c.time, c.entity, c.row_id, c.data, c.schema "
                    "FROM change_log c JOIN origin o ON o.num = c.origin "
                    "ORDER BY o.id, c.seq"_s)) {
            return failure(Reason::HistoryReadFailed, q.lastError().text());
        }
        while (q.next()) {
            const QByteArray origin = q.value(0).toString().toUtf8();
            if (!addHashField(hash, QByteArrayLiteral("change"))
                || !addHashField(hash, origin)
                || !addHashInt(hash, q.value(1).toLongLong())
                || !addHashInt(hash, q.value(2).toLongLong())
                || !addHashField(hash, q.value(3).toString().toUtf8())
                || !addHashField(hash, q.value(4).toString().toUtf8())
                || !addHashField(hash, q.value(5).toString().toUtf8())
                || !addHashInt(hash, q.value(6).toInt())) {
                return failure(Reason::BaselineHashFailed, u"The baseline hash could not be built."_s);
            }
            ++archivedRows;
        }
    }
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT o.id, f.entity, f.row_id, f.field, f.time "
                    "FROM field_clock f JOIN origin o ON o.num = f.origin "
                    "ORDER BY o.id, f.entity, f.row_id, f.field"_s)) {
            return failure(Reason::HistoryReadFailed, q.lastError().text());
        }
        while (q.next()) {
            if (!addHashField(hash, QByteArrayLiteral("clock"))
                || !addHashField(hash, q.value(0).toString().toUtf8())
                || !addHashField(hash, q.value(1).toString().toUtf8())
                || !addHashField(hash, q.value(2).toString().toUtf8())
                || !addHashField(hash, q.value(3).toString().toUtf8())
                || !addHashInt(hash, q.value(4).toLongLong())) {
                return failure(Reason::BaselineHashFailed, u"The baseline hash could not be built."_s);
            }
        }
    }
    const QString baselineHash = QString::fromLatin1(hash.result().toHex());
    const QString baselineId = options.baselineId.isEmpty()
                                   ? u"v8-"_s + baselineHash
                                   : options.baselineId;

    if (!db.transaction())
        return failure(Reason::TransactionFailed, u"The baseline transaction could not start."_s);
    const auto abort = [&db](Reason reason, const QString &error) {
        db.rollback();
        return failure(reason, error);
    };

    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"CREATE TABLE v8_change_archive ("
                    "origin_id TEXT NOT NULL, origin_num INTEGER NOT NULL, seq INTEGER NOT NULL, "
                    "time INTEGER NOT NULL, entity TEXT NOT NULL, row_id TEXT NOT NULL, "
                    "data TEXT NOT NULL, schema INTEGER NOT NULL, "
                    "PRIMARY KEY (origin_id, seq))"_s)) {
            return abort(Reason::WriteFailed, q.lastError().text());
        }
        q.finish();
        if (!q.exec(u"INSERT INTO v8_change_archive "
                    "(origin_id, origin_num, seq, time, entity, row_id, data, schema) "
                    "SELECT o.id, c.origin, c.seq, c.time, c.entity, c.row_id, c.data, c.schema "
                    "FROM change_log c JOIN origin o ON o.num = c.origin"_s)) {
            return abort(Reason::WriteFailed, q.lastError().text());
        }
        q.finish();
        if (!q.exec(u"SELECT COUNT(*) FROM v8_change_archive"_s) || !q.next())
            return abort(Reason::WriteFailed, q.lastError().text());
        if (q.value(0).toLongLong() != archivedRows)
            return abort(Reason::WriteFailed, u"The V8 history archive is incomplete."_s);
        q.finish();
        if (!q.exec(u"DELETE FROM change_log"_s))
            return abort(Reason::WriteFailed, q.lastError().text());
    }

    if (!db.resetDeviceId(localId))
        return abort(Reason::WriteFailed, u"The new V9 device id could not be assigned."_s);

    const QList<QPair<QString, QString>> contextMeta {
        { V9HistoryContextProvider::FormatVersionKey, QString::number(V9HistoryGate::FormatVersion) },
        { V9HistoryContextProvider::SchemaVersionKey, QString::number(V9HistoryGate::SchemaVersion) },
        { V9HistoryContextProvider::GroupIdKey, options.groupId },
        { V9HistoryContextProvider::HistoryIdKey, options.historyId },
        { V9HistoryContextProvider::BaselineIdKey, baselineId },
        { V9HistoryContextProvider::StateKey, u"v9_active"_s },
        { V9HistoryContextProvider::ActiveOriginsKey, active.join(u'\n') },
        { V9HistoryContextProvider::ClosedV8OriginsKey, closed.join(u'\n') },
        { BaselineHashKey, baselineHash },
    };
    for (const auto &[key, value] : contextMeta) {
        if (!db.setMeta(key, value))
            return abort(Reason::WriteFailed, u"Could not write the V9 baseline metadata."_s);
    }

    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
    if (!context.loaded)
        return abort(Reason::ContextFailed, context.error);
    if (!db.commit())
        return failure(Reason::CommitFailed, u"The baseline transaction could not be committed."_s);

    Result result;
    result.ok = true;
    result.v8BaselineHash = baselineHash;
    result.baselineId = baselineId;
    result.newDeviceId = localId;
    result.activeOrigins = active;
    result.closedV8Origins = closed;
    result.archivedRows = archivedRows;
    result.nextLocalSequence = 1;
    return result;
}

QString V9BaselineInitializer::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid argument"_s;
    case Reason::DatabaseNotV9: return u"database is not an opened V9 test schema"_s;
    case Reason::ArchiveProofMissing: return u"V8 archive or restore proof is missing"_s;
    case Reason::ArchiveMismatch: return u"V8 archive does not match the test copy"_s;
    case Reason::AlreadyInitialized: return u"V9 baseline is already initialized"_s;
    case Reason::UnexpectedV9History: return u"active V9 history already exists"_s;
    case Reason::InvalidOptions: return u"invalid baseline options"_s;
    case Reason::InvalidOrigin: return u"invalid origin"_s;
    case Reason::ActiveOriginConflict: return u"old V8 origin in active V9 list"_s;
    case Reason::OriginReadFailed: return u"old origins could not be read"_s;
    case Reason::HistoryReadFailed: return u"old V8 history could not be read"_s;
    case Reason::BaselineHashFailed: return u"baseline hash could not be built"_s;
    case Reason::TransactionFailed: return u"baseline transaction could not start"_s;
    case Reason::WriteFailed: return u"baseline write failed"_s;
    case Reason::ContextFailed: return u"V9 context validation failed"_s;
    case Reason::CommitFailed: return u"baseline commit failed"_s;
    }
    return u"unknown baseline failure"_s;
}

} // namespace Qupil
