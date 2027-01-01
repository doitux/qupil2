// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

#include <functional>

/*!
    A mark of this device beside the data, which no backup of the system takes along. The database notes
    the mark it belongs to: when the two do not fit, the data came from another device (a new iPhone or a
    new Mac set up from the old one's backup) or are an older state of this one. Then the device needs an
    id of its own (Database::belongTo), otherwise two devices number their changes alike and each takes
    the other's for known (OP-117, S1).

    The mark is a random text in the file "device-mark" in the data folder. It is a new one when the file
    is missing (kept out of backups) or when it names another device (moved without a backup, e.g. from
    phone to phone or by copying the folder).
*/
namespace Qupil::DeviceMark {

struct Platform
{
    //! What only this device has (never stored itself, only a hash of it). Empty: not known
    std::function<QString()> device;
    //! Keeps the file out of the system's backups
    std::function<void(const QString &path)> keepOutOfBackups;
};
//! Set in main() before the data are opened
void setPlatform(const Platform &platform);

//! The mark of this device for the data in that folder; written when there is none. Empty: it could not be written
QString of(const QString &dataDir);

} // namespace Qupil::DeviceMark
