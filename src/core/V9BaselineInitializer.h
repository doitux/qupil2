// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>
#include <QStringList>

#include "V8MigrationArchive.h"

namespace Qupil {

class Database;

/*!
    Initializes fresh active V9 origins on a protected V9 test copy that was
    migrated from a complete, already archived V8 database.

    The old V8 change log is copied to the separate table v8_change_archive and
    removed from the active change_log. Old origins stay in the origin table for
    the field clocks, but are listed as closed V8 origins and may never appear
    as active V9 origins. The local device gets a new V9 origin and starts its
    next change at sequence 1.

    The caller must provide a successful V8MigrationArchive result with both
    archiveVerified and restoreVerified set. This class does not create or
    restore the V8 archive; it only consumes that proof. It also does not open
    or migrate a database, does not start a sync and does not join a device.

    Historical V8 data is preserved in v8_change_archive; the table is part of
    the protected test database and is not part of the active V9 history.
*/
class V9BaselineInitializer
{
public:
    enum class Reason {
        None,
        InvalidArgument,
        DatabaseNotV9,
        ArchiveProofMissing,
        ArchiveMismatch,
        AlreadyInitialized,
        UnexpectedV9History,
        InvalidOptions,
        InvalidOrigin,
        ActiveOriginConflict,
        OriginReadFailed,
        HistoryReadFailed,
        BaselineHashFailed,
        TransactionFailed,
        WriteFailed,
        ContextFailed,
        CommitFailed,
    };

    struct Options
    {
        QString groupId;
        QString historyId;
        //! Empty: derive a stable v8-<sha256> id from the V8 history.
        QString baselineId;
        //! Empty: generate a new UUIDv7. It must not be an old V8 origin.
        QString newDeviceId;
        //! Empty: only the new local origin. Otherwise must contain it and no old V8 origin.
        QStringList activeOrigins;
    };

    struct Result
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        QString v8BaselineHash;
        QString baselineId;
        QString newDeviceId;
        QStringList activeOrigins;
        QStringList closedV8Origins;
        qint64 archivedRows = 0;
        qint64 nextLocalSequence = 1;
    };

    /*!
        Runs on an already opened schema-9 test database whose old V8 rows are
        still in change_log with schema -1. All database changes are written in
        one transaction; a failure rolls back the work copy. A failed call can
        leave the Database object's in-memory device id/sequence changed even
        though its file was rolled back, so the caller must discard or reopen
        the work copy before using it again.
    */
    static Result initialize(Database &db, const V8MigrationArchive::Result &archiveProof,
                             const Options &options);

    static QString reasonText(Reason reason);

    static const QString ChangeArchiveTable;
    static const QString BaselineHashKey;
};

} // namespace Qupil
