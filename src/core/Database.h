// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <functional>
#include <optional>

#include <QHash>
#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariantMap>

#include "Ids.h"

class AppController;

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
    //! Closes the data; aboutToClose() comes first while it is still open
    void close();
    bool isOpen() const;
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

    bool transaction(QString *error = nullptr);
    bool commit();
    void rollback();

    //! Consistent copy of the whole database into a new file (SQLite VACUUM INTO)
    bool backupTo(const QString &file, QString *error = nullptr) const;

    /*!
        A checked backup (.qupil-wissen/themen/qupil2-datenbewahrung.md §2): the copy is
        written with VACUUM INTO, opened read only, passes PRAGMA integrity_check and has the
        same Inventory as this database. \a sha256 gets the hash of the file. When a check
        fails the copy is removed and false returned: a backup that is not checked does not
        count, and what needs one must not happen.
    */
    bool verifiedBackupTo(const QString &file, QString *error = nullptr, QByteArray *sha256 = nullptr) const;

    //! Gives this database a fresh device id (after a restore, so two devices never share one). Own changes
    //! that never went out go with it
    bool resetDeviceId();

    //! Anew: still this device, with a new id. FromElsewhere: the old id is another device's, or may be
    enum class Belongs { Already, Anew, FromElsewhere, Failed };
    /*!
        These data belong to the device with that mark (DeviceMark::of). They get a device id of their own
        first when they noted another mark (they came from another device or are an older state of this one),
        when they noted none yet (an older Qupil did not see whether they had been moved), or when changes
        have left this device that they do not know (an older file put back, DeviceMark::sent).

        No mark (it could not be written): the same, and the id counts as this device's until Qupil ends.
        After that it is a new one if it was used: a backup may have taken it along to another device.

        Failed: the new id could not be written. Until it is, nothing is written to these data and nothing
        goes out, over no connection of this process (isSettled); transaction() tries it again each time.
    */
    Belongs belongTo(const QString &mark);
    //! The device id of these data is known to be this device's: own changes may be numbered and sent
    bool isSettled() const;
    //! Tries again what belongTo() could not write; true when there is nothing (any more) to do
    bool settle();
    //! Tests: what was written until now counts as from an earlier start of Qupil
    static void startAgainForTests();
    //! Kept before changes of this device go out, up to that one (DeviceMark::noteSent). False: they may not
    bool noteSent(qint64 seq, qint64 time);
    //! Number of the last change of this device, as the log has it
    qint64 lastLocalSeq() const;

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

    //! True if the database contains no students, lessons or events yet (for the setup and
    //! the sync's first steps; never to decide whether something needs a backup: holdsData())
    bool isEmpty() const;
    /*!
        True if there is anything to keep: a record in any synchronised table (archive
        entries, library, settings … too, also deleted ones) or a change in the log. The
        test for "back it up before it is replaced" (S1); false only for a new, unused file.
    */
    bool holdsData() const;

    //! Version info of a file without opening it as the live database:
    //! 0 = not a database, 1 = Qupil 1.x, 2 = Qupil 2
    static int detectFormat(const QString &file, QString *description = nullptr);
    //! Schema version stored in a Qupil 2 file (0 if unknown)
    static int schemaVersionOf(const QString &file);

signals:
    //! The open data is about to close (any reason): the one place where every window that
    //! writes to it is closed first (review round 11)
    void aboutToClose();
    //! What belongTo() could not write at first is written now
    void settled(Qupil::Database::Belongs belongs);

private:
    //! Test-only access to the protected V9 migration; defined in tests/tst_core.cpp.
    friend class DatabaseTestAccess;
    //! Only for the isolated test-mode database: opens schema 9 with v2 tasks.
    friend class ::AppController;

    //! Opens the isolated test-mode database at schema 9 (productive open() stays at 8).
    bool openTestModeDatabase(const QString &path, QString *error);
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
    bool giveNewDeviceId();
    bool knowsSent() const;
    void setUnsettled(const std::optional<QString> &mark);
    bool m_settling = false;
    std::optional<QString> m_unsettled;   // the mark that belongTo() still has to note
    // Device numbers already read or written (cleared on rollback)
    mutable QHash<QString, int> m_originNumbers;
    mutable QHash<int, QString> m_originIds;
};

} // namespace Qupil
