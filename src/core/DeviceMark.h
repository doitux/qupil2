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
    phone to phone or by copying the folder), also when this one cannot say what it is.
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

/*!
    The highest number of a change that has left this device under that id, kept in the settings, outside
    of the data. Data of that id that do not know it are older ones put back: a number given out once more
    would be taken for known everywhere. Noted before the changes go out (Store::changesOf), from any thread.
    False: it could not be kept, then nothing may go out.
*/
struct Sent
{
    qint64 seq = 0;    // 0: nothing yet
    qint64 time = 0;   // of that change
};
bool noteSent(const QString &deviceId, qint64 seq, qint64 time);
Sent sent(const QString &deviceId);

} // namespace Qupil::DeviceMark
