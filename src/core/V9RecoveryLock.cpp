// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9RecoveryLock.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QLockFile>
#include <QMutex>
#include <QMutexLocker>
#include <QThread>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

QMutex s_mutex;
QHash<QString, Qt::HANDLE> s_holders;

QString normalizedPath(const QString &path)
{
    return path.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

bool heldByCurrentThread(const QString &lockPath)
{
    QMutexLocker locker(&s_mutex);
    const auto it = s_holders.constFind(lockPath);
    return it != s_holders.cend() && *it == QThread::currentThreadId();
}

bool heldByAnotherThread(const QString &lockPath)
{
    QMutexLocker locker(&s_mutex);
    const auto it = s_holders.constFind(lockPath);
    return it != s_holders.cend() && *it != QThread::currentThreadId();
}

bool lockedByAnotherProcess(const QString &lockPath)
{
    if (!QFileInfo::exists(lockPath))
        return false;
    QLockFile probe(lockPath);
    // Age alone must never end a live recovery. QLockFile still detects a
    // dead local process via its PID/hostname lock information.
    probe.setStaleLockTime(0);
    if (probe.tryLock(0)) {
        probe.unlock();
        return false;
    }
    // A permission error or an unknown lock state must fail closed.
    return true;
}

bool blocked(const QString &databasePath)
{
    if (databasePath.isEmpty())
        return false;
    const QString lockPath = V9RecoveryLock::lockPathForDatabase(databasePath);
    if (heldByCurrentThread(lockPath))
        return false;
    return heldByAnotherThread(lockPath) || lockedByAnotherProcess(lockPath);
}

} // namespace

V9RecoveryLock::V9RecoveryLock(const QString &databasePath)
    : m_databasePath(normalizedPath(databasePath))
    , m_lockPath(lockPathForDatabase(databasePath))
    , m_lock(std::make_unique<QLockFile>(m_lockPath))
{
    // A migration/archive may legitimately take minutes. Keep the lock valid
    // for the lifetime of this process; dead local processes are still
    // detected by QLockFile's PID/hostname check.
    m_lock->setStaleLockTime(0);
}

V9RecoveryLock::~V9RecoveryLock()
{
    release();
}

QString V9RecoveryLock::lockPathForDatabase(const QString &databasePath)
{
    const QString path = normalizedPath(databasePath);
    return path.isEmpty() ? QString() : path + u".recovery-lock"_s;
}

bool V9RecoveryLock::acquire(QString *error)
{
    if (m_held)
        return true;
    if (m_databasePath.isEmpty() || m_lockPath.isEmpty()) {
        if (error)
            *error = u"the database path for the recovery lock is missing"_s;
        return false;
    }
    if (!QDir().mkpath(QFileInfo(m_databasePath).absolutePath())) {
        if (error)
            *error = u"the database directory for the recovery lock is unavailable"_s;
        return false;
    }
    if (heldByCurrentThread(m_lockPath)) {
        if (error)
            *error = u"this thread already owns the recovery lock"_s;
        return false;
    }
    if (!m_lock->tryLock(0)) {
        if (error)
            *error = u"another Qupil process or thread still owns the recovery lock"_s;
        return false;
    }
    {
        QMutexLocker locker(&s_mutex);
        const auto it = s_holders.constFind(m_lockPath);
        if (it != s_holders.cend() && *it != QThread::currentThreadId()) {
            locker.unlock();
            m_lock->unlock();
            if (error)
                *error = u"another Qupil thread still owns the recovery lock"_s;
            return false;
        }
        s_holders.insert(m_lockPath, QThread::currentThreadId());
    }
    m_ownerThread = QThread::currentThreadId();
    m_held = true;
    return true;
}

void V9RecoveryLock::release()
{
    if (!m_held)
        return;
    m_held = false;
    {
        QMutexLocker locker(&s_mutex);
        const auto it = s_holders.constFind(m_lockPath);
        if (it != s_holders.cend() && *it == m_ownerThread)
            s_holders.erase(it);
    }
    m_ownerThread = nullptr;
    m_lock->unlock();
}

bool V9RecoveryLock::blocksDatabaseOpen(const QString &databasePath)
{
    return blocked(databasePath);
}

bool V9RecoveryLock::blocksWrites(const QString &databasePath)
{
    return blocked(databasePath);
}

} // namespace Qupil
