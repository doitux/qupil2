// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

#include "SyncCoordinator.h"

namespace Qupil {

class Database;

/*!
    Refuses the legacy V8 sync transports (Nextcloud folder and Wi-Fi) unless
    the local database is an unchanged productive V8 database.

    The check reads the actual database state; it does not rely on an
    in-memory flag. A V9 database, V9 metadata, the V8 migration archive table,
    V9 columns or an unreadable/incomplete schema state all block the legacy
    transport before any change is uploaded or applied. Read-only.
*/
class LegacySyncGuard
{
public:
    enum class Status {
        Allowed,
        NotOpen,       //!< there is no open local database
        Unreadable,    //!< the state could not be read safely
        Protected      //!< V9 or a recognisable transition/conflict state
    };

    enum class Reason {
        None,
        DatabaseNotOpen,
        MetaReadFailed,
        MissingSchemaVersion,
        InvalidSchemaVersion,
        SchemaNotV8,
        InconsistentSchema,
        V9Metadata,
        V8ArchiveTable,
        V9Table,
        V9Column,
        EpochActive,
        EpochStateInvalid,
        SyncCoordinatorCritical,
        SyncCoordinatorInvalid,
        SchemaReadFailed
    };

    struct Result
    {
        Status status = Status::Unreadable;
        Reason reason = Reason::MetaReadFailed;
        QString error;

        bool allowed() const { return status == Status::Allowed; }
    };

    //! Reads and validates the local state; no writes and no repair.
    //! A persisted Migrating state is accepted only together with the caller's
    //! own valid critical migration lease; normal V8 syncs never pass one.
    static Result check(Database &db, const SyncCoordinator::Lease *selfLease = nullptr);

    //! Short, stable text for diagnostics.
    static QString reasonText(Reason reason);
};

} // namespace Qupil
