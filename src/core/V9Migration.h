// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include <functional>
#include <optional>

#include "SyncCoordinator.h"
#include "V9BaselineInitializer.h"

namespace Qupil {

class Database;

/*!
    Protected, local V8 -> V9 migration workflow.

    The workflow is intentionally not wired to the app UI. It is the tested
    technical path a later product connection can use:

      1. acquire the critical SyncCoordinator migration lease,
      2. write an atomic migration journal,
      3. create and verify a complete encrypted V8 archive,
      4. reopen the live database as protected V9 (SQLite transaction),
      5. run Store::catchUp() for V9 fields received from newer devices,
      6. initialize fresh active V9 origins with V9BaselineInitializer,
      7. verify the V9 context and record a post-migration fingerprint.

    The archive and journal are the recovery sources. A failed step rolls back
    to the archived V8 database before the caller uses the database again.
    recover() and rollback() refuse to overwrite a V9 database whose data or
    context does not match the recorded fingerprints. The archive key is a
    local, owner-only key file created by this class. It is never written into
    the journal.
*/
class V9Migration
{
public:
    static constexpr int JournalVersion = 2;
    static constexpr int KeySize = 32;
    static constexpr int FingerprintSize = 32;

    static const QString JournalFile;
    static const QString KeyFile;
    //! Additive meta marker that binds a visible V9 state to its journal.
    static const QString MigrationIdKey;

    enum class Reason {
        None,
        InvalidArgument,
        DatabaseNotOpen,
        WrongSchema,
        AlreadyV9,
        ProtectedState,
        JournalExists,
        JournalFailed,
        JournalUnreadable,
        KeyFailed,
        ArchiveFailed,
        V9OpenFailed,
        CatchUpFailed,
        BaselineFailed,
        VerifyFailed,
        FingerprintFailed,
        RollbackFailed,
        NewDataPresent,
        WrongPath,
        LiveMissing,
        LiveUnreadable,
        ArchiveUnavailable,
        RecoveryUnsafe,
        RestoreInvalid,
        RecoveryFailed,
        NoJournal,
        InjectedFailure,
        LeaseFailed,
        LockFailed,
    };

    enum class Stage {
        Prepared,
        V9Schema,
        Active,
        RollingBack,
        RolledBack,
        Failed,
    };

    enum class FailPoint {
        None,
        AfterArchive,
        AfterV9Open,
        //! Test-only: crash after opening V9 but before the schema fingerprint.
        AfterV9SchemaBeforeFingerprint,
        AfterCatchUp,
        AfterInitializer,
        //! Test-only: exercise the automatic rollback while the lease is held.
        RollbackAfterV9Open,
    };

    struct Options
    {
        QString dataDirectory;
        V9BaselineInitializer::Options baseline;
        //! Test-only injection point; production callers leave it None.
        FailPoint failPoint = FailPoint::None;
    };

    struct Result
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        QString archivePath;
        QString journalPath;
        QString oldDeviceId;
        QString newDeviceId;
        QString baselineHash;
        QString baselineId;
        qint64 archivedRows = 0;
        QByteArray postFingerprint;
        QByteArray schemaFingerprint;
        bool archiveAvailable = false;
        QString replacedPath;
        //! recover() only: the active V9 database is healthy but contains data
        //! beyond the original post-migration fingerprint. Recovery succeeds;
        //! rollback remains refused because the journal keeps the original hash.
        bool newDataSinceMigration = false;
    };

    static Result migrate(Database &db, const Options &options);

    /*!
        Resolves an interrupted migration before the live database is opened.
        \a livePath and \a dataDirectory must identify the database and its
        migration files. The caller must not have the database open. The call
        holds an exclusive recovery lock next to the live database from the
        first journal read until the final exchange. Database::open() and
        Database::transaction() refuse another thread/process while that lock
        is held.
    */
    static Result recover(const QString &livePath, const QString &dataDirectory, QString *error = nullptr);

    /*!
        Restores the archived V8 database only if the current V9 database still
        matches \a expectedFingerprint. New V9 changes make this fail closed.
    */
    static Result rollback(const QString &livePath, const QString &dataDirectory,
                           const QByteArray &expectedFingerprint, QString *error = nullptr);

    //! Canonical post-migration fingerprint (context + data + version vector).
    static std::optional<QByteArray> fingerprint(Database &db, QString *error = nullptr);

    //! Internal protected open used by migration/recovery; not a product path.
    static bool openProtectedV9(Database &db, const QString &path, QString *error = nullptr);

    //! Creates the local archive key once; a damaged key file is never replaced.
    static QByteArray loadOrCreateArchiveKey(const QString &dataDirectory, QString *error = nullptr);
    static QByteArray loadArchiveKey(const QString &dataDirectory, QString *error = nullptr);

    static QString journalPath(const QString &dataDirectory);
    static QString keyPath(const QString &dataDirectory);
    static QString reasonText(Reason reason);
    static QString stageName(Stage stage);

    //! Test-only hook after the migration lease was acquired and re-checked.
    //! Production code leaves it empty.
    static void setTestHookForTest(std::function<void(const SyncCoordinator::Lease &)> hook);
    //! Test-only hook to simulate a failing marker write. Empty in production.
    static void setMarkerHookForTest(std::function<bool()> hook);
    //! Test-only hook inside the consistent semantic read transaction.
    static void setDigestHookForTest(std::function<void()> hook);
    //! Test-only hook after the initial comparison and restore preparation,
    //! immediately before the final revalidation and the file exchange.
    static void setComparisonHookForTest(std::function<void()> hook);
};

} // namespace Qupil
