// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Windows and Linux: backups of the system copy whole folders, no file can be kept out of them. A
// computer set up from one has another id; older data on the same one do not know its last change
// (DeviceMark::sent). A copy of the whole system brings the id of the computer along (OP-128).

#include "ThisDevice.h"

#include <QSysInfo>

namespace ThisDevice {

QString id()
{
    return QString::fromLatin1(QSysInfo::machineUniqueId().toHex());
}

void keepOutOfBackups(const QString &) { }

bool isKeptOutOfBackups(const QString &)
{
    return true;
}

} // namespace ThisDevice
