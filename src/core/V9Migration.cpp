// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9Migration.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

#include <algorithm>

#include "Crypto.h"
#include "Database.h"
#include "LegacySyncGuard.h"
#include "Schema.h"
#include "Store.h"
#include "SyncCoordinator.h"
#include "V8MigrationArchive.h"
#include "V9Baseline.h"
#include "V9HistoryContextProvider.h"
#include "V9RecoveryLock.h"

using namespace Qt::StringLiterals;

namespace Qupil {

const QString V9Migration::JournalFile = u"v9-migration.json"_s;
const QString V9Migration::KeyFile = u"v8-migration.key"_s;
const QString V9Migration::MigrationIdKey = u"migration/v9_id"_s;

namespace {

std::function<void(const SyncCoordinator::Lease &)> s_testHook;
std::function<bool()> s_markerHook;
std::function<void()> s_digestHook;
std::function<void()> s_comparisonHook;

struct Journal
{
    V9Migration::Stage stage = V9Migration::Stage::Prepared;
    QString migrationId;
    QString coordinatorSession;
    QString livePath;
    QString archivePath;
    QString restorePath;
    QString replacedPath;
    QString oldDeviceId;
    QString newDeviceId;
    QString baselineHash;
    QString baselineId;
    QByteArray schemaFingerprint;
    QByteArray postFingerprint;
    QByteArray rollbackFingerprint;
    V9BaselineInitializer::Options baseline;
    QString error;
};

enum class LiveKind {
    Missing,
    MissingWithSidecars,
    ValidV8,
    V9Active,
    V9Incomplete,
    Unreadable,
};

struct LiveState
{
    LiveKind kind = LiveKind::Unreadable;
    QString error;
};

QString journalStageName(V9Migration::Stage stage)
{
    switch (stage) {
    case V9Migration::Stage::Prepared: return u"prepared"_s;
    case V9Migration::Stage::V9Schema: return u"v9_schema"_s;
    case V9Migration::Stage::Active: return u"active"_s;
    case V9Migration::Stage::RollingBack: return u"rolling_back"_s;
    case V9Migration::Stage::RolledBack: return u"rolled_back"_s;
    case V9Migration::Stage::Failed: return u"failed"_s;
    }
    return u"unknown"_s;
}

std::optional<V9Migration::Stage> stageFromName(const QString &name)
{
    if (name == u"prepared"_s)
        return V9Migration::Stage::Prepared;
    if (name == u"v9_schema"_s)
        return V9Migration::Stage::V9Schema;
    if (name == u"active"_s)
        return V9Migration::Stage::Active;
    if (name == u"rolling_back"_s)
        return V9Migration::Stage::RollingBack;
    if (name == u"rolled_back"_s)
        return V9Migration::Stage::RolledBack;
    if (name == u"failed"_s)
        return V9Migration::Stage::Failed;
    return std::nullopt;
}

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

std::optional<QByteArray> decodeFingerprint(const QJsonValue &value, const QString &name,
                                            QString *error)
{
    if (value.isUndefined() || value.isNull())
        return QByteArray();
    if (!value.isString()) {
        if (error)
            *error = u"the V9 migration journal has a non-string %1 fingerprint"_s.arg(name);
        return std::nullopt;
    }
    const QString text = value.toString();
    if (text.isEmpty())
        return QByteArray();
    const QByteArray encoded = text.toLatin1();
    const QByteArray decoded = QByteArray::fromBase64(encoded);
    if (decoded.size() != V9Migration::FingerprintSize || decoded.toBase64() != encoded) {
        if (error)
            *error = u"the V9 migration journal has an invalid %1 fingerprint"_s.arg(name);
        return std::nullopt;
    }
    return decoded;
}

bool addInt64(QCryptographicHash &hash, qint64 value)
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << value;
    return stream.status() == QDataStream::Ok && addBlock(hash, bytes);
}

bool addVariant(QCryptographicHash &hash, const QVariant &value)
{
    if (value.isNull())
        return addBlock(hash, QByteArrayLiteral("null"));
    return addBlock(hash, value.toString().toUtf8());
}

//! Schema-8 projection of a database, used to prove that an opened V9 schema
//! still contains exactly the archived V8 user data.
std::optional<QByteArray> semanticV8Digest(Database &db, QString *error)
{
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!addBlock(hash, QByteArrayLiteral("qupil-v8-semantic-v1")))
        return std::nullopt;

    const QList<EntityDef> entities = Schema::entitiesForVersion(8);
    for (const EntityDef &entity : entities) {
        if (!addBlock(hash, QByteArrayLiteral("entity")) || !addBlock(hash, entity.name.toUtf8()))
            return std::nullopt;
        QStringList columns { u"id"_s };
        columns += entity.fieldNames();
        columns << u"deleted"_s;
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT %1 FROM %2 ORDER BY id"_s.arg(columns.join(u", "_s), entity.name))) {
            if (error)
                *error = q.lastError().text();
            return std::nullopt;
        }
        while (q.next()) {
            if (!addBlock(hash, QByteArrayLiteral("row")))
                return std::nullopt;
            for (int i = 0; i < columns.size(); ++i) {
                if (!addBlock(hash, columns.at(i).toUtf8()) || !addVariant(hash, q.value(i)))
                    return std::nullopt;
            }
        }
    }

    if (s_digestHook)
        s_digestHook();

    {
        QSqlQuery origins(db.connection());
        if (!origins.exec(u"SELECT id FROM origin ORDER BY id"_s)) {
            if (error)
                *error = origins.lastError().text();
            return std::nullopt;
        }
        while (origins.next()) {
            if (!addBlock(hash, QByteArrayLiteral("origin"))
                || !addBlock(hash, origins.value(0).toString().toUtf8()))
                return std::nullopt;
        }
    }

    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT o.id, c.seq, c.time, c.entity, c.row_id, c.data "
                    "FROM change_log c JOIN origin o ON o.num = c.origin "
                    "ORDER BY o.id, c.seq"_s)) {
            if (error)
                *error = q.lastError().text();
            return std::nullopt;
        }
        while (q.next()) {
            if (!addBlock(hash, QByteArrayLiteral("change"))
                || !addBlock(hash, q.value(0).toString().toUtf8())
                || !addInt64(hash, q.value(1).toLongLong())
                || !addInt64(hash, q.value(2).toLongLong())
                || !addBlock(hash, q.value(3).toString().toUtf8())
                || !addBlock(hash, q.value(4).toString().toUtf8())
                || !addBlock(hash, q.value(5).toString().toUtf8()))
                return std::nullopt;
        }
    }

    {
        Store store(&db);
        const VersionVector versions = store.versionVector();
        QStringList origins = versions.keys();
        std::sort(origins.begin(), origins.end());
        for (const QString &origin : std::as_const(origins)) {
            if (!addBlock(hash, QByteArrayLiteral("version"))
                || !addBlock(hash, origin.toUtf8())
                || !addInt64(hash, versions.value(origin)))
                return std::nullopt;
        }
    }

    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT o.id, f.entity, f.row_id, f.field, f.time "
                    "FROM field_clock f JOIN origin o ON o.num = f.origin "
                    "ORDER BY o.id, f.entity, f.row_id, f.field"_s)) {
            if (error)
                *error = q.lastError().text();
            return std::nullopt;
        }
        while (q.next()) {
            if (!addBlock(hash, QByteArrayLiteral("clock"))
                || !addBlock(hash, q.value(0).toString().toUtf8())
                || !addBlock(hash, q.value(1).toString().toUtf8())
                || !addBlock(hash, q.value(2).toString().toUtf8())
                || !addBlock(hash, q.value(3).toString().toUtf8())
                || !addInt64(hash, q.value(4).toLongLong()))
                return std::nullopt;
        }
    }
    return hash.result();
}

bool v9ExtrasAreDefault(Database &db, QString *error)
{
    for (const Schema::V9Column &column : Schema::v9Columns()) {
        QSqlQuery q(db.connection());
        const QString sql = u"SELECT COUNT(*) FROM %1 WHERE %2 IS NOT NULL AND %2 <> %3"_s
                                .arg(column.table, column.name, column.defaultValue);
        if (!q.exec(sql) || !q.next()) {
            if (error)
                *error = q.lastError().text();
            return false;
        }
        if (q.value(0).toLongLong() > 0)
            return false;
    }
    return true;
}

struct SemanticSnapshot
{
    QByteArray digest;
    bool extrasDefault = true;
};

std::optional<qint64> readDataVersion(Database &db, QString *error)
{
    QSqlQuery q(db.connection());
    if (!q.exec(u"PRAGMA data_version"_s) || !q.next()) {
        if (error)
            *error = q.lastError().text();
        return std::nullopt;
    }
    return q.value(0).toLongLong();
}

/*!
    Reads the complete V8 projection and (optionally) the V9 default state in one
    SQLite write-locked snapshot. BEGIN IMMEDIATE excludes concurrent writers
    while all digest queries run; PRAGMA data_version is an additional check
    against a commit that slipped in before the lock was acquired.
*/
std::optional<SemanticSnapshot> readSemanticSnapshot(Database &db, bool withV9Extras, QString *error)
{
    const auto before = readDataVersion(db, error);
    if (!before)
        return std::nullopt;
    const auto execRaw = [&db](const QString &sql, QString *sqlError) {
        QSqlQuery q(db.connection());
        if (!q.exec(sql)) {
            if (sqlError)
                *sqlError = q.lastError().text();
            return false;
        }
        return true;
    };
    if (!execRaw(u"BEGIN IMMEDIATE"_s, error))
        return std::nullopt;

    const auto rollback = [&execRaw] {
        QString ignored;
        execRaw(u"ROLLBACK"_s, &ignored);
    };

    const auto digest = semanticV8Digest(db, error);
    if (!digest) {
        rollback();
        return std::nullopt;
    }

    bool extrasDefault = true;
    if (withV9Extras) {
        extrasDefault = v9ExtrasAreDefault(db, error);
        if (!extrasDefault && error && !error->isEmpty()) {
            rollback();
            return std::nullopt;
        }
    }

    const auto after = readDataVersion(db, error);
    if (!after) {
        rollback();
        return std::nullopt;
    }
    if (!execRaw(u"COMMIT"_s, error)) {
        rollback();
        return std::nullopt;
    }
    if (*before != *after) {
        if (error)
            *error = u"the database changed during the semantic comparison"_s;
        return std::nullopt;
    }
    return SemanticSnapshot { *digest, extrasDefault };
}

QStringList sortedList(const QSet<QString> &values)
{
    QStringList list = values.values();
    std::sort(list.begin(), list.end());
    return list;
}

QString absolutePath(const QString &path)
{
    return path.isEmpty() ? QString() : QFileInfo(path).absoluteFilePath();
}

bool pathInside(const QString &path, const QString &directory)
{
    if (path.isEmpty() || directory.isEmpty())
        return false;
    const QString p = QDir::cleanPath(absolutePath(path));
    const QString d = QDir::cleanPath(absolutePath(directory));
    return p == d || p.startsWith(d + u'/');
}

bool samePath(const QString &a, const QString &b)
{
    return !a.isEmpty() && !b.isEmpty()
           && QDir::cleanPath(absolutePath(a)) == QDir::cleanPath(absolutePath(b));
}

bool hasSidecars(const QString &livePath)
{
    for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s })
        if (QFileInfo::exists(livePath + suffix))
            return true;
    return false;
}

bool writeJournal(const QString &path, const Journal &journal, QString *error)
{
    const QJsonObject options {
        { u"groupId"_s, journal.baseline.groupId },
        { u"historyId"_s, journal.baseline.historyId },
        { u"baselineId"_s, journal.baseline.baselineId },
        { u"newDeviceId"_s, journal.baseline.newDeviceId },
        { u"activeOrigins"_s, QJsonArray::fromStringList(journal.baseline.activeOrigins) },
    };
    const QJsonObject object {
        { u"v"_s, V9Migration::JournalVersion },
        { u"stage"_s, journalStageName(journal.stage) },
        { u"migrationId"_s, journal.migrationId },
        { u"coordinatorSession"_s, journal.coordinatorSession },
        { u"live"_s, journal.livePath },
        { u"archive"_s, journal.archivePath },
        { u"restore"_s, journal.restorePath },
        { u"replaced"_s, journal.replacedPath },
        { u"oldDevice"_s, journal.oldDeviceId },
        { u"newDevice"_s, journal.newDeviceId },
        { u"baselineHash"_s, journal.baselineHash },
        { u"baselineId"_s, journal.baselineId },
        { u"schemaFingerprint"_s, QString::fromLatin1(journal.schemaFingerprint.toBase64()) },
        { u"postFingerprint"_s, QString::fromLatin1(journal.postFingerprint.toBase64()) },
        { u"rollbackFingerprint"_s, QString::fromLatin1(journal.rollbackFingerprint.toBase64()) },
        { u"options"_s, options },
        { u"error"_s, journal.error },
        { u"updated"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
    };
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (file.write(data) != data.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

std::optional<Journal> readJournal(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.exists())
        return std::nullopt;
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return std::nullopt;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != V9Migration::JournalVersion) {
        if (error)
            *error = u"the V9 migration journal is malformed or has an unsupported version"_s;
        return std::nullopt;
    }
    const QJsonObject object = document.object();
    const auto stage = stageFromName(object.value(u"stage"_s).toString());
    if (!stage) {
        if (error)
            *error = u"the V9 migration journal has an unknown stage"_s;
        return std::nullopt;
    }
    Journal journal;
    journal.stage = *stage;
    journal.migrationId = object.value(u"migrationId"_s).toString();
    journal.coordinatorSession = object.value(u"coordinatorSession"_s).toString();
    journal.livePath = object.value(u"live"_s).toString();
    journal.archivePath = object.value(u"archive"_s).toString();
    journal.restorePath = object.value(u"restore"_s).toString();
    journal.replacedPath = object.value(u"replaced"_s).toString();
    journal.oldDeviceId = object.value(u"oldDevice"_s).toString();
    journal.newDeviceId = object.value(u"newDevice"_s).toString();
    journal.baselineHash = object.value(u"baselineHash"_s).toString();
    journal.baselineId = object.value(u"baselineId"_s).toString();
    const auto schemaFingerprint =
        decodeFingerprint(object.value(u"schemaFingerprint"_s), u"schema"_s, error);
    const auto postFingerprint =
        decodeFingerprint(object.value(u"postFingerprint"_s), u"post-migration"_s, error);
    const auto rollbackFingerprint =
        decodeFingerprint(object.value(u"rollbackFingerprint"_s), u"rollback"_s, error);
    if (!schemaFingerprint || !postFingerprint || !rollbackFingerprint)
        return std::nullopt;
    journal.schemaFingerprint = *schemaFingerprint;
    journal.postFingerprint = *postFingerprint;
    journal.rollbackFingerprint = *rollbackFingerprint;
    journal.error = object.value(u"error"_s).toString();
    const QJsonObject options = object.value(u"options"_s).toObject();
    journal.baseline.groupId = options.value(u"groupId"_s).toString();
    journal.baseline.historyId = options.value(u"historyId"_s).toString();
    journal.baseline.baselineId = options.value(u"baselineId"_s).toString();
    journal.baseline.newDeviceId = options.value(u"newDeviceId"_s).toString();
    for (const QJsonValue &value : options.value(u"activeOrigins"_s).toArray())
        if (value.isString())
            journal.baseline.activeOrigins << value.toString();
    if (journal.livePath.isEmpty() || !QFileInfo(journal.livePath).isAbsolute()) {
        if (error)
            *error = u"the V9 migration journal has no absolute live database path"_s;
        return std::nullopt;
    }
    if (journal.migrationId.isEmpty() || journal.coordinatorSession.isEmpty()
        || journal.oldDeviceId.isEmpty()) {
        if (error)
            *error = u"the V9 migration journal is incomplete"_s;
        return std::nullopt;
    }
    return journal;
}

V9Migration::Result failure(V9Migration::Reason reason, const QString &error)
{
    V9Migration::Result result;
    result.reason = reason;
    result.error = error;
    return result;
}

bool removeFile(const QString &path, QString *error)
{
    if (!QFileInfo::exists(path))
        return true;
    if (!QFile::remove(path)) {
        if (error)
            *error = u"could not remove %1"_s.arg(path);
        return false;
    }
    return true;
}

bool validateJournalPaths(const Journal &journal, const QString &livePath, const QString &dataDir,
                          QString *error)
{
    const QString journalLive = absolutePath(journal.livePath);
    if (!samePath(journalLive, livePath)) {
        if (error)
            *error = u"the journal belongs to another live database path"_s;
        return false;
    }
    const QString data = absolutePath(dataDir);
    if (data.isEmpty() || !QDir(data).isAbsolute()) {
        if (error)
            *error = u"the migration directory is invalid"_s;
        return false;
    }
    const QString archive = absolutePath(journal.archivePath);
    if (!journal.archivePath.isEmpty() && !pathInside(archive, data)) {
        if (error)
            *error = u"the journal archive path is outside the migration directory"_s;
        return false;
    }
    const QString liveDir = QFileInfo(journalLive).absolutePath();
    const auto acceptable = [&](const QString &path) {
        return path.isEmpty() || pathInside(path, data) || pathInside(path, liveDir);
    };
    if (!acceptable(journal.restorePath) || !acceptable(journal.replacedPath)
        || samePath(journal.restorePath, journalLive) || samePath(journal.replacedPath, journalLive)
        || samePath(journal.restorePath, journal.archivePath)
        || samePath(journal.replacedPath, journal.archivePath)
        || samePath(journal.restorePath, journal.replacedPath)) {
        if (error)
            *error = u"the journal contains an unsafe restore or backup path"_s;
        return false;
    }
    return true;
}

struct ArchiveProof
{
    bool ok = false;
    V8MigrationArchive::Header header;
    QString error;
};

ArchiveProof verifyArchive(const QString &archivePath, const QByteArray &key,
                           const QString &oldDevice)
{
    ArchiveProof proof;
    if (archivePath.isEmpty() || !QFileInfo::exists(archivePath)) {
        proof.error = u"the V8 archive is missing"_s;
        return proof;
    }
    const V8MigrationArchive::Result result = V8MigrationArchive::verify(archivePath, key);
    if (!result.ok || !result.archiveVerified) {
        proof.error = result.error.isEmpty() ? u"the V8 archive is damaged"_s : result.error;
        return proof;
    }
    if (result.header.schemaVersion != 8 || result.header.syncFormat != 2
        || result.header.deviceId != oldDevice || result.header.sha256.size() != 32) {
        proof.error = u"the V8 archive does not belong to the expected device and schema"_s;
        return proof;
    }
    proof.ok = true;
    proof.header = result.header;
    return proof;
}

LiveState inspectLive(const QString &livePath, const QString &oldDevice)
{
    LiveState state;
    if (!QFileInfo::exists(livePath) || QFileInfo(livePath).size() == 0) {
        state.kind = hasSidecars(livePath) ? LiveKind::MissingWithSidecars : LiveKind::Missing;
        state.error = state.kind == LiveKind::MissingWithSidecars
                          ? u"the main database is missing but SQLite side files exist"_s
                          : u"the live database is missing"_s;
        return state;
    }
    const int schema = Database::schemaVersionOf(livePath);
    if (schema == 8) {
        Database db;
        QString error;
        if (!db.open(livePath, &error)) {
            state.kind = LiveKind::Unreadable;
            state.error = error;
            return state;
        }
        if (db.deviceId() != oldDevice) {
            state.kind = LiveKind::Unreadable;
            state.error = u"the live V8 database belongs to another device id"_s;
        } else {
            state.kind = LiveKind::ValidV8;
        }
        db.close();
        return state;
    }
    if (schema == 9) {
        Database db;
        QString error;
        if (!V9Migration::openProtectedV9(db, livePath, &error)) {
            state.kind = LiveKind::Unreadable;
            state.error = error;
            return state;
        }
        const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
        const bool active = context.loaded && context.context.state == V9HistoryGate::State::V9Active;
        if (active && !db.deviceId().isEmpty())
            state.kind = LiveKind::V9Active;
        else
            state.kind = LiveKind::V9Incomplete;
        db.close();
        return state;
    }
    state.kind = LiveKind::Unreadable;
    state.error = u"the live database has an unknown or unreadable schema"_s;
    return state;
}

std::optional<QByteArray> databaseFingerprint(Database &db, QString *error)
{
    Store store(&db);
    const auto baseline = V9Baseline::capture(store, error);
    if (!baseline)
        return std::nullopt;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!addBlock(hash, QByteArrayLiteral("qupil-v9-database-v1"))
        || !addBlock(hash, db.deviceId().toUtf8())
        || !addBlock(hash, baseline->dataDigest)
        || !addBlock(hash, baseline->value.versionVectorHash)
        || !addBlock(hash, QString::number(db.schemaVersion()).toUtf8())) {
        if (error)
            *error = u"the V9 database fingerprint could not be built"_s;
        return std::nullopt;
    }
    return hash.result();
}

QString uniquePath(const QString &directory, const QString &prefix)
{
    for (int i = 0; i < 32; ++i) {
        const QString path = QDir(directory).filePath(
            u"%1-%2.db"_s.arg(prefix, QUuid::createUuid().toString(QUuid::WithoutBraces)));
        if (!QFileInfo::exists(path))
            return path;
    }
    return {};
}

bool moveWithSidecars(const QString &from, const QString &to, QString *error)
{
    QStringList moved;
    for (const QString &suffix : { QString(), u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
        const QString source = from + suffix;
        if (!QFileInfo::exists(source))
            continue;
        const QString target = to + suffix;
        if (QFileInfo::exists(target) || !QFile::rename(source, target)) {
            for (const QString &already : std::as_const(moved))
                QFile::rename(to + already, from + already);
            if (error)
                *error = u"could not move %1 aside"_s.arg(source);
            return false;
        }
        moved << suffix;
    }
    return true;
}

bool markerMatches(Database &db, const Journal &journal)
{
    return !journal.migrationId.isEmpty()
           && db.meta(V9Migration::MigrationIdKey) == journal.migrationId;
}

bool clearMarker(Database &db, const Journal &journal, QString *error)
{
    const QString marker = db.meta(V9Migration::MigrationIdKey);
    if (marker.isEmpty())
        return true;
    if (journal.migrationId.isEmpty() || marker != journal.migrationId) {
        if (error)
            *error = u"the database carries a different migration marker"_s;
        return false;
    }
    if (s_markerHook && !s_markerHook()) {
        if (error)
            *error = u"the migration marker could not be cleared"_s;
        return false;
    }
    if (!db.setMeta(V9Migration::MigrationIdKey, QString())) {
        if (error)
            *error = u"the migration marker could not be cleared"_s;
        return false;
    }
    return true;
}

bool clearMigrationCoordinator(Database &db, const Journal &journal, QString *error)
{
    const QString state = db.meta(SyncCoordinator::StateKey);
    if (state.isEmpty() || state == SyncCoordinator::stateName(SyncCoordinator::State::Idle))
        return true;
    if (state != SyncCoordinator::stateName(SyncCoordinator::State::Migrating)
        || journal.coordinatorSession.isEmpty()
        || db.meta(SyncCoordinator::SessionKey) != journal.coordinatorSession) {
        if (error)
            *error = u"the sync coordinator still owns a different operation"_s;
        return false;
    }
    return SyncCoordinator::instance().clearInterruptedMigration(
        &db, journal.coordinatorSession, error);
}

//! Cleans coordinator/marker state on a V8 database that recovery has accepted.
bool cleanupRecoveredV8(Database &db, const Journal &journal, QString *error)
{
    if (!clearMigrationCoordinator(db, journal, error))
        return false;
    return clearMarker(db, journal, error);
}

V9Migration::Result successFromJournal(const Journal &journal, const QString &journalFile)
{
    V9Migration::Result result;
    result.ok = true;
    result.archivePath = journal.archivePath;
    result.journalPath = journalFile;
    result.oldDeviceId = journal.oldDeviceId;
    result.newDeviceId = journal.newDeviceId;
    result.baselineHash = journal.baselineHash;
    result.baselineId = journal.baselineId;
    result.postFingerprint = journal.postFingerprint;
    result.schemaFingerprint = journal.schemaFingerprint;
    result.archiveAvailable = QFileInfo::exists(journal.archivePath);
    result.replacedPath = journal.replacedPath;
    return result;
}

V9Migration::Result finishAsV8(const Journal &journal, const QString &journalFile, QString *error)
{
    Database db;
    QString openError;
    if (!db.open(journal.livePath, &openError))
        return failure(V9Migration::Reason::LiveUnreadable, openError);
    if (!cleanupRecoveredV8(db, journal, error)) {
        db.close();
        return failure(V9Migration::Reason::RecoveryUnsafe,
                       error && !error->isEmpty()
                           ? *error
                           : u"the recovery state could not be cleared safely"_s);
    }
    db.close();
    if (!removeFile(journalFile, error))
        return failure(V9Migration::Reason::JournalFailed,
                       error && !error->isEmpty() ? *error : u"the journal could not be removed"_s);
    return successFromJournal(journal, journalFile);
}

bool restoreCopyMatchesArchive(const QString &path, const V8MigrationArchive::Header &header)
{
    // A stray SQLite sidecar could change the logical content after moving the
    // main file into place. Only an untouched archive snapshot is accepted.
    return !hasSidecars(path) && V8MigrationArchive::matchesSnapshot(path, header, nullptr);
}

//! Prepares a verified V8 restore copy without replacing an existing file.
bool prepareRestore(Journal &journal, const QByteArray &key, const QString &journalFile,
                    QString *restorePath, bool *archiveAvailable,
                    V8MigrationArchive::Header *archiveHeader,
                    V9Migration::Result *failureResult)
{
    QString error;
    const ArchiveProof proof = verifyArchive(journal.archivePath, key, journal.oldDeviceId);
    if (!proof.ok) {
        *failureResult = failure(V9Migration::Reason::ArchiveUnavailable, proof.error);
        return false;
    }
    if (archiveAvailable)
        *archiveAvailable = true;
    if (archiveHeader)
        *archiveHeader = proof.header;

    QString target = journal.restorePath;
    const bool targetExists = !target.isEmpty() && QFileInfo::exists(target);
    const bool targetMatches = targetExists && restoreCopyMatchesArchive(target, proof.header);
    if (!targetMatches && (target.isEmpty() || targetExists)) {
        target = uniquePath(QFileInfo(journal.livePath).absolutePath(), u"v9-restore"_s);
        if (target.isEmpty()) {
            *failureResult = failure(V9Migration::Reason::RestoreInvalid,
                                     u"no safe restore path could be created"_s);
            return false;
        }
    }
    if (!targetMatches) {
        // Bind the target before writing it so a crash can reuse the same path.
        journal.restorePath = target;
        if (!writeJournal(journalFile, journal, &error)) {
            *failureResult = failure(V9Migration::Reason::JournalFailed, error);
            return false;
        }
        const V8MigrationArchive::Result restored =
            V8MigrationArchive::restore(journal.archivePath, key, target);
        if (!restored.ok || !restored.restoreVerified
            || !restoreCopyMatchesArchive(target, proof.header)) {
            *failureResult = failure(V9Migration::Reason::RestoreInvalid,
                                     restored.error.isEmpty()
                                         ? (error.isEmpty()
                                                ? u"the V8 archive could not be restored"_s
                                                : error)
                                         : restored.error);
            return false;
        }
    }
    journal.restorePath = target;
    if (!writeJournal(journalFile, journal, &error)) {
        *failureResult = failure(V9Migration::Reason::JournalFailed, error);
        return false;
    }
    *restorePath = target;
    return true;
}

//! Installs \a restorePath at the live path without losing an existing database.
V9Migration::Result exchangeLive(Journal &journal, const QString &restorePath,
                                 const V8MigrationArchive::Header &archiveHeader,
                                 const QString &journalFile, bool requireMissingLive,
                                 bool removeJournal,
                                 const std::function<bool(QString *)> &finalCheck,
                                 QString *error)
{
    const QString live = journal.livePath;
    const QString liveDir = QFileInfo(live).absolutePath();
    if (hasSidecars(restorePath)
        || !V8MigrationArchive::matchesSnapshot(restorePath, archiveHeader, error))
        return failure(V9Migration::Reason::RestoreInvalid,
                       error && !error->isEmpty()
                           ? *error
                           : u"the restore copy does not belong to the V8 archive"_s);
    if (requireMissingLive && QFileInfo::exists(live))
        return failure(V9Migration::Reason::RecoveryUnsafe,
                       u"the live database reappeared while no fingerprint authorized replacing it"_s);

    QString backup = journal.replacedPath;
    if (!backup.isEmpty() && !QFileInfo::exists(backup))
        backup.clear();
    if (QFileInfo::exists(live)) {
        // Never reuse a preserved backup path for a second move.
        if (!backup.isEmpty() && QFileInfo::exists(backup))
            backup.clear();
        if (backup.isEmpty())
            backup = uniquePath(liveDir, u"v9-before-rollback"_s);
        if (backup.isEmpty())
            return failure(V9Migration::Reason::RestoreInvalid,
                           u"no safe backup path could be created"_s);
        // Persist the planned backup before moving anything. A crash can then
        // find the old database instead of an unexplained missing live file.
        journal.replacedPath = backup;
        journal.stage = V9Migration::Stage::RollingBack;
        if (!writeJournal(journalFile, journal, error))
            return failure(V9Migration::Reason::JournalFailed,
                           error && !error->isEmpty() ? *error : u"journal write failed"_s);
        // Revalidate after the journal is durable and immediately before the
        // live file moves. The recovery lock already blocks cooperating
        // Database/Store writers; this check catches foreign SQLite writers
        // and every change that slipped in before the lock was acquired.
        if (finalCheck && !finalCheck(error))
            return failure(V9Migration::Reason::NewDataPresent,
                           error && !error->isEmpty()
                               ? *error
                               : u"the live database changed before the final exchange"_s);
        if (!moveWithSidecars(live, backup, error))
            return failure(V9Migration::Reason::RollbackFailed,
                           error && !error->isEmpty() ? *error
                                                      : u"the live database could not be moved aside"_s);
    } else if (backup.isEmpty() || !QFileInfo::exists(backup)) {
        return failure(V9Migration::Reason::LiveMissing,
                       u"the live database and its backup are missing; nothing was overwritten"_s);
    }

    if (!moveWithSidecars(restorePath, live, error)) {
        if (!QFileInfo::exists(live) && !backup.isEmpty() && QFileInfo::exists(backup))
            moveWithSidecars(backup, live, nullptr);
        return failure(V9Migration::Reason::RollbackFailed,
                       error && !error->isEmpty() ? *error
                                                  : u"the restore copy could not be moved into place"_s);
    }

    // A rejected restore target is moved back so the preserved backup can
    // return to the live path. Both files stay available for a later retry.
    const auto putBackupBack = [&]() {
        if (!QFileInfo::exists(live)) {
            if (!backup.isEmpty() && QFileInfo::exists(backup))
                moveWithSidecars(backup, live, nullptr);
            return;
        }
        QString rejected = restorePath;
        if (rejected.isEmpty() || QFileInfo::exists(rejected))
            rejected = uniquePath(liveDir, u"v9-rejected"_s);
        if (!rejected.isEmpty() && moveWithSidecars(live, rejected, nullptr)
            && !QFileInfo::exists(live) && !backup.isEmpty() && QFileInfo::exists(backup))
            moveWithSidecars(backup, live, nullptr);
    };

    Database check;
    QString openError;
    if (!check.open(live, &openError)) {
        putBackupBack();
        return failure(V9Migration::Reason::RollbackFailed,
                       u"the restored database is unreadable; the old state remains as backup"_s);
    }
    const bool valid = check.schemaVersion() == 8 && check.deviceId() == journal.oldDeviceId;
    if (!valid) {
        check.close();
        putBackupBack();
        return failure(V9Migration::Reason::RollbackFailed,
                       u"the restored database is not the expected V8 state; the old state remains as backup"_s);
    }
    if (!cleanupRecoveredV8(check, journal, error)) {
        check.close();
        return failure(V9Migration::Reason::RecoveryFailed,
                       error && !error->isEmpty() ? *error
                                                  : u"the V8 state could not be released safely"_s);
    }
    check.close();

    journal.stage = V9Migration::Stage::RolledBack;
    journal.restorePath.clear();
    if (removeJournal) {
        if (!removeFile(journalFile, error))
            return failure(V9Migration::Reason::JournalFailed, *error);
    } else if (!writeJournal(journalFile, journal, error)) {
        return failure(V9Migration::Reason::JournalFailed, *error);
    }

    V9Migration::Result result = successFromJournal(journal, journalFile);
    result.archiveAvailable = QFileInfo::exists(journal.archivePath);
    return result;
}

V9Migration::Result restoreFromArchive(Journal &journal, const QByteArray &key,
                                       const QString &journalFile, const QByteArray &expectedFingerprint)
{
    QString error;
    const LiveState live = inspectLive(journal.livePath, journal.oldDeviceId);
    if (live.kind == LiveKind::MissingWithSidecars)
        return failure(V9Migration::Reason::LiveUnreadable, live.error);
    if (live.kind == LiveKind::ValidV8)
        return finishAsV8(journal, journalFile, &error);
    if (live.kind == LiveKind::Unreadable)
        return failure(V9Migration::Reason::LiveUnreadable, live.error);

    QString restorePath;
    bool archiveAvailable = false;
    V8MigrationArchive::Header archiveHeader;
    V9Migration::Result preparedFailure;
    bool prepared = false;
    std::function<bool(QString *)> finalCheck;

    if (live.kind == LiveKind::V9Active) {
        if (expectedFingerprint.isEmpty())
            return failure(V9Migration::Reason::RecoveryUnsafe,
                           u"no fingerprint authorizes replacing the active V9 database"_s);
        Database db;
        if (!V9Migration::openProtectedV9(db, journal.livePath, &error))
            return failure(V9Migration::Reason::LiveUnreadable, error);
        const auto current = V9Migration::fingerprint(db, &error);
        db.close();
        if (!current)
            return failure(V9Migration::Reason::FingerprintFailed, error);
        if (*current != expectedFingerprint)
            return failure(V9Migration::Reason::NewDataPresent,
                           u"the live V9 database changed; the archive was not applied"_s);
        finalCheck = [&journal, expectedFingerprint](QString *checkError) {
            Database check;
            if (!V9Migration::openProtectedV9(check, journal.livePath, checkError))
                return false;
            const auto current = V9Migration::fingerprint(check, checkError);
            check.close();
            return current && *current == expectedFingerprint;
        };
    } else if (live.kind == LiveKind::V9Incomplete) {
        Database db;
        if (!V9Migration::openProtectedV9(db, journal.livePath, &error))
            return failure(V9Migration::Reason::LiveUnreadable, error);
        if (!markerMatches(db, journal)) {
            db.close();
            return failure(V9Migration::Reason::RecoveryUnsafe,
                           u"the incomplete V9 database belongs to another migration"_s);
        }
        if (!expectedFingerprint.isEmpty()) {
            const auto current = databaseFingerprint(db, &error);
            db.close();
            if (!current)
                return failure(V9Migration::Reason::FingerprintFailed, error);
            if (*current != expectedFingerprint)
                return failure(V9Migration::Reason::NewDataPresent,
                               u"the live V9 schema changed; the archive was not applied"_s);
            finalCheck = [&journal, expectedFingerprint](QString *checkError) {
                Database check;
                if (!V9Migration::openProtectedV9(check, journal.livePath, checkError))
                    return false;
                if (!markerMatches(check, journal)) {
                    if (checkError)
                        *checkError = u"the incomplete V9 database belongs to another migration"_s;
                    check.close();
                    return false;
                }
                const auto current = databaseFingerprint(check, checkError);
                check.close();
                return current && *current == expectedFingerprint;
            };
        } else {
            // The crash happened after opening the V9 schema but before its
            // first fingerprint was stored. Do not restore just because the
            // marker matches: prove that the V8 projection and the sync
            // metadata are still exactly the archived state, and that no
            // V9-only field contains data yet.
            const auto liveSnapshot = readSemanticSnapshot(db, true, &error);
            if (!liveSnapshot) {
                db.close();
                return failure(V9Migration::Reason::FingerprintFailed, error);
            }
            if (!liveSnapshot->extrasDefault) {
                db.close();
                return failure(V9Migration::Reason::RecoveryUnsafe,
                               u"the incomplete V9 schema already contains V9 data; the archive was not applied"_s);
            }
            db.close();

            if (!prepareRestore(journal, key, journalFile, &restorePath, &archiveAvailable,
                                &archiveHeader, &preparedFailure))
                return preparedFailure;
            prepared = true;

            // Open a scratch copy for the semantic read. Opening the bound
            // restore copy itself would change its SQLite journal mode and
            // destroy the byte identity to the authenticated archive.
            const QString comparisonPath =
                uniquePath(QFileInfo(journal.livePath).absolutePath(), u"v9-compare"_s);
            if (comparisonPath.isEmpty() || !QFile::copy(restorePath, comparisonPath))
                return failure(V9Migration::Reason::RestoreInvalid,
                               u"the archive comparison copy could not be created"_s);
            const auto removeComparison = [&] {
                for (const QString &suffix : { QString(), u"-wal"_s, u"-shm"_s, u"-journal"_s })
                    QFile::remove(comparisonPath + suffix);
            };
            Database archived;
            if (!archived.open(comparisonPath, &error)) {
                removeComparison();
                return failure(V9Migration::Reason::LiveUnreadable, error);
            }
            const auto archivedSnapshot = readSemanticSnapshot(archived, false, &error);
            archived.close();
            removeComparison();
            if (!archivedSnapshot)
                return failure(V9Migration::Reason::FingerprintFailed, error);
            if (archivedSnapshot->digest != liveSnapshot->digest)
                return failure(V9Migration::Reason::RecoveryUnsafe,
                               u"the incomplete V9 data differs from the authenticated V8 archive; nothing was replaced"_s);
            finalCheck = [&journal, liveSnapshot](QString *checkError) {
                Database check;
                if (!V9Migration::openProtectedV9(check, journal.livePath, checkError))
                    return false;
                if (!markerMatches(check, journal)) {
                    if (checkError)
                        *checkError = u"the incomplete V9 database belongs to another migration"_s;
                    check.close();
                    return false;
                }
                const auto current = readSemanticSnapshot(check, true, checkError);
                check.close();
                return current && current->extrasDefault
                       && current->digest == liveSnapshot->digest;
            };
        }
    }

    if (!prepared) {
        if (!prepareRestore(journal, key, journalFile, &restorePath, &archiveAvailable,
                            &archiveHeader, &preparedFailure))
            return preparedFailure;
    }
    if (s_comparisonHook)
        s_comparisonHook();
    const bool requireMissing = live.kind == LiveKind::Missing;
    V9Migration::Result result = exchangeLive(journal, restorePath, archiveHeader, journalFile,
                                              requireMissing, true, finalCheck, &error);
    if (result.ok)
        result.archiveAvailable = archiveAvailable;
    return result;
}

} // namespace

void V9Migration::setTestHookForTest(std::function<void(const SyncCoordinator::Lease &)> hook)
{
    s_testHook = std::move(hook);
}

void V9Migration::setMarkerHookForTest(std::function<bool()> hook)
{
    s_markerHook = std::move(hook);
}

void V9Migration::setDigestHookForTest(std::function<void()> hook)
{
    s_digestHook = std::move(hook);
}

void V9Migration::setComparisonHookForTest(std::function<void()> hook)
{
    s_comparisonHook = std::move(hook);
}

QString V9Migration::journalPath(const QString &dataDirectory)
{
    return QDir(dataDirectory).filePath(JournalFile);
}

QString V9Migration::keyPath(const QString &dataDirectory)
{
    return QDir(dataDirectory).filePath(KeyFile);
}

QString V9Migration::stageName(Stage stage)
{
    return journalStageName(stage);
}

QByteArray V9Migration::loadOrCreateArchiveKey(const QString &dataDirectory, QString *error)
{
    if (!QDir().mkpath(dataDirectory)) {
        if (error)
            *error = u"the migration directory could not be created"_s;
        return {};
    }
    const QString path = keyPath(dataDirectory);
    QFile existing(path);
    if (existing.exists()) {
        if (!existing.open(QIODevice::ReadOnly) || existing.size() != KeySize) {
            if (error)
                *error = u"the local migration key is damaged"_s;
            return {};
        }
        return existing.readAll();
    }
    const QByteArray key = Crypto::randomBytes(KeySize);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(key) != key.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return {};
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
    return key;
}

QByteArray V9Migration::loadArchiveKey(const QString &dataDirectory, QString *error)
{
    QFile file(keyPath(dataDirectory));
    if (!file.exists()) {
        if (error)
            *error = u"the local migration key is missing"_s;
        return {};
    }
    if (!file.open(QIODevice::ReadOnly) || file.size() != KeySize) {
        if (error)
            *error = u"the local migration key is damaged"_s;
        return {};
    }
    return file.readAll();
}

bool V9Migration::openProtectedV9(Database &db, const QString &path, QString *error)
{
    return db.openInternal(path, 9, true, error);
}

std::optional<QByteArray> V9Migration::fingerprint(Database &db, QString *error)
{
    if (db.schemaVersion() != 9) {
        if (error)
            *error = u"the database is not V9"_s;
        return std::nullopt;
    }
    Store store(&db);
    const auto baseline = V9Baseline::capture(store, error);
    if (!baseline)
        return std::nullopt;
    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
    if (!context.loaded) {
        if (error)
            *error = context.error;
        return std::nullopt;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!addBlock(hash, QByteArrayLiteral("qupil-v9-post-migration-v1"))
        || !addBlock(hash, db.deviceId().toUtf8())
        || !addBlock(hash, baseline->dataDigest)
        || !addBlock(hash, baseline->value.versionVectorHash)
        || !addBlock(hash, QString::number(context.context.formatVersion).toUtf8())
        || !addBlock(hash, QString::number(context.context.schemaVersion).toUtf8())
        || !addBlock(hash, context.context.groupId.toUtf8())
        || !addBlock(hash, context.context.historyId.toUtf8())
        || !addBlock(hash, context.context.baselineId.toUtf8())
        || !addBlock(hash, db.meta(V9BaselineInitializer::BaselineHashKey).toUtf8())
        || !addBlock(hash, sortedList(context.context.activeOrigins).join(u'\n').toUtf8())
        || !addBlock(hash, sortedList(context.context.closedV8Origins).join(u'\n').toUtf8())) {
        if (error)
            *error = u"the V9 migration fingerprint could not be built"_s;
        return std::nullopt;
    }
    return hash.result();
}

V9Migration::Result V9Migration::migrate(Database &db, const Options &options)
{
    if (!db.isOpen() || db.schemaVersion() != 8)
        return failure(Reason::WrongSchema, u"the database is not an open V8 database"_s);
    if (db.path().isEmpty() || options.dataDirectory.isEmpty())
        return failure(Reason::InvalidArgument, u"the database or migration directory is missing"_s);
    if (db.inTransaction())
        return failure(Reason::ProtectedState, u"the database already has an active write transaction"_s);
    if (!Database::isOpenAccess(&db))
        return failure(Reason::ProtectedState, u"the database is still opening or closing"_s);
    const QString journalFile = journalPath(options.dataDirectory);
    if (QFileInfo::exists(journalFile))
        return failure(Reason::JournalExists, u"an unfinished V9 migration journal exists"_s);

    const QString livePath = absolutePath(db.path());
    V9RecoveryLock recoveryLock(livePath);
    QString lockError;
    if (!recoveryLock.acquire(&lockError))
        return failure(Reason::LockFailed,
                       lockError.isEmpty() ? u"the recovery lock is owned by another process"_s
                                           : lockError);
    QString accessError;
    if (!Database::beginRecoveryAccess(livePath, &db, &accessError))
        return failure(Reason::ProtectedState,
                       accessError.isEmpty() ? u"another local database access is still active"_s
                                             : accessError);

    const QString storedCoordinator = db.meta(SyncCoordinator::StateKey);
    if (!storedCoordinator.isEmpty()
        && storedCoordinator != SyncCoordinator::stateName(SyncCoordinator::State::Idle))
        return failure(Reason::ProtectedState, u"a sync or maintenance operation is still active"_s);
    const LegacySyncGuard::Result guard = LegacySyncGuard::check(db);
    if (!guard.allowed())
        return failure(Reason::ProtectedState, guard.error);

    SyncCoordinator &coordinator = SyncCoordinator::instance();
    SyncCoordinator::Lease lease;
    QString error;
    const SyncCoordinator::BeginResult began =
        coordinator.beginCritical(SyncCoordinator::State::Migrating, &lease, 0, &error, &db);
    if (began != SyncCoordinator::BeginResult::Started)
        return failure(Reason::ProtectedState,
                       error.isEmpty() ? u"the critical migration lease was refused"_s : error);

    bool leaseHeld = true;
    const auto releaseWithDb = [&]() -> bool {
        if (!leaseHeld)
            return true;
        if (!db.isOpen())
            return false;
        if (!coordinator.endCritical(lease, &db))
            return false;
        leaseHeld = false;
        return true;
    };
    const auto releaseAtPath = [&]() -> bool {
        if (!leaseHeld)
            return true;
        Database temp;
        QString openError;
        bool opened = false;
        const int schema = Database::schemaVersionOf(livePath);
        if (schema == 8)
            opened = temp.open(livePath, &openError);
        else if (schema == 9)
            opened = V9Migration::openProtectedV9(temp, livePath, &openError);
        if (!opened)
            return false;
        const bool ended = coordinator.endCritical(lease, &temp);
        temp.close();
        if (ended)
            leaseHeld = false;
        return ended;
    };

    const LegacySyncGuard::Result selfGuard = LegacySyncGuard::check(db, &lease);
    if (!selfGuard.allowed()) {
        releaseWithDb();
        return failure(Reason::ProtectedState, selfGuard.error);
    }
    if (s_testHook)
        s_testHook(lease);

    const QByteArray key = loadOrCreateArchiveKey(options.dataDirectory, &error);
    if (key.size() != KeySize) {
        releaseWithDb();
        return failure(Reason::KeyFailed, error);
    }

    const QString archiveDir = QDir(options.dataDirectory).filePath(u"v9-archive"_s);
    if (!QDir().mkpath(archiveDir)) {
        releaseWithDb();
        return failure(Reason::ArchiveFailed, u"the archive directory could not be created"_s);
    }

    Journal journal;
    journal.stage = Stage::Prepared;
    journal.migrationId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    journal.coordinatorSession = db.meta(SyncCoordinator::SessionKey);
    journal.livePath = livePath;
    journal.oldDeviceId = db.deviceId();
    journal.baseline = options.baseline;
    if (journal.coordinatorSession.isEmpty() || !writeJournal(journalFile, journal, &error)) {
        releaseWithDb();
        return failure(Reason::JournalFailed,
                       error.isEmpty() ? u"the migration journal could not be written"_s : error);
    }

    V8MigrationArchive::CreateOptions archiveOptions;
    archiveOptions.privateDirectory = options.dataDirectory;
    const V8MigrationArchive::Result archive =
        V8MigrationArchive::create(db, archiveDir, key, archiveOptions);
    if (!archive.ok || !archive.archiveVerified || !archive.restoreVerified) {
        releaseWithDb();
        return failure(Reason::ArchiveFailed,
                       archive.error.isEmpty() ? u"the V8 archive could not be verified"_s : archive.error);
    }
    journal.archivePath = archive.archivePath;
    if (!writeJournal(journalFile, journal, &error)) {
        releaseWithDb();
        return failure(Reason::JournalFailed, error);
    }
    if (options.failPoint == FailPoint::AfterArchive) {
        releaseWithDb();
        Result result = failure(Reason::InjectedFailure, u"injected failure after archive"_s);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }

    // The marker is written before the V9 open and therefore survives into the
    // V9 file. It binds an unfinished V9 state to this exact journal.
    if (!db.setMeta(MigrationIdKey, journal.migrationId)) {
        releaseWithDb();
        return failure(Reason::JournalFailed, u"the migration marker could not be written"_s);
    }

    db.close();
    if (!V9Migration::openProtectedV9(db, livePath, &error)) {
        const Result rolled = restoreFromArchive(journal, key, journalFile, {});
        releaseAtPath();
        if (!rolled.ok)
            return failure(Reason::V9OpenFailed,
                           error + u" / rollback: "_s + rolled.error);
        return failure(Reason::V9OpenFailed, error + u" / rolled back to V8"_s);
    }

    if (options.failPoint == FailPoint::AfterV9SchemaBeforeFingerprint) {
        releaseWithDb();
        Result result = failure(Reason::InjectedFailure,
                                u"injected failure before the V9 schema fingerprint"_s);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }

    const auto schemaFingerprint = databaseFingerprint(db, &error);
    if (!schemaFingerprint) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, {});
        releaseAtPath();
        return failure(Reason::FingerprintFailed,
                       rolled.ok ? error + u" / rolled back to V8"_s
                                 : error + u" / rollback: "_s + rolled.error);
    }
    journal.stage = Stage::V9Schema;
    journal.schemaFingerprint = *schemaFingerprint;
    if (!writeJournal(journalFile, journal, &error)) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::JournalFailed,
                       rolled.ok ? error + u" / rolled back to V8"_s
                                 : error + u" / rollback: "_s + rolled.error);
    }
    if (options.failPoint == FailPoint::AfterV9Open) {
        releaseWithDb();
        Result result = failure(Reason::InjectedFailure, u"injected failure after V9 open"_s);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.schemaFingerprint = journal.schemaFingerprint;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }
    if (options.failPoint == FailPoint::RollbackAfterV9Open) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        Result result = failure(Reason::InjectedFailure,
                                rolled.ok ? u"injected rollback after V9 open / rolled back to V8"_s
                                          : u"injected rollback after V9 open / rollback: "_s
                                                + rolled.error);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }

    Store store(&db);
    if (store.catchUp() < 0) {
        const QString catchUpError = store.lastError();
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::CatchUpFailed,
                       rolled.ok ? catchUpError + u" / rolled back to V8"_s
                                 : catchUpError + u" / rollback: "_s + rolled.error);
    }
    const auto afterCatchUp = databaseFingerprint(db, &error);
    if (!afterCatchUp) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::FingerprintFailed,
                       rolled.ok ? error + u" / rolled back to V8"_s
                                 : error + u" / rollback: "_s + rolled.error);
    }
    journal.schemaFingerprint = *afterCatchUp;
    if (!writeJournal(journalFile, journal, &error)) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::JournalFailed,
                       rolled.ok ? error + u" / rolled back to V8"_s
                                 : error + u" / rollback: "_s + rolled.error);
    }
    if (options.failPoint == FailPoint::AfterCatchUp) {
        releaseWithDb();
        Result result = failure(Reason::InjectedFailure, u"injected failure after catch-up"_s);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.schemaFingerprint = journal.schemaFingerprint;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }

    const V9BaselineInitializer::Result init =
        V9BaselineInitializer::initialize(db, archive, options.baseline);
    if (!init.ok) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::BaselineFailed,
                       rolled.ok ? init.error + u" / rolled back to V8"_s
                                 : init.error + u" / rollback: "_s + rolled.error);
    }

    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
    if (!context.loaded || context.context.state != V9HistoryGate::State::V9Active
        || context.context.baselineId != init.baselineId
        || db.deviceId() != init.newDeviceId) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::VerifyFailed,
                       rolled.ok ? u"the V9 context is not active after migration / rolled back to V8"_s
                                 : u"the V9 context is not active after migration / rollback: "_s
                                       + rolled.error);
    }

    const auto postFingerprint = fingerprint(db, &error);
    if (!postFingerprint) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, journal.schemaFingerprint);
        releaseAtPath();
        return failure(Reason::FingerprintFailed,
                       rolled.ok ? error + u" / rolled back to V8"_s
                                 : error + u" / rollback: "_s + rolled.error);
    }
    if (options.failPoint == FailPoint::AfterInitializer) {
        releaseWithDb();
        Result result = failure(Reason::InjectedFailure, u"injected failure before active journal"_s);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.schemaFingerprint = journal.schemaFingerprint;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }

    journal.stage = Stage::Active;
    journal.newDeviceId = init.newDeviceId;
    journal.baselineHash = init.v8BaselineHash;
    journal.baselineId = init.baselineId;
    journal.postFingerprint = *postFingerprint;
    if (!writeJournal(journalFile, journal, &error)) {
        db.close();
        const Result rolled = restoreFromArchive(journal, key, journalFile, *postFingerprint);
        releaseAtPath();
        return failure(Reason::JournalFailed,
                       rolled.ok ? error + u" / rolled back to V8"_s
                                 : error + u" / rollback: "_s + rolled.error);
    }

    // The active journal is authoritative; the marker is no longer needed.
    // A foreign marker or a failed removal means the migration must not be
    // reported as a complete success.
    QString markerError;
    if (!clearMarker(db, journal, &markerError)) {
        releaseWithDb();
        Result result = failure(Reason::RecoveryUnsafe,
                                markerError.isEmpty()
                                    ? u"the migration marker could not be cleared"_s
                                    : markerError);
        result.archivePath = journal.archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal.oldDeviceId;
        result.archiveAvailable = QFileInfo::exists(journal.archivePath);
        return result;
    }
    if (!releaseWithDb())
        return failure(Reason::LeaseFailed, u"the migration lease could not be released"_s);

    Result result;
    result.ok = true;
    result.archivePath = journal.archivePath;
    result.journalPath = journalFile;
    result.oldDeviceId = journal.oldDeviceId;
    result.newDeviceId = init.newDeviceId;
    result.baselineHash = init.v8BaselineHash;
    result.baselineId = init.baselineId;
    result.archivedRows = init.archivedRows;
    result.postFingerprint = *postFingerprint;
    result.schemaFingerprint = *afterCatchUp;
    result.archiveAvailable = true;
    return result;
}

V9Migration::Result V9Migration::recover(const QString &livePath, const QString &dataDirectory,
                                         QString *error)
{
    V9RecoveryLock recoveryLock(livePath);
    if (!recoveryLock.acquire(error))
        return failure(Reason::LockFailed,
                       error && !error->isEmpty() ? *error
                                                   : u"the recovery lock is owned by another process"_s);
    QString accessError;
    if (!Database::beginRecoveryAccess(livePath, nullptr, &accessError))
        return failure(Reason::RecoveryUnsafe,
                       accessError.isEmpty() ? u"a local database access is still active"_s
                                             : accessError);

    const QString journalFile = journalPath(dataDirectory);
    auto journal = readJournal(journalFile, error);
    if (!journal)
        return failure(Reason::NoJournal, error ? *error : u"no migration journal exists"_s);
    if (!validateJournalPaths(*journal, livePath, dataDirectory, error))
        return failure(Reason::WrongPath, error ? *error : u"the journal path does not match"_s);
    const QByteArray key = loadArchiveKey(dataDirectory, error);
    if (key.size() != KeySize)
        return failure(Reason::KeyFailed, error ? *error : u"the migration key is unavailable"_s);

    const LiveState live = inspectLive(livePath, journal->oldDeviceId);

    if (journal->stage == Stage::Prepared) {
        switch (live.kind) {
        case LiveKind::ValidV8:
            return finishAsV8(*journal, journalFile, error);
        case LiveKind::Missing:
        case LiveKind::MissingWithSidecars:
            return failure(Reason::LiveMissing, live.error);
        case LiveKind::Unreadable:
            return failure(Reason::LiveUnreadable, live.error);
        case LiveKind::V9Active:
            return failure(Reason::RecoveryUnsafe,
                           u"an active V9 state has no matching migration journal stage"_s);
        case LiveKind::V9Incomplete:
            break;
        }
    }

    if (journal->stage == Stage::Active) {
        if (live.kind != LiveKind::V9Active)
            return failure(Reason::RecoveryUnsafe,
                           u"the active journal does not match a valid active V9 database"_s);
        Database db;
        QString openError;
        if (!V9Migration::openProtectedV9(db, livePath, &openError))
            return failure(Reason::LiveUnreadable, openError);
        const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
        const bool matching = context.loaded && context.context.state == V9HistoryGate::State::V9Active
                              && context.context.baselineId == journal->baselineId
                              && db.deviceId() == journal->newDeviceId;
        if (!matching) {
            db.close();
            return failure(Reason::RecoveryUnsafe,
                           u"the active V9 context is damaged or belongs to another state"_s);
        }
        const auto current = fingerprint(db, &openError);
        if (!current || journal->postFingerprint.size() != FingerprintSize) {
            db.close();
            return failure(Reason::RecoveryUnsafe,
                           u"the active V9 database has no valid post-migration fingerprint"_s);
        }
        // A healthy active context with a valid fingerprint is usable. New
        // user data changes the fingerprint but is not a migration failure.
        // The journal keeps the original value, so rollback() still refuses.
        const bool sameAsMigration = *current == journal->postFingerprint;
        if (!clearMigrationCoordinator(db, *journal, &openError)) {
            db.close();
            return failure(Reason::RecoveryUnsafe, openError);
        }
        if (!clearMarker(db, *journal, &openError)) {
            db.close();
            return failure(Reason::RecoveryUnsafe, openError);
        }
        db.close();
        Result result = successFromJournal(*journal, journalFile);
        result.newDataSinceMigration = !sameAsMigration;
        return result;
    }

    if (journal->stage == Stage::V9Schema || journal->stage == Stage::Prepared) {
        if (live.kind == LiveKind::ValidV8)
            return finishAsV8(*journal, journalFile, error);
        if (live.kind == LiveKind::V9Active) {
            Database db;
            QString openError;
            if (!V9Migration::openProtectedV9(db, livePath, &openError))
                return failure(Reason::LiveUnreadable, openError);
            if (!markerMatches(db, *journal)) {
                db.close();
                return failure(Reason::RecoveryUnsafe,
                               u"the active V9 database carries no matching migration marker"_s);
            }
            const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
            const auto current = fingerprint(db, &openError);
            if (!context.loaded || context.context.state != V9HistoryGate::State::V9Active
                || !current) {
                db.close();
                return failure(Reason::RecoveryUnsafe,
                               u"the unfinished V9 baseline is not valid"_s);
            }
            Journal active = *journal;
            active.stage = Stage::Active;
            active.baselineId = context.context.baselineId;
            active.newDeviceId = db.deviceId();
            active.baselineHash = db.meta(V9BaselineInitializer::BaselineHashKey);
            active.postFingerprint = *current;
            if (!writeJournal(journalFile, active, &openError)) {
                db.close();
                return failure(Reason::JournalFailed, openError);
            }
            if (!clearMigrationCoordinator(db, active, &openError)) {
                db.close();
                return failure(Reason::RecoveryUnsafe, openError);
            }
            if (!clearMarker(db, active, &openError)) {
                db.close();
                return failure(Reason::RecoveryUnsafe, openError);
            }
            db.close();
            return successFromJournal(active, journalFile);
        }
        if (live.kind == LiveKind::V9Incomplete) {
            Database db;
            QString openError;
            if (!V9Migration::openProtectedV9(db, livePath, &openError))
                return failure(Reason::LiveUnreadable, openError);
            if (!markerMatches(db, *journal)) {
                db.close();
                return failure(Reason::RecoveryUnsafe,
                               u"the incomplete V9 database belongs to another migration"_s);
            }
            if (!journal->schemaFingerprint.isEmpty()) {
                const auto current = databaseFingerprint(db, &openError);
                if (!current || *current != journal->schemaFingerprint) {
                    db.close();
                    return failure(Reason::RecoveryUnsafe,
                                   u"the incomplete V9 state does not match its recorded schema fingerprint"_s);
                }
            }
            db.close();
            // Keep the journal at prepared/v9_schema until the semantic
            // comparison and the archive preparation have actually succeeded.
            // A temporary archive/file error must be repeatable on the next
            // recovery attempt, even when no schema fingerprint exists yet.
            return restoreFromArchive(*journal, key, journalFile, journal->schemaFingerprint);
        }
        return failure(live.kind == LiveKind::Unreadable ? Reason::LiveUnreadable
                                                          : Reason::LiveMissing,
                       live.error);
    }

    if (journal->stage == Stage::RollingBack) {
        if (live.kind == LiveKind::ValidV8)
            return finishAsV8(*journal, journalFile, error);
        if (live.kind == LiveKind::Missing) {
            if (journal->replacedPath.isEmpty() || !QFileInfo::exists(journal->replacedPath))
                return failure(Reason::LiveMissing,
                               u"the live database and its preserved backup are missing"_s);
            return restoreFromArchive(*journal, key, journalFile, {});
        }
        if (live.kind == LiveKind::MissingWithSidecars)
            return failure(Reason::LiveUnreadable, live.error);
        if (live.kind == LiveKind::Unreadable)
            return failure(Reason::LiveUnreadable, live.error);
        const QByteArray expected = journal->rollbackFingerprint.isEmpty()
                                        ? journal->schemaFingerprint
                                        : journal->rollbackFingerprint;
        if (expected.size() != FingerprintSize) {
            // A crash after the V9 open but before the schema fingerprint can
            // leave rolling_back with no fingerprint. The incomplete V9 state
            // may still be semantically compared with the archive; do not
            // replace this proof with an unverified current value.
            if (live.kind == LiveKind::V9Incomplete)
                return restoreFromArchive(*journal, key, journalFile, {});
            return failure(Reason::RecoveryUnsafe,
                           u"no valid fingerprint authorizes completing the rollback"_s);
        }
        return restoreFromArchive(*journal, key, journalFile, expected);
    }

    if (journal->stage == Stage::RolledBack) {
        if (live.kind == LiveKind::ValidV8)
            return finishAsV8(*journal, journalFile, error);
        return failure(Reason::RecoveryUnsafe,
                       u"a rolled-back journal does not match a valid V8 database"_s);
    }

    if (live.kind == LiveKind::ValidV8)
        return finishAsV8(*journal, journalFile, error);
    return failure(Reason::RecoveryUnsafe,
                   u"the failed migration state is not safe to repair automatically"_s);
}

V9Migration::Result V9Migration::rollback(const QString &livePath, const QString &dataDirectory,
                                          const QByteArray &expectedFingerprint, QString *error)
{
    V9RecoveryLock recoveryLock(livePath);
    if (!recoveryLock.acquire(error))
        return failure(Reason::LockFailed,
                       error && !error->isEmpty() ? *error
                                                   : u"the rollback lock is owned by another process"_s);
    QString accessError;
    if (!Database::beginRecoveryAccess(livePath, nullptr, &accessError))
        return failure(Reason::RecoveryUnsafe,
                       accessError.isEmpty() ? u"a local database access is still active"_s
                                             : accessError);

    const QString journalFile = journalPath(dataDirectory);
    auto journal = readJournal(journalFile, error);
    if (!journal) {
        if (QFileInfo::exists(journalFile))
            return failure(Reason::JournalUnreadable,
                           error && !error->isEmpty() ? *error
                                                      : u"the migration journal is unreadable"_s);
        return failure(Reason::NoJournal, error ? *error : u"no migration journal exists"_s);
    }
    if (!validateJournalPaths(*journal, livePath, dataDirectory, error))
        return failure(Reason::WrongPath, error ? *error : u"the journal path does not match"_s);
    if (journal->stage != Stage::Active)
        return failure(Reason::NoJournal, u"the migration is not active"_s);
    if (expectedFingerprint.size() != FingerprintSize)
        return failure(Reason::InvalidArgument,
                       u"the expected V9 migration fingerprint is missing or invalid"_s);
    if (journal->postFingerprint.size() != FingerprintSize)
        return failure(Reason::JournalUnreadable,
                       u"the original post-migration fingerprint is missing or invalid"_s);
    const QByteArray key = loadArchiveKey(dataDirectory, error);
    if (key.size() != KeySize)
        return failure(Reason::KeyFailed, error ? *error : u"the migration key is unavailable"_s);

    const LiveState live = inspectLive(livePath, journal->oldDeviceId);
    if (live.kind != LiveKind::V9Active)
        return failure(Reason::V9OpenFailed, u"the live database is not a valid active V9 database"_s);

    Database db;
    QString openError;
    if (!V9Migration::openProtectedV9(db, livePath, &openError))
        return failure(Reason::V9OpenFailed, openError);
    SyncCoordinator &coordinator = SyncCoordinator::instance();
    SyncCoordinator::Lease lease;
    QString leaseError;
    if (coordinator.beginCritical(SyncCoordinator::State::Migrating, &lease, 0, &leaseError, &db)
        != SyncCoordinator::BeginResult::Started) {
        db.close();
        return failure(Reason::ProtectedState,
                       leaseError.isEmpty() ? u"the rollback lease was refused"_s : leaseError);
    }
    bool leaseHeld = true;
    const auto releaseLease = [&]() {
        if (!leaseHeld)
            return;
        if (db.isOpen() && coordinator.endCritical(lease, &db)) {
            leaseHeld = false;
            return;
        }
        Database temp;
        QString tempError;
        const int schema = Database::schemaVersionOf(livePath);
        bool opened = false;
        if (schema == 8)
            opened = temp.open(livePath, &tempError);
        else if (schema == 9)
            opened = V9Migration::openProtectedV9(temp, livePath, &tempError);
        if (opened && coordinator.endCritical(lease, &temp))
            leaseHeld = false;
    };

    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
    if (!context.loaded || context.context.state != V9HistoryGate::State::V9Active
        || context.context.baselineId != journal->baselineId
        || db.deviceId() != journal->newDeviceId) {
        releaseLease();
        db.close();
        return failure(Reason::V9OpenFailed,
                       u"the live database is not the expected active V9 state"_s);
    }
    const auto current = fingerprint(db, error);
    if (!current) {
        releaseLease();
        db.close();
        return failure(Reason::FingerprintFailed,
                       error ? *error : u"the current V9 state is unreadable"_s);
    }
    if (*current != expectedFingerprint || *current != journal->postFingerprint) {
        releaseLease();
        db.close();
        return failure(Reason::NewDataPresent,
                       u"new V9 data exists; rollback would overwrite it"_s);
    }
    Journal rolling = *journal;
    rolling.stage = Stage::RollingBack;
    rolling.rollbackFingerprint = *current;
    if (!writeJournal(journalFile, rolling, error)) {
        releaseLease();
        db.close();
        return failure(Reason::JournalFailed, error ? *error : u"journal write failed"_s);
    }
    db.close();
    const Result result = restoreFromArchive(rolling, key, journalFile, *current);
    if (!result.ok)
        releaseLease();
    return result;
}

QString V9Migration::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid migration argument"_s;
    case Reason::DatabaseNotOpen: return u"database is not open"_s;
    case Reason::WrongSchema: return u"database is not V8"_s;
    case Reason::AlreadyV9: return u"database is already V9"_s;
    case Reason::ProtectedState: return u"database is in a protected state"_s;
    case Reason::JournalExists: return u"a migration journal already exists"_s;
    case Reason::JournalFailed: return u"migration journal write failed"_s;
    case Reason::JournalUnreadable: return u"migration journal is unreadable"_s;
    case Reason::KeyFailed: return u"migration archive key is unavailable"_s;
    case Reason::ArchiveFailed: return u"V8 archive creation failed"_s;
    case Reason::V9OpenFailed: return u"protected V9 open failed"_s;
    case Reason::CatchUpFailed: return u"V9 field catch-up failed"_s;
    case Reason::BaselineFailed: return u"V9 baseline initialization failed"_s;
    case Reason::VerifyFailed: return u"V9 verification failed"_s;
    case Reason::FingerprintFailed: return u"V9 fingerprint failed"_s;
    case Reason::RollbackFailed: return u"V8 archive rollback failed"_s;
    case Reason::NewDataPresent: return u"new V9 data prevents rollback"_s;
    case Reason::WrongPath: return u"journal path does not match the live database"_s;
    case Reason::LiveMissing: return u"live database is missing"_s;
    case Reason::LiveUnreadable: return u"live database is unreadable or has side files"_s;
    case Reason::ArchiveUnavailable: return u"V8 archive is unavailable"_s;
    case Reason::RecoveryUnsafe: return u"the migration state is not safe to repair automatically"_s;
    case Reason::RestoreInvalid: return u"the V8 restore copy is invalid"_s;
    case Reason::RecoveryFailed: return u"migration recovery failed"_s;
    case Reason::NoJournal: return u"no migration journal"_s;
    case Reason::InjectedFailure: return u"injected test failure"_s;
    case Reason::LeaseFailed: return u"the critical migration lease failed"_s;
    case Reason::LockFailed: return u"the recovery lock is unavailable"_s;
    }
    return u"unknown migration failure"_s;
}

} // namespace Qupil
