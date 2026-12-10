// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9OldDeviceBoundary.h"

#include <QSet>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

void addBlocker(QList<Qupil::V9OldDeviceBoundary::Blocker> *blockers,
                Qupil::V9OldDeviceBoundary::Blocker blocker)
{
    if (blocker != Qupil::V9OldDeviceBoundary::Blocker::None && !blockers->contains(blocker))
        blockers->append(blocker);
}

bool rootsOverlap(const QString &legacy, const QString &v9)
{
    return legacy == v9 || legacy.startsWith(v9 + u'/') || v9.startsWith(legacy + u'/');
}

QString evidenceText(Qupil::V9OldDeviceBoundary::LegacyAccessEvidence evidence)
{
    switch (evidence) {
    case Qupil::V9OldDeviceBoundary::LegacyAccessEvidence::Missing:
        return u"no revocation evidence was supplied"_s;
    case Qupil::V9OldDeviceBoundary::LegacyAccessEvidence::OperatorClaim:
        return u"an operator claim is not a technical revocation proof"_s;
    case Qupil::V9OldDeviceBoundary::LegacyAccessEvidence::SyntheticTest:
        return u"synthetic test evidence is not a Nextcloud revocation"_s;
    }
    return u"unknown revocation evidence"_s;
}

} // namespace

namespace Qupil {

V9OldDeviceBoundary::Result V9OldDeviceBoundary::evaluate(const Input &input)
{
    Result result;
    QList<Blocker> localBlockers;

    if (input.oldDevices.isEmpty())
        addBlocker(&localBlockers, Blocker::NoOldDevices);

    QSet<QString> seenDevices;
    for (const Device &device : input.oldDevices) {
        const QString id = device.deviceId.trimmed();
        if (id.isEmpty() || id != device.deviceId) {
            addBlocker(&localBlockers, Blocker::InvalidDeviceId);
            continue;
        }
        if (seenDevices.contains(id))
            addBlocker(&localBlockers, Blocker::DuplicateDevice);
        else
            seenDevices.insert(id);

        if (!device.archive.ok || device.archive.archivePath.isEmpty())
            addBlocker(&localBlockers, Blocker::MissingArchive);
        if (device.archive.header.schemaVersion != 8)
            addBlocker(&localBlockers, Blocker::ArchiveNotV8);
        if (device.archive.header.deviceId != id)
            addBlocker(&localBlockers, Blocker::ArchiveDeviceMismatch);
        if (!device.archive.archiveVerified)
            addBlocker(&localBlockers, Blocker::ArchiveNotVerified);
        if (!device.archive.restoreVerified)
            addBlocker(&localBlockers, Blocker::ArchiveNotRestored);
        if (!device.archiveAvailableOutsideDevice)
            addBlocker(&localBlockers, Blocker::ArchiveNotOutsideDevice);
        if (device.offline && !device.explicitlyAccountedFor)
            addBlocker(&localBlockers, Blocker::UnresolvedOfflineDevice);
        if (input.activeV9Origins.contains(id))
            addBlocker(&localBlockers, Blocker::ActiveOldOrigin);
    }

    const QString legacyRoot = input.legacySyncRoot.trimmed();
    const QString v9Root = input.v9SyncRoot.trimmed();
    if (legacyRoot.isEmpty() || v9Root.isEmpty() || rootsOverlap(legacyRoot, v9Root))
        addBlocker(&localBlockers, Blocker::LegacyAndV9NotSeparated);
    if (!input.v9UsesSeparateKey)
        addBlocker(&localBlockers, Blocker::V9KeyNotSeparated);

    result.localEvidenceComplete = localBlockers.isEmpty();
    result.blockers = localBlockers;

    // The old Nextcloud app passwords are revoked outside Qupil. WebDAV cannot
    // prove that no old device still has access, so this remains a hard blocker
    // independent of any claim or synthetic test evidence.
    addBlocker(&result.blockers, Blocker::LegacyAccessRevocationUnverified);
    result.legacyAccessRevocationVerified = false;
    result.releaseAllowed = false;

    QStringList parts;
    for (const Blocker blocker : std::as_const(result.blockers))
        parts << blockerText(blocker);
    parts << evidenceText(input.legacyAccessEvidence);
    result.error = parts.join(u"; "_s);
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
