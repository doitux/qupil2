// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

#include "V9BaselineInitializer.h"

namespace Qupil {

class Database;

/*!
    Protected, local V8 -> V9 migration workflow.

    The workflow is intentionally not wired to the app UI. It is the tested
    technical path a later product connection can use:

      1. create and verify a complete encrypted V8 archive,
      2. write an atomic migration journal,
      3. reopen the live database as protected V9 (SQLite transaction),
      4. run Store::catchUp() for V9 fields received from newer devices,
      5. initialize fresh active V9 origins with V9BaselineInitializer,
      6. verify the V9 context and record a post-migration fingerprint.

    The archive and journal are the recovery sources. A failed step rolls back
    to the archived V8 database before the caller uses the database again.
    rollback() additionally refuses if new V9 changes appeared after migration,
    so it cannot silently overwrite new user data.

    The archive key is a local, owner-only key file created by this class. It is
    never written into the journal. The class requires that no sync is active;
    callers use SyncCoordinator for that in the later product connection.
*/
class V9Migration
{
public:
    static constexpr int JournalVersion = 1;
    static constexpr int KeySize = 32;

    static const QString JournalFile;
    static const QString KeyFile;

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
        RecoveryFailed,
        NoJournal,
        InjectedFailure,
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
        AfterCatchUp,
        AfterInitializer,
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
    };

    static Result migrate(Database &db, const Options &options);

    /*!
        Resolves an interrupted migration before the live database is opened.
        \a livePath and \a dataDirectory must identify the database and its
        migration files. The caller must not have the database open.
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

    //! Creates the local archive key once; a damaged key file is never replaced.
    static QByteArray loadOrCreateArchiveKey(const QString &dataDirectory, QString *error = nullptr);
    static QByteArray loadArchiveKey(const QString &dataDirectory, QString *error = nullptr);

    static QString journalPath(const QString &dataDirectory);
    static QString keyPath(const QString &dataDirectory);
    static QString reasonText(Reason reason);
    static QString stageName(Stage stage);
};

} // namespace Qupil
