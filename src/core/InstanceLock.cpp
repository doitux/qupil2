// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "InstanceLock.h"

#include <QDir>

using namespace Qt::StringLiterals;

namespace Qupil {

InstanceLock::Result InstanceLock::acquire(const QString &dataDir)
{
    QDir().mkpath(dataDir);
    m_lock = std::make_unique<QLockFile>(QDir(dataDir).filePath(u"qupil.lock"_s));
    // Never "stale by age": a Qupil may run for days. A lock whose process is gone is still
    // recognised and taken over by QLockFile.
    m_lock->setStaleLockTime(0);
    if (m_lock->tryLock(300))
        return Acquired;
    // Held by a running Qupil: the only case that keeps this one from starting. A folder
    // where no lock can be written (read only) is left to the database to report.
    return m_lock->error() == QLockFile::LockFailedError ? HeldByAnother : NotPossible;
}

} // namespace Qupil
