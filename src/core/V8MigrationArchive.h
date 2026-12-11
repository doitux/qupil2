// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <functional>

class QFile;

namespace Qupil {

class Database;

/*!
    A complete, encrypted archive of the V8 database of one device.

    The archive is a streaming file (magic "QV8A", format version 1):

      - an authenticated header sealed with XChaCha20-Poly1305,
      - the complete SQLite snapshot in 1 MiB blocks, each sealed separately.

    The encrypted header carries the archive id, the original device id,
    schema 8, sync format 2, the creation time, the block layout, the exact
    snapshot length and its SHA-256. The associated data of every block binds
    the header, its position and its expected plain length. The archive key is
    supplied by the caller; there is no built-in key and no password handling.

    Creation uses Database::backupTo() (VACUUM INTO) only in a private,
    uniquely named temporary directory. Existing archive files and restore
    targets are never replaced. A created archive is reported as successful
    only after it was closed, reopened and verified again.

    Restoring writes a new file with QIODevice::NewOnly, verifies the complete
    plaintext and the SQLite database read-only, and removes an incomplete
    target on failure. It does not reset the device id, does not run TakeOver,
    does not join a sync group and does not start a sync. The restored file
    keeps the original device identities and history.

    Limits are deliberately conservative: 64 KiB of plain header and 8 GiB of
    archive file. Untrusted lengths are checked before memory is allocated.
    The file is flushed and read back, but no fsync or power-loss durability is
    claimed. A process crash can leave a partial archive or a partial restore
    target behind; such a file is not reported as successful and verify()
    rejects an incomplete archive. Temporary plaintext can remain after a
    process crash; physical secure deletion on SSDs or copy-on-write file
    systems is not claimed.
*/
class V8MigrationArchive
{
public:
    static constexpr int FormatVersion = 1;
    static constexpr int KeySize = 32;
    static constexpr int ArchiveIdSize = 16;
    static constexpr qint64 BlockSize = 1024 * 1024;
    static constexpr qint64 MaxHeaderBytes = 64 * 1024;
    static constexpr qint64 MaxArchiveBytes = 8LL * 1024 * 1024 * 1024;

    enum class Reason {
        None,
        InvalidArgument,
        InvalidKey,
        DatabaseNotOpen,
        WrongSchemaVersion,
        InvalidArchiveId,
        InvalidCreatedAt,
        ArchiveTooLarge,
        TempDirectoryFailed,
        BackupFailed,
        ReadFailed,
        WriteFailed,
        ArchiveExists,
        HeaderInvalid,
        HeaderTooLarge,
        UnsupportedVersion,
        AuthenticationFailed,
        Truncated,
        TrailingData,
        BlockAuthenticationFailed,
        NotSqlite,
        ChecksumMismatch,
        TargetExists,
        IntegrityCheckFailed,
        SchemaMismatch,
        CleanupFailed,
    };

    struct Header
    {
        QByteArray archiveId;   //!< 16 random bytes
        QString deviceId;       //!< original device id (only inside the sealed header)
        int schemaVersion = 0;  //!< 8
        int syncFormat = 0;     //!< 2
        QDateTime createdUtc;
        quint32 blockSize = 0;  //!< 1 MiB
        quint32 blockCount = 0;
        quint64 originalLength = 0;
        QByteArray sha256;      //!< SHA-256 of the complete SQLite snapshot
    };

    struct CreateOptions
    {
        //! Empty: a random 16-byte id. Pinned ids are for tests and controlled tools.
        QByteArray archiveId;
        //! Invalid: the current UTC time. Pinned times are for tests and controlled tools.
        QDateTime createdUtc;
        //! Empty: QStandardPaths::AppDataLocation. The private work directory lives here.
        QString privateDirectory;
    };

    struct Result
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        QString archivePath;
        QString restoredPath;
        Header header;
        qint64 archiveLength = 0;
        //! Header and every block authenticated, including the total checksum.
        bool archiveVerified = false;
        //! An actual restore into a new SQLite file passed the read-only checks.
        bool restoreVerified = false;
    };

    //! Creates a new archive in \a directory. Never replaces an existing file.
    static Result create(Database &database, const QString &directory, const QByteArray &key,
                         const CreateOptions &options = {});

    //! Independently reads and authenticates the complete archive.
    static Result verify(const QString &archivePath, const QByteArray &key);

    /*!
        Read-only check that \a path is byte-identical to the SQLite snapshot
        described by \a header (length and SHA-256). The file is not opened as
        a database and is not modified.
    */
    static bool matchesSnapshot(const QString &path, const Header &header,
                                QString *error = nullptr);

    //! Restores into a new file and verifies the SQLite database read-only.
    static Result restore(const QString &archivePath, const QByteArray &key,
                          const QString &targetPath);

    //! v8m-<UTC time>-<32 hex archive id>.qv8a; empty for an invalid id or time.
    static QString fileName(const QDateTime &createdUtc, const QByteArray &archiveId);

    static QString reasonText(Reason reason);

private:
    //! Test-only access to the canonical header and archive layout.
    friend class V8MigrationArchiveTestAccess;

    static bool encodeHeader(const Header &header, QByteArray *plain, QString *error);
    static bool decodeHeader(const QByteArray &plain, Header *header, QString *error, Reason *reason);
    static bool readArchiveHeader(QFile &archive, const QByteArray &key, Header *header,
                                  QByteArray *plainHeader, QString *error, Reason *reason);
    static bool writeExact(QFile &file, const QByteArray &data, QString *error, Reason *reason);
    static QByteArray headerAssociatedData(const QByteArray &outerPrefix);
    static QByteArray blockAssociatedData(const QByteArray &archiveId, const QByteArray &headerHash,
                                          quint32 index, quint32 plainLength, quint64 originalLength);
    static QByteArray outerPrefix(const QByteArray &sealedHeader);
    static QByteArray blockHash(const QByteArray &plainHeader);
    static bool expectedArchiveLength(const Header &header, qint64 plainHeaderSize, quint64 *length,
                                      QString *error, Reason *reason);
    //! Removes only the target file, never a sidecar that may belong to someone else.
    static void removeRestoreTargetFile(const QString &path);

    //! Test-only write limit; -1 disables it. Production callers never set it.
    static qint64 s_writeLimit;
    //! Test-only hook after a restore target was created; empty in production.
    static std::function<void(const QString &)> s_restoreOpenedHook;
};

} // namespace Qupil
