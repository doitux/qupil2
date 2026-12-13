// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <functional>

#include <QHash>
#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariantMap>

#include "Ids.h"

namespace Qupil {

/*!
    The Qupil 2 database of this device: one SQLite file.

    Opening creates or migrates the schema and gives the database a device id.
    Writes to synchronised data go through Store, which also records every change.
*/
class Database : public QObject
{
    Q_OBJECT

public:
    explicit Database(QObject *parent = nullptr);
    ~Database() override;

    bool open(const QString &path, QString *error = nullptr);
    void close();
    bool isOpen() const;

    /*!
        True while any Database instance in this process has \a path in the
        opening, open or closing phase. Recovery refuses to start in all three
        phases; an opening connection can therefore not overtake recovery
        unnoticed. \a except ignores one instance (the migration's own
        database).
    */
    static bool hasOpenConnection(const QString &path, const Database *except = nullptr);
    //! True while an opening/open/closing Database instance has a write transaction.
    static bool hasActiveTransaction(const QString &path, const Database *except = nullptr);
    bool inTransaction() const { return m_txDepth > 0; }

    //! Test-only observation of the open/close handshake. Empty in production.
    enum class AccessTestPoint {
        BeforeOpenRegistration,
        AfterOpenRegistration,
        AfterSqliteOpen,
        AfterCloseMarked,
    };
    static void setAccessHookForTest(std::function<void(AccessTestPoint, const QString &)> hook);

    //! Schema version of the successfully opened database; 0 when closed
    int schemaVersion() const { return m_schemaVersion; }

    QString path() const { return m_path; }
    QSqlDatabase connection() const;

    QString deviceId() const { return m_deviceId; }
    //! Number of this device in the sync tables
    int localOrigin() const { return m_localOrigin; }
    //! Local number of a device id in the sync tables; 0 if unknown and create is false
    int originNumber(const QString &deviceId, bool create = true);
    //! Device id of a local number
    QString originId(int number) const;
    HybridClock &clock() { return m_clock; }
    //! Saves the clock state; called by Store after each write batch
    void persistClock();

    QString meta(const QString &key, const QString &fallback = {}) const;
    bool setMeta(const QString &key, const QString &value);

    //! Next local change sequence number (persisted)
    qint64 nextLocalSeq();

    bool transaction();
    bool commit();
    void rollback();

    //! Consistent copy of the whole database into a new file (SQLite VACUUM INTO)
    bool backupTo(const QString &file, QString *error = nullptr) const;

    /*!
        Gives this database a fresh device id (after a restore, so two devices
        never share one). A non-empty id is for controlled test baselines; the
        caller must ensure it is not an old origin.
    */
    bool resetDeviceId(const QString &deviceId = {});

    //! Where open() keeps a copy of the file before it updates an older layout (empty: no copy)
    void setMigrationBackup(const QString &file) { m_migrationBackup = file; }

    /*!
        Shrinks the sync bookkeeping without changing what any device sees: changes
        of a record written in one go (within two seconds, one after the other)
        become one log row, and a record keeps one clock for all fields that were
        not changed later. Used when updating older databases and after old sync
        files were read.
    */
    bool compactChangeLog(QString *error = nullptr);

    //! True if the database contains no students, lessons or events yet
    bool isEmpty() const;

    //! Version info of a file without opening it as the live database:
    //! 0 = not a database, 1 = Qupil 1.x, 2 = Qupil 2
    static int detectFormat(const QString &file, QString *description = nullptr);
    //! Schema version stored in a Qupil 2 file (0 if unknown)
    static int schemaVersionOf(const QString &file);

private:
    //! Test-only access to the protected V9 migration; defined in tests/tst_core.cpp.
    friend class DatabaseTestAccess;
    //! Protected local V8 -> V9 migration workflow.
    friend class V9Migration;

    /*!
        Recovery gate. Returns false while any other instance is opening,
        open, closing or has an active transaction. Called after the recovery
        lock was acquired, so an opening instance that registers afterwards
        observes the lock and aborts.
    */
    static bool beginRecoveryAccess(const QString &path, const Database *except, QString *error);
    //! True only when \a db is fully open (not opening or closing).
    static bool isOpenAccess(const Database *db);

    bool beginOpenAccess(const QString &path, QString *error);
    void promoteOpenAccess();
    static bool markClosingAccess(const Database *db);
    static void removeOpenAccess(const Database *db);

    bool openInternal(const QString &path, int targetVersion, bool allowProtectedMigration, QString *error);
    bool createSchema(int targetVersion, QString *error);
    bool migrate(int from, int to, QString *error);
    bool migrateSyncTables(QString *error);
    bool migrateRenamedFields(int from, QString *error);
    bool exec(const QString &sql, QString *error = nullptr);

    QString m_connectionName;
    QString m_path;
    QString m_deviceId;
    int m_localOrigin = 0;
    int m_schemaVersion = 0;
    //! Test-only hook after the structure check inside the compaction transaction
    std::function<bool()> m_compactCheckHook;
    QString m_migrationBackup;
    HybridClock m_clock;
    int m_txDepth = 0;
    qint64 m_localSeq = 0;
    // Device numbers already read or written (cleared on rollback)
    mutable QHash<QString, int> m_originNumbers;
    mutable QHash<int, QString> m_originIds;
};

} // namespace Qupil
