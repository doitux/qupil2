// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V8MigrationArchive.h"

using namespace Qt::StringLiterals;

namespace Qupil {

qint64 V8MigrationArchive::s_writeLimit = -1;

V8MigrationArchive::Result V8MigrationArchive::create(Database &, const QString &, const QByteArray &,
                                                      const CreateOptions &)
{
    return { false, Reason::InvalidArgument, u"The V8 migration archive is not implemented yet."_s };
}

V8MigrationArchive::Result V8MigrationArchive::verify(const QString &, const QByteArray &)
{
    return { false, Reason::InvalidArgument, u"The V8 migration archive is not implemented yet."_s };
}

V8MigrationArchive::Result V8MigrationArchive::restore(const QString &, const QByteArray &, const QString &)
{
    return { false, Reason::InvalidArgument, u"The V8 migration archive is not implemented yet."_s };
}

QString V8MigrationArchive::fileName(const QDateTime &, const QByteArray &)
{
    return {};
}

bool V8MigrationArchive::encodeHeader(const Header &, QByteArray *, QString *)
{
    return false;
}

bool V8MigrationArchive::decodeHeader(const QByteArray &, Header *, QString *)
{
    return false;
}

QByteArray V8MigrationArchive::headerAssociatedData(const QByteArray &)
{
    return {};
}

QByteArray V8MigrationArchive::blockAssociatedData(const QByteArray &, const QByteArray &, quint32, quint32,
                                                   quint64)
{
    return {};
}

QByteArray V8MigrationArchive::outerPrefix(const QByteArray &)
{
    return {};
}

QByteArray V8MigrationArchive::blockHash(const QByteArray &)
{
    return {};
}

bool V8MigrationArchive::expectedArchiveLength(const Header &, quint64 *, QString *)
{
    return false;
}

QString V8MigrationArchive::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None:
        return {};
    case Reason::InvalidArgument:
        return u"invalid argument"_s;
    case Reason::InvalidKey:
        return u"invalid archive key"_s;
    case Reason::DatabaseNotOpen:
        return u"database is not open"_s;
    case Reason::WrongSchemaVersion:
        return u"database is not schema 8"_s;
    case Reason::InvalidArchiveId:
        return u"invalid archive id"_s;
    case Reason::InvalidCreatedAt:
        return u"invalid creation time"_s;
    case Reason::ArchiveTooLarge:
        return u"archive is too large"_s;
    case Reason::TempDirectoryFailed:
        return u"temporary directory failed"_s;
    case Reason::BackupFailed:
        return u"database snapshot failed"_s;
    case Reason::ReadFailed:
        return u"read failed"_s;
    case Reason::WriteFailed:
        return u"write failed"_s;
    case Reason::ArchiveExists:
        return u"archive already exists"_s;
    case Reason::HeaderInvalid:
        return u"archive header is invalid"_s;
    case Reason::HeaderTooLarge:
        return u"archive header is too large"_s;
    case Reason::UnsupportedVersion:
        return u"unsupported archive version"_s;
    case Reason::AuthenticationFailed:
        return u"archive authentication failed"_s;
    case Reason::Truncated:
        return u"archive is truncated"_s;
    case Reason::TrailingData:
        return u"archive has trailing data"_s;
    case Reason::BlockAuthenticationFailed:
        return u"archive block authentication failed"_s;
    case Reason::NotSqlite:
        return u"archive does not contain an SQLite database"_s;
    case Reason::ChecksumMismatch:
        return u"archive checksum does not match"_s;
    case Reason::TargetExists:
        return u"restore target already exists"_s;
    case Reason::IntegrityCheckFailed:
        return u"SQLite integrity check failed"_s;
    case Reason::SchemaMismatch:
        return u"restored database is not schema 8"_s;
    case Reason::CleanupFailed:
        return u"temporary data could not be removed"_s;
    }
    return u"unknown archive error"_s;
}

} // namespace Qupil
