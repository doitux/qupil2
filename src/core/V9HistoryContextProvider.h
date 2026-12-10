// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

#include "V9HistoryGate.h"

namespace Qupil {

class Database;

/*!
    Reads the provisional local V9 history context from explicit database meta
    keys and checks it structurally.

    This is NOT an authentication or membership authority. The meta values can
    be written by anyone who can write the local database; loading them does not
    prove a group membership, a device join or a valid A4 baseline. The later A4
    baseline/join flow must authenticate and authorize the values separately.

    The provider deliberately does not derive the active origins from the
    origin table or from the change log: that table also contains historical
    origins needed for field clocks.

    Provisional test meta keys:
      v9_format_version      "3"
      v9_schema_version      "9"
      v9_group_id            opaque group id
      v9_history_id          opaque history id
      v9_baseline_id         opaque baseline id
      v9_state               v8_active | migrating | v9_active | conflict
      v9_active_origins      newline-separated, non-empty, contains the local device id
      v9_closed_v8_origins   newline-separated, may be empty but the key must exist
*/
class V9HistoryContextProvider
{
public:
    enum class Reason {
        None,
        DatabaseNotV9,
        InconsistentSchema,
        MissingFormatVersion,
        WrongFormatVersion,
        MissingSchemaVersion,
        WrongSchemaVersion,
        MissingGroupId,
        MissingHistoryId,
        MissingBaselineId,
        InvalidIdentifier,
        UnknownState,
        MissingActiveOrigins,
        MissingClosedOrigins,
        InvalidOrigin,
        DuplicateOrigin,
        OriginBothActiveAndClosed,
        LocalDeviceNotActive,
    };

    struct Result
    {
        //! Structural load only; never an authorization or membership proof.
        bool loaded = false;
        Reason reason = Reason::None;
        QString error;
        V9HistoryGate::Context context;
    };

    //! Reads and validates the local context; no writes and no repair.
    static Result read(Database &db);

    //! Short, stable text for diagnostics and later user guidance.
    static QString reasonText(Reason reason);

    //! Provisional meta keys; shared with tests until the A4 manifest exists.
    static const QString FormatVersionKey;
    static const QString SchemaVersionKey;
    static const QString GroupIdKey;
    static const QString HistoryIdKey;
    static const QString BaselineIdKey;
    static const QString StateKey;
    static const QString ActiveOriginsKey;
    static const QString ClosedV8OriginsKey;
};

} // namespace Qupil
