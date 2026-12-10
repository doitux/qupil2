// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9OldDeviceBoundary.h"

using namespace Qt::StringLiterals;

namespace Qupil {

V9OldDeviceBoundary::Result V9OldDeviceBoundary::evaluate(const Input &)
{
    // Stub for the RED phase: no evidence is evaluated yet.
    Result result;
    result.error = u"not implemented"_s;
    return result;
}

QString V9OldDeviceBoundary::blockerText(Blocker blocker)
{
    switch (blocker) {
    case Blocker::None: return u"none"_s;
    case Blocker::NoOldDevices: return u"no documented old devices"_s;
    case Blocker::InvalidDeviceId: return u"invalid old device id"_s;
    case Blocker::DuplicateDevice: return u"duplicate old device id"_s;
    case Blocker::MissingArchive: return u"missing V8 device archive"_s;
    case Blocker::ArchiveDeviceMismatch: return u"archive belongs to another device"_s;
    case Blocker::ArchiveNotV8: return u"archive is not a V8 archive"_s;
    case Blocker::ArchiveNotVerified: return u"archive was not verified"_s;
    case Blocker::ArchiveNotRestored: return u"archive was not restored and checked"_s;
    case Blocker::ArchiveNotOutsideDevice: return u"archive is not declared outside the device"_s;
    case Blocker::UnresolvedOfflineDevice: return u"offline device has no explicit decision"_s;
    case Blocker::ActiveOldOrigin: return u"old device is active in the V9 origins"_s;
    case Blocker::LegacyAndV9NotSeparated: return u"legacy and V9 sync roots are not separate"_s;
    case Blocker::V9KeyNotSeparated: return u"V9 sync does not use a separate key"_s;
    case Blocker::LegacyAccessRevocationUnverified:
        return u"old Nextcloud app-password revocation is not technically verified"_s;
    }
    return u"unknown"_s;
}

} // namespace Qupil
