// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "V8MigrationArchive.h"

namespace Qupil {

/*!
    Release contract for the old-device boundary of a protected V8 → V9 test
    cutover.

    The contract checks only locally supplied prerequisites: one verified and
    restorable V8 archive per documented old device, an explicit decision for
    offline devices, no old origin in the active V9 set and a separate V9 sync
    area/key. It cannot prove that the old Nextcloud app passwords were revoked:
    that is a server-side action and WebDAV gives Qupil no trustworthy
    revocation proof. Therefore this component never reports
    legacyAccessRevocationVerified or releaseAllowed as true. A claim, a test
    flag or synthetic evidence is reported as unverified and remains a blocker.

    A distinct V9 folder and key are still only a logical separation. The hard
    server-side boundary remains the revocation of the old device-specific app
    passwords outside Qupil.
*/
class V9OldDeviceBoundary
{
public:
    enum class Blocker {
        None,
        NoOldDevices,
        InvalidDeviceId,
        DuplicateDevice,
        MissingArchive,
        ArchiveDeviceMismatch,
        ArchiveNotV8,
        ArchiveNotVerified,
        ArchiveNotRestored,
        ArchiveNotOutsideDevice,
        UnresolvedOfflineDevice,
        ActiveOldOrigin,
        LegacyAndV9NotSeparated,
        V9KeyNotSeparated,
        LegacyAccessRevocationUnverified,
    };

    //! What the caller knows about the old Nextcloud access. None of these
    //! values is a technical revocation proof; they only improve the report.
    enum class LegacyAccessEvidence {
        Missing,
        OperatorClaim,
        SyntheticTest,
    };

    struct Device
    {
        QString deviceId;
        //! No reliable recent contact: it needs an explicit decision, never an
        //! automatic join.
        bool offline = false;
        //! Set only by an explicit user/operator decision, not by an automatic path.
        bool explicitlyAccountedFor = false;
        V8MigrationArchive::Result archive;
        //! Caller declaration that the archive is stored and checked outside this device.
        //! The contract does not verify the physical location.
        bool archiveAvailableOutsideDevice = false;
    };

    struct Input
    {
        QList<Device> oldDevices;
        QStringList activeV9Origins;
        QString legacySyncRoot;   //!< e.g. "Qupil"
        QString v9SyncRoot;       //!< e.g. "Qupil-Sync2"
        bool v9UsesSeparateKey = false;
        LegacyAccessEvidence legacyAccessEvidence = LegacyAccessEvidence::Missing;
    };

    struct Result
    {
        //! All supplied local evidence is complete. This includes caller
        //! declarations such as the outside-device archive location.
        bool localEvidenceComplete = false;
        //! Never true in this component: Nextcloud revocation is not verifiable here.
        bool legacyAccessRevocationVerified = false;
        //! Never true in this component. A later, independently verified
        //! integration is required before a real release can be considered.
        bool releaseAllowed = false;
        QList<Blocker> blockers;
        QString error;

        bool has(Blocker blocker) const { return blockers.contains(blocker); }
    };

    //! Pure, read-only evaluation of the supplied evidence. No database, file,
    //! network or Nextcloud access.
    static Result evaluate(const Input &input);

    static QString blockerText(Blocker blocker);
};

} // namespace Qupil
