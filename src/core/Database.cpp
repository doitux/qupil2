// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "Database.h"

#include <algorithm>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QScopedValueRollback>
#include <QSqlError>
#include <QSet>
#include <QSqlQuery>
#include <QSysInfo>
#include <QUuid>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#else
#include <sys/stat.h>
#endif

#include "DeviceMark.h"
#include "Inventory.h"
#include "Schema.h"

using namespace Qt::StringLiterals;

namespace {

//! The mark the data belong to (belongTo)
const QString kDeviceMark = u"device_mark"_s;
//! Noted instead of a mark: the device id is new and no device is noted yet. Followed by the run of Qupil
//! that made it: while that goes on it is nobody else's, later only if it was never used
const QString kNewId = u"new:"_s;
//! The number up to which changes of the present device id have left these data (noteSent). Empty: not
//! known, data of an older Qupil
const QString kSent = u"sent"_s;
QString s_run = Qupil::newId();
//! Files whose device id is not this device's yet (isSettled), for all connections of this process
QMutex s_unsettledMutex;
QSet<QString> s_unsettled;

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

//! The columns schema 9 adds to existing tables: the change log's and the versioned fields
QList<Qupil::Schema::V9Column> allV9Columns()
{
    QList<Qupil::Schema::V9Column> list = Qupil::Schema::v9Columns();
    for (const Qupil::Schema::AddedField &added : Qupil::Schema::addedFields()) {
        if (added.version != 9)
            continue;
        const Qupil::EntityDef *def = Qupil::Schema::entity(added.entity);
        for (const Qupil::FieldDef &f : def->fields)
            if (f.name == added.field)
                list.append({ added.entity, f.name, f.type, f.defaultValue, true });
    }
    return list;
}

bool verifyV9Columns(const QSqlDatabase &db, QString *error)
{
    // Every column schema 9 adds, with its exact definition (type, default, NOT NULL)
    for (const Qupil::Schema::V9Column &column : allV9Columns())
        if (!v9ColumnDefinitionMatches(db, column, error))
            return false;
    return true;
}

bool verifyPracticeSchema(const QSqlDatabase &db, QString *error)
{
    for (const QString &name : { QStringLiteral("lesson_card"), QStringLiteral("practice_task"),
                                 QStringLiteral("task_point"), QStringLiteral("lesson_entry"),
                                 QStringLiteral("lesson_close"), QStringLiteral("task_feedback") }) {
        const Qupil::EntityDef *def = Qupil::Schema::entity(name, 9);
        if (!def) {
            if (error)
                *error = QStringLiteral("Schema 9 is missing the %1 definition.").arg(name);
            return false;
        }
        QSqlQuery q(db);
        if (!q.exec(u"PRAGMA table_info(%1)"_s.arg(name))) {
            if (error)
                *error = q.lastError().text();
            return false;
        }
        QSet<QString> columns;
        while (q.next())
            columns.insert(q.value(1).toString());
        if (columns.isEmpty()) {
            if (error)
                *error = QStringLiteral("Schema 9 is missing the %1 table.").arg(name);
            return false;
        }
        if (!columns.contains(QStringLiteral("id")) || !columns.contains(QStringLiteral("deleted"))) {
            if (error)
                *error = QStringLiteral("Schema 9 has an incomplete %1 table.").arg(name);
            return false;
        }
        // id and deleted exactly as well
        if (!v9ColumnDefinitionMatches(db, { name, QStringLiteral("id"), QStringLiteral("TEXT"), QString(), true }, error)
            || !v9ColumnDefinitionMatches(db, { name, QStringLiteral("deleted"), QStringLiteral("INTEGER"), QStringLiteral("0"), true },
                                          error))
            return false;
        // Every field with its exact definition (type, default, NOT NULL), like the new fields
        // of existing tables
        for (const Qupil::FieldDef &field : def->fields)
            if (field.version <= 9
                && !v9ColumnDefinitionMatches(db, { name, field.name, field.type, field.defaultValue, true }, error))
                return false;
    }
    // The fields schema 9 adds to existing tables: verifyV9Columns() checks them exactly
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
    for (const Qupil::Schema::V9Column &column : allV9Columns()) {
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

namespace {

//! More than one name for the same file (a hard link): -1 when it cannot be told
int hardLinkCount(const QString &path)
{
#ifdef Q_OS_WIN
    const HANDLE h = CreateFileW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()), 0,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                 FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return -1;
    BY_HANDLE_FILE_INFORMATION info;
    const bool ok = GetFileInformationByHandle(h, &info);
    CloseHandle(h);
    return ok ? int(info.nNumberOfLinks) : -1;
#else
    struct stat st;
    if (::stat(QFile::encodeName(path).constData(), &st) != 0)
        return -1;
    return int(st.st_nlink);
#endif
}

//! The file as it is: no symbolic link, no second name (hard link)
bool plainFile(const QString &path)
{
    const QFileInfo info(path);
    if (info.isSymLink())
        return false;   // also a link whose target is missing
    return !info.exists() || hardLinkCount(path) == 1;
}

} // namespace

bool Database::openTestModeDatabase(const QString &path, QString *error)
{
    // The sample database is isolated (testmode/qupil.db) and may carry the additive
    // schema-9 task and history tables. Production data never comes through here.
    // Only a database in the test-mode folder: real data is never opened as schema 9 here, also
    // not through a link: neither the test-mode folder nor the file or its companion files
    // (-wal, -shm, -journal) may be a symbolic or hard link, and the folder is resolved to
    // where it really is
    // What is checked is what is opened: no ".." anywhere (a linked folder plus ".." would lead
    // somewhere else than the cleaned path says), and only the cleaned path is opened
    const QString absolute = QDir::fromNativeSeparators(QFileInfo(path).absoluteFilePath());
    const QString clean = QDir::cleanPath(absolute);
    const QFileInfo file(clean);
    const QFileInfo folderInfo(file.absolutePath());
    const QString folder = folderInfo.canonicalFilePath();
    bool refused = QDir::fromNativeSeparators(path).split(u'/').contains(u".."_s) || absolute.split(u'/').contains(u".."_s)
                   || file.fileName() != u"qupil.db"_s || file.absoluteDir().dirName() != u"testmode"_s
                   || folderInfo.isSymLink()
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
                   || folderInfo.isJunction() || file.isJunction()
#endif
                   || (!folder.isEmpty() && QFileInfo(folder).fileName() != u"testmode"_s)
                   || (file.exists() && QFileInfo(file.canonicalFilePath()).absoluteDir().dirName() != u"testmode"_s);
    for (const QString &suffix : { QString(), u"-wal"_s, u"-shm"_s, u"-journal"_s })
        refused = refused || !plainFile(clean + suffix);
    if (refused) {
        if (error)
            *error = QStringLiteral("Only the sample database in the test-mode folder opens as schema 9.");
        return false;
    }
    if (QFileInfo::exists(path) && QFileInfo(path).size() == 0) {
        if (error)
            *error = QStringLiteral("The sample database is empty or damaged.");
        return false;
    }
    return openInternal(clean, 9, true, error);
}

bool Database::openInternal(const QString &path, int targetVersion, bool allowProtectedMigration, QString *error)
{
    close();
    m_path = path;
    m_schemaVersion = 0;
    m_deviceId.clear();   // of the data before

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
        } else if (version >= 9
                   && (!verifyV9Columns(connection(), error) || !verifyPracticeSchema(connection(), error))) {
            // An existing V9 database must be complete before any persistent
            // PRAGMA changes its journal mode.
            close();
            return false;
        }
        version = targetVersion;
    }

    exec(u"PRAGMA journal_mode = WAL"_s);
    exec(u"PRAGMA synchronous = NORMAL"_s);

    // (Could not be read: not taken for data without one, they would get another)
    QSqlQuery id(connection());
    const bool read = id.exec(u"SELECT value FROM meta WHERE key = 'device_id'"_s);
    m_deviceId = read && id.next() ? id.value(0).toString() : QString();
    id.finish();
    if (!read || (m_deviceId.isEmpty() && !resetDeviceId())) {
        if (error)
            *error = QStringLiteral("The device id could not be %1.").arg(read ? u"written"_s : u"read"_s);
        m_schemaVersion = 0;
        close();
        return false;
    }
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
    m_schemaVersion = version;
    return true;
}

void Database::close()
{
    if (isOpen())
        emit aboutToClose();
    setUnsettled({});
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
}

bool Database::createSchema(int targetVersion, QString *error)
{
    if (!transaction(error))
        return false;
    for (const QString &sql : Schema::createStatements(targetVersion)) {
        if (!exec(sql, error)) {
            rollback();
            return false;
        }
    }
    if (targetVersion >= 9
        && (!verifyV9Columns(connection(), error) || !verifyPracticeSchema(connection(), error))) {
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
    // A checked copy of the file as it was, in case something goes wrong (S2)
    if (!m_migrationBackup.isEmpty() && !verifiedBackupTo(m_migrationBackup, error))
        return false;
    if (!transaction(error))
        return false;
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
        if (added.version > to || from >= added.version)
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
        if (added.version > to || from >= added.version)
            continue;
        const EntityDef *def = Schema::entity(added.entity);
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
        if (!verifyV9Columns(connection(), error) || !verifyPracticeSchema(connection(), error)) {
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

//! The CREATE statement of a sync table, optionally under another name
QString createStatement(const QString &table, const QString &as = {})
{
    const QString prefix = u"CREATE TABLE "_s + table + u" ("_s;
    for (const QString &sql : Schema::createStatements()) {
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
        createStatement(u"change_log"_s),
        createStatement(u"field_clock"_s),
        createStatement(u"origin"_s),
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
    if (m_schemaVersion >= 9) {
        if (error)
            *error = QStringLiteral("Compaction for a change log with schema origin is not implemented.");
        return false;
    }
    if (!transaction(error))
        return false;

    // Check the actual table structure inside the same transaction as the rewrite: it
    // holds the lock for writing, so no V9 migration comes in between.
    QString problem;
    const bool hasSchemaColumn = columnExists(connection(), u"change_log"_s, u"schema"_s, &problem);
    if (!problem.isEmpty() || hasSchemaColumn) {
        rollback();
        if (error) {
            *error = problem.isEmpty()
                         ? QStringLiteral("Compaction for a change log with schema origin is not implemented.")
                         : problem;
        }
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
    //    sequence number of the last, the newest values (Schema::isJoined: put together),
    //    the time of the last.
    //    The fields of the earlier rows get that time, too (raised).
    QHash<QPair<int, qint64>, qint64> raised;   // (device, old time) → new time
    bool ok = exec(u"DROP TABLE IF EXISTS change_log_new"_s, error)
              && exec(createStatement(u"change_log"_s, u"change_log_new"_s), error);
    QSqlQuery read(connection());
    read.setForwardOnly(true);
    QSqlQuery write(connection());
    write.prepare(u"INSERT INTO change_log_new (origin, seq, time, entity, row_id, data) VALUES (?, ?, ?, ?, ?, ?)"_s);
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
        for (const qint64 t : std::as_const(g.times)) {
            if (t != g.time)
                raised.insert({ g.origin, t }, g.time);
        }
        g = Group();
        return write.exec() || failed(write);
    };
    ok = ok && (read.exec(u"SELECT origin, seq, time, entity, row_id, data FROM change_log ORDER BY origin, seq"_s)
                || failed(read));
    while (ok && read.next()) {
        const int origin = read.value(0).toInt();
        const qint64 seq = read.value(1).toLongLong();
        const qint64 time = read.value(2).toLongLong();
        const QString entity = read.value(3).toString();
        const QString rowId = read.value(4).toString();
        const bool joins = g.origin == origin && seq == g.seq + 1 && g.entity == entity && g.rowId == rowId
                           && time >= g.time && time - g.firstTime <= kWindow;
        if (!joins) {
            ok = flush();
            g.origin = origin;
            g.firstTime = time;
            g.entity = entity;
            g.rowId = rowId;
            g.data = read.value(5).toString();
            g.merged = QJsonDocument::fromJson(g.data.toUtf8()).object();
        } else {
            const QJsonObject more = QJsonDocument::fromJson(read.value(5).toString().toUtf8()).object();
            for (auto it = more.constBegin(); it != more.constEnd(); ++it)
                // As Store::merge: what is put together there is put together here, too. A new device is
                // built from this log, and the later row need not hold what the earlier one did
                g.merged.insert(it.key(), Schema::isJoined(entity, it.key()) && g.merged.contains(it.key())
                                              ? QJsonValue(Schema::joined(it.key(), g.merged.value(it.key()).toString(), it.value().toString()))
                                              : it.value());
        }
        g.seq = seq;
        g.time = time;
        g.times.append(time);
    }
    ok = ok && flush();
    read.finish();
    ok = ok && exec(u"DROP TABLE change_log"_s, error) && exec(u"ALTER TABLE change_log_new RENAME TO change_log"_s, error);

    // 2. One clock per record ('') for the fields that share it, a row of their own
    //    only for fields changed later
    ok = ok && exec(u"DROP TABLE IF EXISTS field_clock_new"_s, error)
         && exec(createStatement(u"field_clock"_s, u"field_clock_new"_s), error);
    write.prepare(u"INSERT INTO field_clock_new (entity, row_id, field, time, origin) VALUES (?, ?, ?, ?, ?)"_s);
    using Stamp = QPair<qint64, int>;   // time, device number
    QString entity;
    QString rowId;
    QHash<QString, Stamp> clocks;
    const auto flushRecord = [&]() {
        if (rowId.isEmpty())
            return true;
        QHash<QString, Stamp> rows = clocks;
        if (const EntityDef *def = Schema::entity(entity)) {
            // the fields up to schema 8: this old migration keeps working exactly as before
            QStringList fields = def->fieldNames(8);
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

void Database::startAgainForTests()
{
    s_run = newId();
}

qint64 Database::nextLocalSeq()
{
    // Asked every time, inside the transaction: the app and the sync each have their connection, and
    // both write changes of this device. A number given out twice would lose one of the two (S1)
    m_localSeq = std::max(m_localSeq, lastLocalSeq());
    return ++m_localSeq;
}

qint64 Database::lastLocalSeq() const
{
    QSqlQuery q(connection());
    q.prepare(u"SELECT MAX(seq) FROM change_log WHERE origin = ?"_s);
    q.addBindValue(localOrigin());
    return q.exec() && q.next() ? q.value(0).toLongLong() : 0;
}

bool Database::transaction(QString *error)
{
    if (m_txDepth > 0) {
        ++m_txDepth;
        return true;
    }
    // Under the id of another device nothing is written
    if (!m_settling && !m_deviceId.isEmpty() && !settle()) {
        qWarning("Database: no transaction: the device id could not be changed");
        if (error)
            *error = u"the device id could not be changed"_s;
        return false;
    }
    // IMMEDIATE: the lock for writing comes first, not with the first write. While the sync writes from
    // its own connection a save waits for it (busy_timeout); with a plain BEGIN it would read, and then
    // be refused at once, as its state is an old one. And what is read in here stays as it is
    QSqlQuery q(connection());
    if (!q.exec(u"BEGIN IMMEDIATE"_s)) {
        qWarning("Database: no transaction: %s", qPrintable(q.lastError().text()));
        if (error)
            *error = q.lastError().text();
        return false;
    }
    m_txDepth = 1;
    if (!m_settling && !m_deviceId.isEmpty() && meta(u"device_id"_s) != m_deviceId) {   // changed while it waited
        rollback();
        if (error)
            *error = u"the device id was changed"_s;
        return false;
    }
    return true;
}

bool Database::commit()
{
    if (m_txDepth == 0)
        return false;
    if (--m_txDepth > 0)
        return true;
    if (connection().commit())
        return true;
    connection().rollback();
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
        // Numbers given out in the transaction are gone again
        m_originNumbers.clear();
        m_originIds.clear();
    }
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

bool Database::verifiedBackupTo(const QString &file, QString *error, QByteArray *sha256) const
{
    const auto fail = [&](const QString &why) {
        QFile::remove(file);
        if (error)
            *error = why;
        return false;
    };
    const Inventory live = Inventory::of(connection());
    if (!live.isValid())
        return fail(QStringLiteral("The data could not be read for the check: %1").arg(live.error));
    QString problem;
    if (!backupTo(file, &problem))
        return fail(problem);

    const QString name = u"qupil-backup-check-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
    {
        QSqlDatabase copy = QSqlDatabase::addDatabase(u"QSQLITE"_s, name);
        copy.setDatabaseName(file);
        copy.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
        if (!copy.open()) {
            problem = QStringLiteral("The backup could not be opened: %1").arg(copy.lastError().text());
        } else {
            QSqlQuery q(copy);
            if (!q.exec(u"PRAGMA integrity_check"_s) || !q.next() || q.value(0).toString() != u"ok"_s)
                problem = QStringLiteral("The backup failed the integrity check.");
            q.finish();
            if (problem.isEmpty()) {
                const Inventory saved = Inventory::of(copy);
                if (saved != live)
                    problem = QStringLiteral("The backup differs from the data in: %1")
                                  .arg(live.differences(saved).join(u", "_s));
            }
            copy.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    if (!problem.isEmpty())
        return fail(problem);

    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("The backup could not be read back."));
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&f))
        return fail(QStringLiteral("The backup could not be read back."));
    if (sha256)
        *sha256 = hash.result().toHex();
    return true;
}

bool Database::resetDeviceId()
{
    const QString id = m_deviceId;
    const int origin = m_localOrigin;
    const qint64 seq = m_localSeq;
    const bool begun = transaction();
    if (begun && giveNewDeviceId() && commit())
        return true;
    if (begun)
        rollback();
    m_deviceId = id;
    m_localOrigin = origin;
    m_localSeq = seq;
    return false;
}

bool Database::giveNewDeviceId()
{
    const QString old = m_deviceId, sent = meta(kSent);
    m_localSeq = 0;
    // What was written here before is still from here (Store::isFromHere). Until now: the device the backup is
    // of may go on, and what it writes from then on comes from another one
    bool kept = true;
    if (!m_deviceId.isEmpty() && connection().tables().contains(u"field_clock"_s)) {
        QSqlQuery q(connection());
        q.prepare(u"SELECT MAX(time) FROM field_clock WHERE origin = ?"_s);
        q.addBindValue(originNumber(m_deviceId));
        const QString before = meta(u"device_ids_before"_s);
        kept = q.exec() && q.next()
            && setMeta(u"device_ids_before"_s, (before.isEmpty() ? QString() : before + u',') + m_deviceId + u':' + QString::number(q.value(0).toLongLong()));
    }
    m_deviceId = newId();
    if (!kept || !setMeta(u"device_id"_s, m_deviceId) || !setMeta(kDeviceMark, kNewId + s_run) || !setMeta(kSent, u"0"_s))
        return false;
    if (!connection().tables().contains(u"origin"_s))
        return true;
    m_localOrigin = originNumber(m_deviceId);
    if (old.isEmpty() || sent.isEmpty())
        return m_localOrigin != 0;
    // What has never left these data goes with the new id: another file of the old one may give out the
    // same numbers, or has done so. (Sent from there all the same, it is the same change twice)
    QSqlQuery q(connection());
    q.prepare(u"UPDATE change_log SET origin = ?, seq = seq - ? WHERE origin = ? AND seq > ?"_s);
    q.addBindValue(m_localOrigin);
    q.addBindValue(sent.toLongLong());
    q.addBindValue(originNumber(old));
    q.addBindValue(sent.toLongLong());
    return m_localOrigin != 0 && q.exec();
}

bool Database::noteSent(qint64 seq, qint64 time)
{
    if (!DeviceMark::noteSent(m_deviceId, seq, time))
        return false;
    // (Not noted here: it counts as never sent, and would only go out twice)
    if (const QString noted = meta(kSent); !noted.isEmpty() && noted.toLongLong() < seq)
        setMeta(kSent, QString::number(seq));
    return true;
}

Database::Belongs Database::belongTo(const QString &mark)
{
    const QScopedValueRollback settling(m_settling, true);   // the one transaction that is allowed meanwhile
    const QString before = meta(kDeviceMark);
    const bool fresh = before == kNewId + s_run || (before.startsWith(kNewId) && lastLocalSeq() == 0);
    const bool older = !knowsSent();
    const bool elsewhere = !before.isEmpty() && before != mark && !fresh;
    const bool anew = older || before.isEmpty() || elsewhere;
    if (!anew && (before == mark || mark.isEmpty())) {
        setUnsettled({});
        return Belongs::Already;
    }
    const QString id = m_deviceId;
    const int origin = m_localOrigin;
    const qint64 seq = m_localSeq;
    const bool begun = transaction();
    if (begun && (!anew || resetDeviceId()) && (mark.isEmpty() || setMeta(kDeviceMark, mark)) && commit()) {
        setUnsettled({});   // not before: until then no other connection may go on
        return elsewhere ? Belongs::FromElsewhere : anew ? Belongs::Anew : Belongs::Already;
    }
    if (begun)
        rollback();
    m_deviceId = id;
    m_localOrigin = origin;
    m_localSeq = seq;
    if (!anew) {
        setUnsettled({});
        return Belongs::Already;   // only the mark is missing: the id is a new one
    }
    setUnsettled(mark);
    return Belongs::Failed;
}

//! Is the last change that has left this device under this id in these data? The very one: two files of one
//! id can have gone apart (one put back, written and synced, then the other)
bool Database::knowsSent() const
{
    const DeviceMark::Sent sent = DeviceMark::sent(m_deviceId);
    if (sent.seq == 0)
        return true;
    QSqlQuery q(connection());
    q.prepare(u"SELECT 1 FROM change_log WHERE origin = ? AND seq = ? AND time = ?"_s);
    q.addBindValue(localOrigin());
    q.addBindValue(sent.seq);
    q.addBindValue(sent.time);
    return q.exec() && q.next();
}

void Database::setUnsettled(const std::optional<QString> &mark)
{
    const QMutexLocker lock(&s_unsettledMutex);
    if (mark)
        s_unsettled.insert(QFileInfo(m_path).absoluteFilePath());
    else if (m_unsettled)
        s_unsettled.remove(QFileInfo(m_path).absoluteFilePath());
    m_unsettled = mark;
}

bool Database::isSettled() const
{
    {
        const QMutexLocker lock(&s_unsettledMutex);
        if (s_unsettled.contains(QFileInfo(m_path).absoluteFilePath()))
            return false;
    }
    return meta(u"device_id"_s) == m_deviceId;   // opened before the id was changed: no longer that of the data
}

bool Database::settle()
{
    if (!m_unsettled)
        return isSettled();   // another connection of this process has to do it
    const QString mark = *m_unsettled;
    const Belongs belongs = belongTo(mark);
    if (belongs == Belongs::Failed)
        return false;
    emit settled(belongs);
    return true;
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

bool Database::holdsData() const
{
    if (!isOpen())
        return false;
    const QSqlDatabase db = connection();
    const QStringList present = db.tables();
    QStringList tables { u"change_log"_s };
    for (const EntityDef &e : Schema::entities())
        tables << e.name;
    for (const QString &table : tables) {
        if (!present.contains(table))
            continue;
        QSqlQuery q(db);
        // A table that cannot be read counts as holding data: better a backup too many
        if (!q.exec(u"SELECT 1 FROM %1 LIMIT 1"_s.arg(table)) || q.next())
            return true;
    }
    return false;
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
