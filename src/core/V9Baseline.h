// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

#include "EpochActivation.h"

namespace Qupil {

class Store;

/*!
    Canonical baseline of the synchronized data state.

    The digest covers all synchronized entity rows (including tombstones and
    every stored field), the complete version vector, schema and sync format,
    and changes of unknown entities or fields that are still held back in the
    change log. Device-local metadata (device id, clock, origin numbering,
    field clocks, device table) is excluded, so two devices with the same
    synchronized state produce the same baseline.

    The version vector is also hashed separately because the epoch proposal
    carries both values. A missing or different peer baseline must block a
    binding proposal; the caller may retry after ordinary synchronization.
*/
class V9Baseline
{
public:
    struct Snapshot
    {
        EpochBaseline value;
        VersionVector versions;
        QByteArray dataDigest;
        int schemaVersion = 0;
        int syncFormat = 0;

        bool valid() const;
    };

    enum class Status {
        Equal,       //!< every expected device has the same baseline
        Missing,     //!< at least one expected device has no usable baseline
        Different,   //!< at least one expected device has another baseline
        Invalid,     //!< invalid local/expected input
    };

    struct Comparison
    {
        Status status = Status::Invalid;
        QStringList missing;
        QStringList different;
        QString error;

        bool canPublishProposal() const { return status == Status::Equal; }
    };

    //! Reads a consistent snapshot from an open Store/Database.
    static std::optional<Snapshot> capture(Store &store, QString *error = nullptr);

    /*!
        Compares the local snapshot with the visible snapshots of the expected
        devices. \a peers contains the other devices by id; \a localDevice is
        compared directly. A proposal may only be generated for Status::Equal.
    */
    static Comparison preflight(const QString &localDevice, const Snapshot &local,
                                const QMap<QString, Snapshot> &peers,
                                const QStringList &expectedDevices);

    static QString statusText(Status status);

    //! Test-only hook after the snapshot transaction started and the version
    //! vector was read. Production code leaves it empty.
    static void setCaptureHookForTest(std::function<void()> hook);
};

} // namespace Qupil
