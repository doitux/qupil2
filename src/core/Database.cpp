// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "Database.h"

#include <algorithm>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QMutexLocker>
#include <QSqlError>
#include <QSqlQuery>
#include <QSysInfo>
#include <QUuid>

#include "Schema.h"
#include "Store.h"
#include "V9RecoveryLock.h"

using namespace Qt::StringLiterals;

namespace {

enum class DatabaseAccessPhase {
    Opening,
    Open,
    Closing,
};

struct OpenDatabaseState
{
    QString path;
    DatabaseAccessPhase phase = DatabaseAccessPhase::Opening;
    bool inTransaction = false;
};

QMutex s_openMutex;
QHash<const Qupil::Database *, OpenDatabaseState> s_openDatabases;
std::function<void(Qupil::Database::AccessTestPoint, const QString &)> s_accessHook;

QString normalizedDatabasePath(const QString &path)
{
    return path.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

QString phaseText(DatabaseAccessPhase phase)
{
    switch (phase) {
    case DatabaseAccessPhase::Opening: return u"is still opening"_s;
    case DatabaseAccessPhase::Open: return u"is open"_s;
    case DatabaseAccessPhase::Closing: return u"is still closing"_s;
    }
    return u"is in an unknown access state"_s;
}

void runAccessHook(Qupil::Database::AccessTestPoint point, const QString &path)
{
    if (s_accessHook)
        s_accessHook(point, path);
}

void setOpenDatabaseTransaction(const Qupil::Database *db, bool active)
{
    QMutexLocker locker(&s_openMutex);
    const auto it = s_openDatabases.find(db);
    if (it != s_openDatabases.end())
        it->inTransaction = active;
}

bool anyOpenDatabase(const QString &path, const Qupil::Database *except, bool requireTransaction)
{
    const QString normalized = normalizedDatabasePath(path);
    QMutexLocker locker(&s_openMutex);
    for (auto it = s_openDatabases.cbegin(); it != s_openDatabases.cend(); ++it) {
        if (it.key() == except || it.value().path != normalized)
            continue;
        if (!requireTransaction || it.value().inTransaction)
            return true;
    }
    return false;
}

bool columnExists(const QSqlDatabase &db, const QString &table, const QString &column, QString *error = nullptr)
{
    QSqlQuery q(db);
    if (!q.exec(u"PRAGMA table_info(%1)"_s.arg(table))) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    while (q.next())
        if (q.value(1).toString() == column)
            return true;
    return false;
}

bool v9ColumnDefinitionMatches(const QSqlDatabase &db, const Qupil::Schema::V9Column &required, QString *error)
{
    QSqlQuery q(db);
    if (!q.exec(u"PRAGMA table_info(%1)"_s.arg(required.table))) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    while (q.next()) {
        if (q.value(1).toString() != required.name)
            continue;
        const QString actualType = q.value(2).toString();
        const bool actualNotNull = q.value(3).toInt() != 0;
        const QString actualDefault = q.value(4).toString().trimmed();
        if (actualType.compare(required.type, Qt::CaseInsensitive) != 0 || actualNotNull != required.notNull
            || actualDefault != required.defaultValue) {
            if (error)
                *error = u"Schema 9 has an invalid definition for %1.%2."_s.arg(required.table, required.name);
            return false;
        }
        return true;
    }
    if (error)
        *error = u"Schema 9 is missing %1.%2."_s.arg(required.table, required.name);
    return false;
}

bool addColumnIfMissing(const QSqlDatabase &db, const QString &table, const QString &column,
                        const QString &definition, QString *error)
{
    QString problem;
    if (columnExists(db, table, column, &problem))
        return true;
    if (!problem.isEmpty()) {
        if (error)
            *error = problem;
        return false;
    }
    QSqlQuery q(db);
    if (!q.exec(u"ALTER TABLE %1 ADD COLUMN %2 %3"_s.arg(table, column, definition))) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool verifyV9Columns(const QSqlDatabase &db, QString *error)
{
    for (const Qupil::Schema::V9Column &column : Qupil::Schema::v9Columns())
        if (!v9ColumnDefinitionMatches(db, column, error))
            return false;
    return true;
}

bool parseSchemaVersion(const QVariant &value, int *version, QString *error)
{
    const QString text = value.toString();
    if (text.isEmpty()) {
        if (error)
            *error = QStringLiteral("The database has no schema version.");
        return false;
    }
    for (const QChar c : text) {
        const ushort code = c.unicode();
        if (code < '0' || code > '9') {
            if (error)
                *error = QStringLiteral("The database has an invalid schema version.");
            return false;
        }
    }
    bool ok = false;
    const int parsed = text.toInt(&ok);
    if (!ok || parsed <= 0) {
        if (error)
            *error = QStringLiteral("The database has an invalid schema version.");
        return false;
    }
    *version = parsed;
    return true;
}

bool readStoredSchemaVersion(const QSqlDatabase &db, int *version, QString *error)
{
    QSqlQuery q(db);
    if (!q.exec(u"SELECT value FROM meta WHERE key = 'schema_version'"_s)) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    if (!q.next()) {
        if (error)
            *error = QStringLiteral("The database has no schema version.");
        return false;
    }
    return parseSchemaVersion(q.value(0), version, error);
}

//! Sets \a present when any V9 column already exists. Returns false on a failed check.
bool hasAnyV9Column(const QSqlDatabase &db, bool *present, QString *error)
{
    *present = false;
    for (const Qupil::Schema::V9Column &column : Qupil::Schema::v9Columns()) {
        QString problem;
        if (columnExists(db, column.table, column.name, &problem)) {
            *present = true;
            return true;
        }
        if (!problem.isEmpty()) {
            if (error)
                *error = problem;
            return false;
        }
    }
    return true;
}

/*!
    Reads the schema version through a regular read-only SQLite connection. This
    makes committed WAL contents visible and lets SQLite handle an uncheckpointed
    WAL consistently. The main database and WAL are not written; the transient
    shared-memory lock state may change during the read-only access. Returns -1
    when the version cannot be read safely.
*/
int schemaVersionForProtectedOpen(const QString &path, QString *error)
{
    if (!QFileInfo::exists(path) || QFileInfo(path).size() == 0)
        return 0;

    const QString connection = u"qupil-check-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
    int version = 0;
    bool ok = false;
    QString problem;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
        db.setDatabaseName(path);
        db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
        ok = db.open();
        if (ok) {
            if (!readStoredSchemaVersion(db, &version, &problem))
                ok = false;
            db.close();
        } else {
            problem = db.lastError().text();
        }
        if (!ok) {
            if (problem.isEmpty())
                problem = db.lastError().text();
            if (problem.isEmpty())
                problem = QStringLiteral("This file is not a Qupil 2 database.");
            if (error)
                *error = problem;
        }
    }
    QSqlDatabase::removeDatabase(connection);
    return ok ? version : -1;
}

} // namespace

namespace Qupil {

Database::Database(QObject *parent)
    : QObject(parent)
    , m_connectionName(u"qupil-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

Database::~Database()
{
    close();
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

bool Database::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName) && connection().isOpen();
}

bool Database::exec(const QString &sql, QString *error)
{
    if (!m_path.isEmpty() && V9RecoveryLock::blocksWrites(m_path)) {
        if (error)
            *error = QStringLiteral("A V9 recovery owns this database; no SQL was executed.");
        return false;
    }
    QSqlQuery q(connection());
    if (!q.exec(sql)) {
        if (error)
            *error = q.lastError().text() + u" ("_s + sql.left(80) + u")"_s;
        return false;
    }
    return true;
}

bool Database::open(const QString &path, QString *error)
{
    return openInternal(path, Schema::Version, false, error);
}

bool Database::openInternal(const QString &path, int targetVersion, bool allowProtectedMigration, QString *error)
{
    if (V9RecoveryLock::blocksDatabaseOpen(path)) {
        if (error)
            *error = QStringLiteral("A V9 recovery owns this database until its final exchange.");
        return false;
    }
    close();
    m_path = path;
    m_schemaVersion = 0;

    if (targetVersion != 8 && targetVersion != 9) {
        if (error)
            *error = QStringLiteral("Unsupported database target version %1.").arg(targetVersion);
        return false;
    }

    // Protected migrations are test-only until the cutover approval exists. Check
    // before opening writable, so even WAL/SHM are untouched when refused.
    if (targetVersion >= 9 && !allowProtectedMigration) {
        if (error)
            *error = QStringLiteral("A protected schema migration was not approved.");
        return false;
    }

    // An empty main file with WAL/SHM/journal files is not a new database. Refuse
    // it instead of letting SQLite ignore or overwrite existing sidecar contents.
    const QFileInfo databaseFile(path);
    const bool hasDatabaseFile = databaseFile.exists() && databaseFile.size() > 0;
    const bool hasSidecarFile = QFileInfo::exists(path + u"-wal"_s)
                                || QFileInfo::exists(path + u"-shm"_s)
                                || QFileInfo::exists(path + u"-journal"_s);
    if (!hasDatabaseFile && hasSidecarFile) {
        if (error)
            *error = QStringLiteral("The database file is missing or empty, but SQLite sidecar files exist.");
        return false;
    }
    // Register the opening phase before the first database access. A recovery
    // that acquires its lock after this point sees the registration and
    // refuses; a recovery that already owns the lock makes this open abort.
    if (!beginOpenAccess(path, error))
        return false;

    // Every return after the Opening registration must leave no access state
    // behind. Existing explicit close() calls stay; this guard covers early
    // version/parse failures without duplicating cleanup in each branch.
    bool openSucceeded = false;
    struct OpenFailureCleanup
    {
        Database *db = nullptr;
        bool *succeeded = nullptr;
        ~OpenFailureCleanup()
        {
            if (!*succeeded)
                db->close();
        }
    } cleanup { this, &openSucceeded };

    const bool existed = hasDatabaseFile;
    if (existed) {
        const int existingVersion = schemaVersionForProtectedOpen(path, error);
        if (existingVersion < 0)
            return false;
        if (existingVersion > targetVersion) {
            if (error)
                *error = QStringLiteral("The database was created by a newer version of Qupil.");
            return false;
        }
        if (existingVersion > 0 && existingVersion < targetVersion && targetVersion >= 9
            && !allowProtectedMigration) {
            if (error)
                *error = QStringLiteral("A protected schema migration was not approved.");
            return false;
        }
    }

    // Only a permitted open may create a missing data directory.
    QDir().mkpath(QFileInfo(path).absolutePath());

    bool opened = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, m_connectionName);
        db.setDatabaseName(path);
        opened = db.open();
        if (!opened && error)
            *error = db.lastError().text();
    }
    if (!opened) {
        close();
        return false;
    }
    runAccessHook(AccessTestPoint::AfterSqliteOpen, path);
    // A recovery may have acquired the lock while SQLite was opening. Close
    // before any schema or metadata write and let recovery proceed alone.
    if (V9RecoveryLock::blocksDatabaseOpen(path)) {
        if (error)
            *error = QStringLiteral("A V9 recovery took ownership while this database was opening.");
        close();
        return false;
    }
    // These are connection settings and do not write the database. journal_mode
    // is deliberately set only after the version/migration decision.
    exec(u"PRAGMA foreign_keys = OFF"_s);
    exec(u"PRAGMA busy_timeout = 10000"_s);   // the sync writes from a second connection

    int version = 0;
    if (!existed || !connection().tables().contains(u"meta"_s)) {
        if (existed && !connection().tables().isEmpty()) {
            if (error)
                *error = QStringLiteral("This file is not a Qupil 2 database.");
            close();
            return false;
        }
        if (!createSchema(targetVersion, error)) {
            close();
            return false;
        }
        version = targetVersion;
    } else {
        // Check the version before any persistent PRAGMA or migration. This also
        // catches a concurrent change between the read-only preflight and now.
        if (!readStoredSchemaVersion(connection(), &version, error)) {
            close();
            return false;
        }
        if (version > targetVersion) {
            if (error)
                *error = QStringLiteral("The database was created by a newer version of Qupil.");
            close();
            return false;
        }
        if (version < 9) {
            // V9 columns without the matching version are inconsistent. Never
            // migrate, repair or compact such a database automatically.
            bool v9Present = false;
            if (!hasAnyV9Column(connection(), &v9Present, error)) {
                close();
                return false;
            }
            if (v9Present) {
                if (error)
                    *error = QStringLiteral("The database schema contradicts its stored version.");
                close();
                return false;
            }
        }
        if (version < targetVersion) {
            if (!migrate(version, targetVersion, error)) {
                close();
                return false;
            }
        } else if (version >= 9 && !verifyV9Columns(connection(), error)) {
            // An existing V9 database must be complete before any persistent
            // PRAGMA changes its journal mode.
            close();
            return false;
        }
        version = targetVersion;
    }

    exec(u"PRAGMA journal_mode = WAL"_s);
    exec(u"PRAGMA synchronous = NORMAL"_s);

    m_deviceId = meta(u"device_id"_s);
    if (m_deviceId.isEmpty())
        resetDeviceId();
    m_localOrigin = originNumber(m_deviceId);
    m_clock.restore(meta(u"hlc_ms"_s, u"0"_s).toLongLong(), meta(u"hlc_counter"_s, u"0"_s).toInt());

    // The change log is the truth for sequence numbers and the clock, even after a crash
    QSqlQuery q(connection());
    q.prepare(u"SELECT seq, time FROM change_log WHERE origin = ? ORDER BY seq DESC LIMIT 1"_s);
    q.addBindValue(m_localOrigin);
    m_localSeq = 0;
    if (q.exec() && q.next()) {
        m_localSeq = q.value(0).toLongLong();
        m_clock.observe(q.value(1).toLongLong());
    }
    if (V9RecoveryLock::blocksDatabaseOpen(path)) {
        if (error)
            *error = QStringLiteral("A V9 recovery took ownership while this database was opening.");
        close();
        return false;
    }
    m_schemaVersion = version;
    promoteOpenAccess();
    openSucceeded = true;
    return true;
}

void Database::close()
{
    // Keep the connection registered as closing until SQLite is really closed
    // and the clock metadata was persisted. Recovery therefore cannot see a
    // half-closed connection as free.
    const bool wasRegistered = markClosingAccess(this);
    if (wasRegistered)
        runAccessHook(AccessTestPoint::AfterCloseMarked, m_path);
    if (QSqlDatabase::contains(m_connectionName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
            if (db.isOpen()) {
                // Do not write a clock for a database that never opened successfully
                // (e.g. a refused or failed protected V9 migration).
                if (m_schemaVersion > 0)
                    persistClock();
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(m_connectionName);
    }
    m_txDepth = 0;
    m_schemaVersion = 0;
    m_originNumbers.clear();
    m_originIds.clear();
    removeOpenAccess(this);
}

bool Database::beginOpenAccess(const QString &path, QString *error)
{
    runAccessHook(AccessTestPoint::BeforeOpenRegistration, path);
    {
        QMutexLocker locker(&s_openMutex);
        s_openDatabases.insert(this, { normalizedDatabasePath(path), DatabaseAccessPhase::Opening, false });
    }
    runAccessHook(AccessTestPoint::AfterOpenRegistration, path);
    if (V9RecoveryLock::blocksDatabaseOpen(path)) {
        removeOpenAccess(this);
        if (error)
            *error = QStringLiteral("A V9 recovery owns this database until its final exchange.");
        return false;
    }
    return true;
}

void Database::promoteOpenAccess()
{
    QMutexLocker locker(&s_openMutex);
    const auto it = s_openDatabases.find(this);
    if (it != s_openDatabases.end())
        it->phase = DatabaseAccessPhase::Open;
}

bool Database::markClosingAccess(const Database *db)
{
    if (!db)
        return false;
    QMutexLocker locker(&s_openMutex);
    const auto it = s_openDatabases.find(db);
    if (it == s_openDatabases.end())
        return false;
    it->phase = DatabaseAccessPhase::Closing;
    it->inTransaction = false;
    return true;
}

void Database::removeOpenAccess(const Database *db)
{
    QMutexLocker locker(&s_openMutex);
    s_openDatabases.remove(db);
}

void Database::setAccessHookForTest(std::function<void(AccessTestPoint, const QString &)> hook)
{
    s_accessHook = std::move(hook);
}

bool Database::beginRecoveryAccess(const QString &path, const Database *except, QString *error)
{
    const QString normalized = normalizedDatabasePath(path);
    QMutexLocker locker(&s_openMutex);
    for (auto it = s_openDatabases.cbegin(); it != s_openDatabases.cend(); ++it) {
        if (it.key() == except || it.value().path != normalized)
            continue;
        if (error) {
            *error = it.value().inTransaction
                         ? u"another local database write transaction is still active"_s
                         : u"another local database connection %1"_s.arg(phaseText(it.value().phase));
        }
        return false;
    }
    return true;
}

bool Database::isOpenAccess(const Database *db)
{
    QMutexLocker locker(&s_openMutex);
    const auto it = s_openDatabases.constFind(db);
    return it != s_openDatabases.cend() && it->phase == DatabaseAccessPhase::Open;
}

bool Database::createSchema(int targetVersion, QString *error)
{
    if (!transaction())
        return false;
    for (const QString &sql : Schema::createStatements(targetVersion)) {
        if (!exec(sql, error)) {
            rollback();
            return false;
        }
    }
    if (targetVersion >= 9 && !verifyV9Columns(connection(), error)) {
        rollback();
        return false;
    }
    if (!setMeta(u"schema_version"_s, QString::number(targetVersion))
        || !setMeta(u"created"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate))) {
        if (error)
            *error = connection().lastError().text();
        rollback();
        return false;
    }
    return commit();
}

bool Database::migrate(int from, int to, QString *error)
{
    // A copy of the file as it was, in case something goes wrong
    if (!m_migrationBackup.isEmpty() && !backupTo(m_migrationBackup, error))
        return false;
    if (!transaction()) {
        if (error)
            *error = connection().lastError().text();
        return false;
    }
    // One step per version (1 is the first)
    const QList<QPair<int, QString>> steps = {
        { 2, u"ALTER TABLE library_item ADD COLUMN number INTEGER NOT NULL DEFAULT 0"_s },
    };
    for (const auto &[version, sql] : steps) {
        if (from < version && !exec(sql, error)) {
            rollback();
            return false;
        }
    }
    if (from < 3 && !migrateSyncTables(error)) {
        rollback();
        return false;
    }
    if (from < 4 && !migrateRenamedFields(from, error)) {
        rollback();
        return false;
    }
    // New entities: their tables, and the changes the log may already hold for them
    // (received while this device was older) are applied by Store::catchUp()
    QStringList catchUp;
    for (const Schema::AddedEntity &added : Schema::addedEntities()) {
        if (from >= added.version || added.version > to)
            continue;
        for (const QString &sql : Schema::createStatements(to)) {
            if (sql.startsWith(u"CREATE TABLE "_s + added.entity + u" ("_s)
                || sql.startsWith(u"CREATE INDEX idx_"_s + added.entity + u'_')) {
                QString create = sql;
                create.replace(u"CREATE TABLE "_s, u"CREATE TABLE IF NOT EXISTS "_s)
                    .replace(u"CREATE INDEX "_s, u"CREATE INDEX IF NOT EXISTS "_s);
                if (!exec(create, error)) {
                    rollback();
                    return false;
                }
            }
        }
        catchUp << added.entity;
    }
    // New fields of existing entities: the column, and (entity.field) the values the log
    // already holds for them
    for (const Schema::AddedField &added : Schema::addedFields()) {
        if (from >= added.version || added.version > to)
            continue;
        // V9 fields are only in the versioned entity view, not in the
        // productive V8 view. Use the view of the version that introduced
        // the field; the later V9 bundle stays idempotent.
        const EntityDef *def = Schema::entityForVersion(added.entity, added.version);
        if (!def) {
            rollback();
            return false;
        }
        const auto field = std::find_if(def->fields.cbegin(), def->fields.cend(),
                                        [&](const FieldDef &f) { return f.name == added.field; });
        if (field == def->fields.cend()) {
            rollback();
            return false;
        }
        QSqlQuery columns(connection());
        bool there = false;
        if (columns.exec(u"PRAGMA table_info(%1)"_s.arg(added.entity)))
            while (columns.next())
                there = there || columns.value(1).toString() == added.field;
        if (!there && !exec(u"ALTER TABLE %1 ADD COLUMN %2 %3 NOT NULL DEFAULT %4"_s
                                .arg(added.entity, field->name, field->type, field->defaultValue), error)) {
            rollback();
            return false;
        }
        catchUp << added.entity + u'.' + added.field;
    }
    if (!catchUp.isEmpty() && !setMeta(u"catch_up"_s, catchUp.join(u','))) {
        rollback();
        return false;
    }
    // V9 is one atomic bundle. Never write schema_version 9 without all three columns.
    if (to >= 9 && from < 9) {
        for (const Qupil::Schema::V9Column &column : Qupil::Schema::v9Columns()) {
            const QString definition = u"%1 %2 DEFAULT %3"_s.arg(
                column.type, column.notNull ? u"NOT NULL"_s : QString(), column.defaultValue);
            if (!addColumnIfMissing(connection(), column.table, column.name, definition, error)) {
                rollback();
                return false;
            }
        }
        if (!verifyV9Columns(connection(), error)) {
            rollback();
            return false;
        }
    }
    if (!setMeta(u"schema_version"_s, QString::number(to)) || !commit()) {
        if (error)
            *error = connection().lastError().text();
        rollback();
        return false;
    }
    // Gives the space back (and leaves nothing of removed columns in the file)
    exec(u"VACUUM"_s);
    return true;
}

namespace {

//! The CREATE statement of a sync table for \a version, optionally under another name
QString createStatement(int version, const QString &table, const QString &as = {})
{
    const QString prefix = u"CREATE TABLE "_s + table + u" ("_s;
    for (const QString &sql : Schema::createStatements(version)) {
        if (sql.startsWith(prefix))
            return as.isEmpty() ? sql : u"CREATE TABLE "_s + as + sql.mid(prefix.size() - 2);
    }
    return {};
}

QString compactJson(const QJsonObject &o)
{
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

} // namespace

/*!
    Schema 3: device ids become local numbers, the clock text
    ("<ms>.<counter>.<device>") a number, the log one row per record and write
    instead of one per field. Every change keeps its device and sequence number,
    so devices that were synchronised before stay in step.
*/
bool Database::migrateSyncTables(QString *error)
{
    QSqlQuery q(connection());
    bool old = false;
    if (q.exec(u"PRAGMA table_info(change_log)"_s)) {
        while (q.next())
            old = old || q.value(1).toString() == u"hlc"_s;
    }
    if (!old)
        return true;   // already the new layout

    const QStringList prepare = {
        u"DROP INDEX IF EXISTS idx_change_log_hlc"_s,
        u"ALTER TABLE change_log RENAME TO change_log_v2"_s,
        u"ALTER TABLE field_clock RENAME TO field_clock_v2"_s,
        createStatement(Schema::Version, u"change_log"_s),
        createStatement(Schema::Version, u"field_clock"_s),
        createStatement(Schema::Version, u"origin"_s),
    };
    for (const QString &sql : prepare) {
        if (!exec(sql, error))
            return false;
    }
    if (const QString me = meta(u"device_id"_s); !me.isEmpty())
        originNumber(me);   // this device gets number 1

    const auto failed = [error](const QSqlQuery &query) {
        if (error)
            *error = query.lastError().text();
        return false;
    };
    QSqlQuery read(connection());
    read.setForwardOnly(true);
    QSqlQuery write(connection());
    if (!read.exec(u"SELECT origin, seq, hlc, entity, row_id, field, value FROM change_log_v2"_s))
        return failed(read);
    write.prepare(u"INSERT INTO change_log (origin, seq, time, entity, row_id, data) VALUES (?, ?, ?, ?, ?, ?)"_s);
    while (read.next()) {
        qint64 time = 0;
        HybridClock::parse(read.value(2).toString(), &time);
        const QJsonArray value = QJsonDocument::fromJson(read.value(6).toString().toUtf8()).array();
        write.addBindValue(originNumber(read.value(0).toString()));
        write.addBindValue(read.value(1).toLongLong());
        write.addBindValue(time);
        write.addBindValue(read.value(3).toString());
        write.addBindValue(read.value(4).toString());
        write.addBindValue(compactJson({ { read.value(5).toString(), value.isEmpty() ? QJsonValue() : value.first() } }));
        if (!write.exec())
            return failed(write);
    }
    if (!read.exec(u"SELECT entity, row_id, field, hlc FROM field_clock_v2"_s))
        return failed(read);
    write.prepare(u"INSERT INTO field_clock (entity, row_id, field, time, origin) VALUES (?, ?, ?, ?, ?)"_s);
    while (read.next()) {
        qint64 time = 0;
        QString device;
        if (!HybridClock::parse(read.value(3).toString(), &time, &device))
            continue;
        write.addBindValue(read.value(0).toString());
        write.addBindValue(read.value(1).toString());
        write.addBindValue(read.value(2).toString());
        write.addBindValue(time);
        write.addBindValue(originNumber(device));
        if (!write.exec())
            return failed(write);
    }
    read.finish();
    return exec(u"DROP TABLE change_log_v2"_s, error) && exec(u"DROP TABLE field_clock_v2"_s, error)
           && compactChangeLog(error);
}

/*!
    Schema 4: renamed fields (Schema::renamedFields(), e.g. the parent's occupation
    became a note about the parent). Value, clock and the log rows that carry the
    value move to the new name in place, without a new change: like the
    conversion of the archives, every device does the same with its own copies,
    so devices that were in step stay in step. The old column is removed.

    A device that was still on an older build may have received values a newer
    one wrote under the new name: they are in its log but were not applied (the
    field was unknown). They are applied now where they are the newest.
*/
bool Database::migrateRenamedFields(int from, QString *error)
{
    const auto failed = [error](const QSqlQuery &query) {
        if (error)
            *error = query.lastError().text();
        return false;
    };
    QList<Schema::RenamedField> renamed;
    for (const Schema::RenamedField &r : Schema::renamedFields()) {
        if (r.version > from)
            renamed << r;
    }
    struct Pending
    {
        QString entity, rowId, field;
        QVariant value;
        qint64 time = 0;
        int origin = 0;
    };
    QList<Pending> pending;
    QStringList entities;
    for (const Schema::RenamedField &r : std::as_const(renamed)) {
        if (!entities.contains(r.entity))
            entities << r.entity;
    }

    for (const QString &entity : std::as_const(entities)) {
        const EntityDef *def = Schema::entity(entity);
        QStringList columns;
        QSqlQuery info(connection());
        if (!info.exec(u"PRAGMA table_info(%1)"_s.arg(entity)))
            return failed(info);
        while (info.next())
            columns << info.value(1).toString();

        QSqlQuery q(connection());
        QStringList like;
        for (const Schema::RenamedField &r : std::as_const(renamed)) {
            if (r.entity != entity)
                continue;
            // The value under the new name
            if (!columns.contains(r.to)) {
                const auto f = std::find_if(def->fields.cbegin(), def->fields.cend(),
                                            [&r](const FieldDef &fd) { return fd.name == r.to; });
                const QString type = f != def->fields.cend() ? f->type : u"TEXT"_s;
                const QString fallback = f != def->fields.cend() ? f->defaultValue : u"''"_s;
                if (!exec(u"ALTER TABLE %1 ADD COLUMN %2 %3 NOT NULL DEFAULT %4"_s.arg(entity, r.to, type, fallback), error))
                    return false;
            }
            if (columns.contains(r.from) && !exec(u"UPDATE %1 SET %2 = %3"_s.arg(entity, r.to, r.from), error))
                return false;
            // Its clock (a clock under the new name cannot exist yet; if it does, it stays)
            q.prepare(u"UPDATE OR IGNORE field_clock SET field = ? WHERE entity = ? AND field = ?"_s);
            q.addBindValue(r.to);
            q.addBindValue(entity);
            q.addBindValue(r.from);
            if (!q.exec())
                return failed(q);
            q.prepare(u"DELETE FROM field_clock WHERE entity = ? AND field = ?"_s);
            q.addBindValue(entity);
            q.addBindValue(r.from);
            if (!q.exec())
                return failed(q);
            like << u"data LIKE '%\"%1\"%'"_s.arg(r.from) << u"data LIKE '%\"%1\"%'"_s.arg(r.to);
        }

        // The log rows that carry one of the names
        QSqlQuery read(connection());
        read.prepare(u"SELECT origin, seq, time, row_id, data FROM change_log WHERE entity = ? AND (%1)"_s
                         .arg(like.join(u" OR "_s)));
        read.addBindValue(entity);
        if (!read.exec())
            return failed(read);
        struct Row
        {
            int origin;
            qint64 seq;
            QString data;
        };
        QList<Row> rewritten;
        while (read.next()) {
            QJsonObject data = QJsonDocument::fromJson(read.value(4).toString().toUtf8()).object();
            bool changed = false;
            for (const Schema::RenamedField &r : std::as_const(renamed)) {
                if (r.entity != entity)
                    continue;
                if (data.contains(r.from)) {
                    if (!data.contains(r.to))
                        data.insert(r.to, data.value(r.from));
                    data.remove(r.from);
                    changed = true;
                } else if (data.contains(r.to)) {
                    // Written by a newer build while this device was older
                    pending.append({ entity, read.value(3).toString(), r.to, data.value(r.to).toVariant(),
                                     read.value(2).toLongLong(), read.value(0).toInt() });
                }
            }
            if (changed)
                rewritten.append({ read.value(0).toInt(), read.value(1).toLongLong(), compactJson(data) });
        }
        read.finish();
        q.prepare(u"UPDATE change_log SET data = ? WHERE origin = ? AND seq = ?"_s);
        for (const Row &row : std::as_const(rewritten)) {
            q.addBindValue(row.data);
            q.addBindValue(row.origin);
            q.addBindValue(row.seq);
            if (!q.exec())
                return failed(q);
        }

        // The old column goes (SQLite 3.35+); where it cannot, it is at least emptied
        for (const Schema::RenamedField &r : std::as_const(renamed)) {
            if (r.entity != entity || !columns.contains(r.from))
                continue;
            if (!exec(u"ALTER TABLE %1 DROP COLUMN %2"_s.arg(entity, r.from))
                && !exec(u"UPDATE %1 SET %2 = ''"_s.arg(entity, r.from), error))
                return false;
        }
    }

    // Values a newer build wrote under the new name: applied where they are the newest
    std::sort(pending.begin(), pending.end(), [](const Pending &a, const Pending &b) { return a.time < b.time; });
    QSqlQuery clock(connection());
    QSqlQuery write(connection());
    for (const Pending &p : std::as_const(pending)) {
        clock.prepare(u"SELECT field, time, origin FROM field_clock WHERE entity = ? AND row_id = ? AND field IN ('', ?) "
                      u"ORDER BY field DESC LIMIT 1"_s);
        clock.addBindValue(p.entity);
        clock.addBindValue(p.rowId);
        clock.addBindValue(p.field);
        if (!clock.exec())
            return failed(clock);
        if (clock.next()) {
            const qint64 time = clock.value(1).toLongLong();
            const int origin = clock.value(2).toInt();
            const bool newer = p.time != time ? p.time > time : (p.origin != origin && originId(p.origin) > originId(origin));
            if (!newer)
                continue;
        }
        write.prepare(u"UPDATE %1 SET %2 = ? WHERE id = ?"_s.arg(p.entity, p.field));
        write.addBindValue(p.value);
        write.addBindValue(p.rowId);
        if (!write.exec())
            return failed(write);
        if (write.numRowsAffected() == 0)
            continue;   // no such record
        write.prepare(u"INSERT INTO field_clock (entity, row_id, field, time, origin) VALUES (?, ?, ?, ?, ?) "
                      u"ON CONFLICT(entity, row_id, field) DO UPDATE SET time = excluded.time, origin = excluded.origin"_s);
        write.addBindValue(p.entity);
        write.addBindValue(p.rowId);
        write.addBindValue(p.field);
        write.addBindValue(p.time);
        write.addBindValue(p.origin);
        if (!write.exec())
            return failed(write);
    }
    return true;
}

bool Database::compactChangeLog(QString *error)
{
    const bool v9 = m_schemaVersion >= 9;
    if (!transaction()) {
        if (error)
            *error = connection().lastError().text();
        return false;
    }

    // Check the actual table structure inside the same transaction as the rewrite.
    // A concurrent V9 migration after this read makes the first write fail with a
    // SQLite snapshot/schema conflict, which is rolled back below.
    QString problem;
    const bool hasSchemaColumn = columnExists(connection(), u"change_log"_s, u"schema"_s, &problem);
    if (!problem.isEmpty()) {
        rollback();
        if (error)
            *error = problem;
        return false;
    }
    if (v9) {
        if (!hasSchemaColumn) {
            rollback();
            if (error)
                *error = QStringLiteral("Schema 9 change log is missing its schema column.");
            return false;
        }
        if (!verifyV9Columns(connection(), error)) {
            rollback();
            return false;
        }
        // Only schema versions this opened database knows may be compacted.
        // Unknown (-1) is allowed and stays separate; anything else outside
        // 1..m_schemaVersion is rejected before the rebuild starts.
        QSqlQuery schemaCheck(connection());
        if (!schemaCheck.exec(u"SELECT DISTINCT schema FROM change_log"_s)) {
            rollback();
            if (error)
                *error = schemaCheck.lastError().text();
            return false;
        }
        while (schemaCheck.next()) {
            const int schema = schemaCheck.value(0).toInt();
            if (schema != Change::SchemaUnknown && (schema < 1 || schema > m_schemaVersion)) {
                rollback();
                if (error)
                    *error = QStringLiteral("Change log contains unsupported schema version %1.").arg(schema);
                return false;
            }
        }
    } else if (hasSchemaColumn) {
        rollback();
        if (error)
            *error = QStringLiteral("Compaction for a change log with schema origin is not implemented.");
        return false;
    }
    // Test-only seam to run a concurrent schema change at the critical point.
    if (m_compactCheckHook && !m_compactCheckHook()) {
        rollback();
        if (error)
            *error = QStringLiteral("The change log changed during compaction.");
        return false;
    }

    // Two seconds: far less than anyone needs to change the same thing on another device
    constexpr qint64 kWindow = qint64(2000) << 16;
    const auto failed = [error](const QSqlQuery &query) {
        if (error)
            *error = query.lastError().text();
        return false;
    };

    // 1. Log rows of one record directly after each other become one row: the
    //    sequence number of the last, the newest values, the time of the last.
    //    The fields of the earlier rows get that time, too (raised).
    QHash<QPair<int, qint64>, qint64> raised;   // (device, old time) → new time
    bool ok = exec(u"DROP TABLE IF EXISTS change_log_new"_s, error)
              && exec(createStatement(m_schemaVersion, u"change_log"_s, u"change_log_new"_s), error);
    QSqlQuery read(connection());
    read.setForwardOnly(true);
    QSqlQuery write(connection());
    write.prepare(v9
                      ? u"INSERT INTO change_log_new (origin, seq, time, entity, row_id, data, schema) "
                        "VALUES (?, ?, ?, ?, ?, ?, ?)"_s
                      : u"INSERT INTO change_log_new (origin, seq, time, entity, row_id, data) "
                        "VALUES (?, ?, ?, ?, ?, ?)"_s);
    struct Group
    {
        int origin = 0;
        qint64 seq = 0;
        qint64 firstTime = 0;
        qint64 time = 0;
        QString entity;
        QString rowId;
        QString data;          // as read (single row)
        QJsonObject merged;    // several rows
        QList<qint64> times;   // of the rows merged
        int schema = Change::SchemaUnknown;
    } g;
    const auto flush = [&]() {
        if (g.origin == 0)
            return true;
        write.addBindValue(g.origin);
        write.addBindValue(g.seq);
        write.addBindValue(g.time);
        write.addBindValue(g.entity);
        write.addBindValue(g.rowId);
        write.addBindValue(g.times.size() > 1 ? compactJson(g.merged) : g.data);
        if (v9)
            write.addBindValue(g.schema);
        for (const qint64 t : std::as_const(g.times)) {
            if (t != g.time)
                raised.insert({ g.origin, t }, g.time);
        }
        g = Group();
        return write.exec() || failed(write);
    };
    ok = ok && (read.exec(v9
                              ? u"SELECT origin, seq, time, entity, row_id, data, schema FROM change_log "
                                "ORDER BY origin, seq"_s
                              : u"SELECT origin, seq, time, entity, row_id, data FROM change_log "
                                "ORDER BY origin, seq"_s)
                || failed(read));
    while (ok && read.next()) {
        const int origin = read.value(0).toInt();
        const qint64 seq = read.value(1).toLongLong();
        const qint64 time = read.value(2).toLongLong();
        const QString entity = read.value(3).toString();
        const QString rowId = read.value(4).toString();
        const int schema = v9 ? read.value(6).toInt() : Change::SchemaUnknown;
        // Unknown origin stays a separate row. Different known origins never merge.
        const bool joins = g.origin == origin && seq == g.seq + 1 && g.entity == entity && g.rowId == rowId
                           && time >= g.time && time - g.firstTime <= kWindow
                           && (!v9 || (g.schema == schema && g.schema > 0 && g.schema <= m_schemaVersion));
        if (!joins) {
            ok = flush();
            g.origin = origin;
            g.firstTime = time;
            g.entity = entity;
            g.rowId = rowId;
            g.schema = schema;
            g.data = read.value(5).toString();
            g.merged = QJsonDocument::fromJson(g.data.toUtf8()).object();
        } else {
            const QJsonObject more = QJsonDocument::fromJson(read.value(5).toString().toUtf8()).object();
            for (auto it = more.constBegin(); it != more.constEnd(); ++it)
                g.merged.insert(it.key(), it.value());
        }
        g.seq = seq;
        g.time = time;
        g.times.append(time);
    }
    ok = ok && flush();
    read.finish();
    ok = ok && exec(u"DROP TABLE change_log"_s, error) && exec(u"ALTER TABLE change_log_new RENAME TO change_log"_s, error);
    if (v9 && ok && !verifyV9Columns(connection(), error))
        ok = false;

    // 2. One clock per record ('') for the fields that share it, a row of their own
    //    only for fields changed later
    ok = ok && exec(u"DROP TABLE IF EXISTS field_clock_new"_s, error)
         && exec(createStatement(m_schemaVersion, u"field_clock"_s, u"field_clock_new"_s), error);
    write.prepare(u"INSERT INTO field_clock_new (entity, row_id, field, time, origin) VALUES (?, ?, ?, ?, ?)"_s);
    using Stamp = QPair<qint64, int>;   // time, device number
    QString entity;
    QString rowId;
    QHash<QString, Stamp> clocks;
    const auto flushRecord = [&]() {
        if (rowId.isEmpty())
            return true;
        QHash<QString, Stamp> rows = clocks;
        if (const EntityDef *def = Schema::entityForVersion(entity, m_schemaVersion)) {
            QStringList fields = def->fieldNames();
            fields << u"deleted"_s;
            const bool hasRecord = rows.contains(QString());
            const Stamp record = rows.value(QString());
            QHash<Stamp, int> count;
            bool all = true;
            for (const QString &f : std::as_const(fields)) {
                if (!rows.contains(f) && !hasRecord) {
                    all = false;
                    break;
                }
                ++count[rows.value(f, record)];
            }
            if (all) {
                // The clock most fields share becomes the record's
                Stamp best;
                int most = 0;
                for (auto it = count.cbegin(); it != count.cend(); ++it) {
                    if (it.value() > most || (it.value() == most && best < it.key())) {
                        best = it.key();
                        most = it.value();
                    }
                }
                QHash<QString, Stamp> compact;
                compact.insert(QString(), best);
                for (const QString &f : std::as_const(fields)) {
                    const Stamp own = rows.value(f, record);
                    if (own != best)
                        compact.insert(f, own);
                }
                for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
                    if (!it.key().isEmpty() && !fields.contains(it.key()))
                        compact.insert(it.key(), it.value());   // fields of a newer version
                }
                rows = compact;
            }
        }
        for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
            write.addBindValue(entity);
            write.addBindValue(rowId);
            write.addBindValue(it.key().isNull() ? u""_s : it.key());
            write.addBindValue(it.value().first);
            write.addBindValue(it.value().second);
            if (!write.exec())
                return failed(write);
        }
        clocks.clear();
        return true;
    };
    ok = ok && (read.exec(u"SELECT entity, row_id, field, time, origin FROM field_clock ORDER BY entity, row_id"_s)
                || failed(read));
    while (ok && read.next()) {
        const QString e = read.value(0).toString();
        const QString r = read.value(1).toString();
        if (e != entity || r != rowId) {
            ok = flushRecord();
            entity = e;
            rowId = r;
        }
        const int origin = read.value(4).toInt();
        const qint64 time = read.value(3).toLongLong();
        const QString field = read.value(2).toString();
        clocks.insert(field.isEmpty() ? QString() : field, { raised.value({ origin, time }, time), origin });
    }
    ok = ok && flushRecord();
    read.finish();
    ok = ok && exec(u"DROP TABLE field_clock"_s, error) && exec(u"ALTER TABLE field_clock_new RENAME TO field_clock"_s, error);

    if (!ok) {
        rollback();
        return false;
    }
    return commit();
}

QString Database::meta(const QString &key, const QString &fallback) const
{
    QSqlQuery q(connection());
    q.prepare(u"SELECT value FROM meta WHERE key = ?"_s);
    q.addBindValue(key);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return fallback;
}

bool Database::setMeta(const QString &key, const QString &value)
{
    if (!m_path.isEmpty() && V9RecoveryLock::blocksWrites(m_path))
        return false;
    QSqlQuery q(connection());
    q.prepare(u"INSERT INTO meta (key, value) VALUES (?, ?) ON CONFLICT(key) DO UPDATE SET value = excluded.value"_s);
    q.addBindValue(key);
    q.addBindValue(value);
    return q.exec();
}

void Database::persistClock()
{
    if (!QSqlDatabase::contains(m_connectionName) || !connection().isOpen())
        return;
    setMeta(u"hlc_ms"_s, QString::number(m_clock.lastMs()));
    setMeta(u"hlc_counter"_s, QString::number(m_clock.counter()));
}

qint64 Database::nextLocalSeq()
{
    return ++m_localSeq;
}

bool Database::transaction()
{
    if (V9RecoveryLock::blocksWrites(m_path)) {
        qWarning("Database: write transaction refused while V9 recovery owns %s", qPrintable(m_path));
        return false;
    }
    if (m_txDepth > 0) {
        ++m_txDepth;
        return true;
    }
    if (!connection().transaction())
        return false;
    m_txDepth = 1;
    setOpenDatabaseTransaction(this, true);
    return true;
}

bool Database::commit()
{
    if (m_txDepth == 0)
        return false;
    if (--m_txDepth > 0)
        return true;
    const bool ok = connection().commit();
    if (!ok)
        connection().rollback();
    setOpenDatabaseTransaction(this, false);
    if (ok)
        return true;
    // Numbers given out in the failed transaction are gone again
    m_originNumbers.clear();
    m_originIds.clear();
    return false;
}

void Database::rollback()
{
    if (m_txDepth > 0) {
        m_txDepth = 0;
        connection().rollback();
        setOpenDatabaseTransaction(this, false);
        // Numbers given out in the transaction are gone again
        m_originNumbers.clear();
        m_originIds.clear();
    }
}

bool Database::hasOpenConnection(const QString &path, const Database *except)
{
    return anyOpenDatabase(path, except, false);
}

bool Database::hasActiveTransaction(const QString &path, const Database *except)
{
    return anyOpenDatabase(path, except, true);
}

bool Database::backupTo(const QString &file, QString *error) const
{
    if (QFileInfo::exists(file) && !QFile::remove(file)) {
        if (error)
            *error = QStringLiteral("Could not replace %1.").arg(file);
        return false;
    }
    QSqlQuery q(connection());
    q.prepare(u"VACUUM INTO ?"_s);
    q.addBindValue(QDir::toNativeSeparators(file));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool Database::resetDeviceId(const QString &deviceId)
{
    const QString next = deviceId.isEmpty() ? newId() : deviceId;
    if (next.isEmpty() || next.trimmed() != next)
        return false;
    m_localSeq = 0;
    m_deviceId = next;
    const bool ok = setMeta(u"device_id"_s, m_deviceId);
    if (connection().tables().contains(u"origin"_s))
        m_localOrigin = originNumber(m_deviceId);
    return ok;
}

int Database::originNumber(const QString &deviceId, bool create)
{
    if (deviceId.isEmpty())
        return 0;
    if (const auto it = m_originNumbers.constFind(deviceId); it != m_originNumbers.constEnd())
        return *it;
    QSqlQuery q(connection());
    const auto lookup = [&q, &deviceId] {
        q.prepare(u"SELECT num FROM origin WHERE id = ?"_s);
        q.addBindValue(deviceId);
        return q.exec() && q.next() ? q.value(0).toInt() : 0;
    };
    int number = lookup();
    if (number == 0 && create) {
        q.prepare(u"INSERT OR IGNORE INTO origin (id) VALUES (?)"_s);
        q.addBindValue(deviceId);
        q.exec();
        number = lookup();
    }
    if (number == 0)
        return 0;
    m_originNumbers.insert(deviceId, number);
    m_originIds.insert(number, deviceId);
    return number;
}

QString Database::originId(int number) const
{
    if (const auto it = m_originIds.constFind(number); it != m_originIds.constEnd())
        return *it;
    QSqlQuery q(connection());
    q.prepare(u"SELECT id FROM origin WHERE num = ?"_s);
    q.addBindValue(number);
    if (!q.exec() || !q.next())
        return {};
    const QString id = q.value(0).toString();
    m_originNumbers.insert(id, number);
    m_originIds.insert(number, id);
    return id;
}

bool Database::isEmpty() const
{
    QSqlQuery q(connection());
    q.exec(u"SELECT (SELECT COUNT(*) FROM student WHERE deleted = 0) + (SELECT COUNT(*) FROM lesson WHERE deleted = 0)"
           u" + (SELECT COUNT(*) FROM event WHERE deleted = 0)"_s);
    return !q.next() || q.value(0).toInt() == 0;
}

int Database::detectFormat(const QString &file, QString *description)
{
    if (!QFileInfo(file).isFile())
        return 0;
    const QString name = u"qupil-detect-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
    int format = 0;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, name);
        db.setDatabaseName(file);
        db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
        if (db.open()) {
            const QStringList tables = db.tables();
            if (tables.contains(u"meta"_s) && tables.contains(u"change_log"_s)) {
                format = 2;
                if (description) {
                    QSqlQuery q(db);
                    q.exec(u"SELECT COUNT(*) FROM student WHERE deleted = 0"_s);
                    *description = q.next() ? QString::number(q.value(0).toInt()) : QString();
                }
            } else if (tables.contains(u"pupil"_s) && tables.contains(u"lesson"_s)) {
                format = 1;
                if (description) {
                    QSqlQuery q(db);
                    q.exec(u"SELECT COUNT(*) FROM pupil"_s);
                    *description = q.next() ? QString::number(q.value(0).toInt()) : QString();
                }
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return format;
}

int Database::schemaVersionOf(const QString &file)
{
    if (!QFileInfo(file).isFile())
        return 0;
    const QString name = u"qupil-version-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
    int version = 0;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, name);
        db.setDatabaseName(file);
        db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
        if (db.open()) {
            if (!readStoredSchemaVersion(db, &version, nullptr))
                version = 0;
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return version;
}

} // namespace Qupil
