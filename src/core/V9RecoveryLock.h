// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

#include <memory>

class QLockFile;

namespace Qupil {

/*!
    Exclusive inter-process lock for V9 recovery and rollback.

    The lock lives next to the live database (not in the migration data
    directory) so every database access path can discover it from the database
    path alone. Recovery holds it from the first journal read until the final
    file exchange. Database::open() and Database::transaction() consult it, so
    cooperating Qupil instances cannot open the database or start a Store/sync
    write while recovery owns the file.

    The lock only covers cooperative Qupil code. A foreign SQLite connection
    that bypasses Database/Store is additionally detected by the semantic
    comparison and the final revalidation before the exchange; the remaining
    limitations are documented in the migration contract.
*/
class V9RecoveryLock
{
public:
    explicit V9RecoveryLock(const QString &databasePath);
    ~V9RecoveryLock();

    V9RecoveryLock(const V9RecoveryLock &) = delete;
    V9RecoveryLock &operator=(const V9RecoveryLock &) = delete;

    bool acquire(QString *error = nullptr);
    void release();
    bool isHeld() const { return m_held; }

    //! Locks of dead local processes are removed by QLockFile's PID check.
    //! The lock is intentionally never aged out by elapsed time, because a
    //! live recovery or archive creation may take minutes.
    static QString lockPathForDatabase(const QString &databasePath);
    //! True when another thread or process owns the recovery lock.
    static bool blocksDatabaseOpen(const QString &databasePath);
    //! True when another thread or process owns the recovery lock.
    static bool blocksWrites(const QString &databasePath);

private:
    QString m_databasePath;
    QString m_lockPath;
    std::unique_ptr<QLockFile> m_lock;
    Qt::HANDLE m_ownerThread = nullptr;
    bool m_held = false;
};

} // namespace Qupil
