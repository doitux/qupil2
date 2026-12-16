// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#pragma once

#include <QLockFile>
#include <QString>
#include <memory>

namespace Qupil {

/*!
    One Qupil per data folder. A second Qupil on the same folder (a second window, an older
    copy started from a forgotten shortcut) would write into the same database and backups at
    the same time. The lock is the file "qupil.lock" in the data folder; it goes when Qupil
    ends, and a lock left behind by a crashed Qupil is taken over (QLockFile sees that its
    process is gone).
*/
class InstanceLock
{
public:
    enum Result { Acquired, HeldByAnother, NotPossible };

    //! Tries to lock \a dataDir for this process
    Result acquire(const QString &dataDir);
    bool isLocked() const { return m_lock && m_lock->isLocked(); }

private:
    std::unique_ptr<QLockFile> m_lock;
};

} // namespace Qupil
