// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

/*!
    For DeviceMark: what tells this device from one its data were moved to, and how a file stays out of
    the system's backups.

    iOS: identifierForVendor and "excluded from backup"; macOS: the computer's id and the same for Time
    Machine; Android: ANDROID_ID (Qupil takes no part in Android's backups, but moving to a new phone may
    take the data along all the same); Windows and Linux: the computer's id.
*/
namespace ThisDevice {

//! Empty: not known. It is never stored or sent, only a hash of it is kept beside the data
QString id();
void keepOutOfBackups(const QString &path);
//! For the tests: nothing would say that it is not kept out. True where a system has no such thing
bool isKeptOutOfBackups(const QString &path);

} // namespace ThisDevice
