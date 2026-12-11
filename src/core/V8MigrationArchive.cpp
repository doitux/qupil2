// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V8MigrationArchive.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>

#include <algorithm>
#include <limits>

#include "Crypto.h"
#include "Database.h"
#include "Schema.h"

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

const QByteArray kOuterMagic = QByteArrayLiteral("QV8A");
const QByteArray kHeaderMagic = QByteArrayLiteral("Q8MH");
const QByteArray kHeaderContext = QByteArrayLiteral("qupil-v8m-archive-header-v1");
const QByteArray kBlockContext = QByteArrayLiteral("qupil-v8m-archive-block-v1");
const QByteArray kSqliteMagic = QByteArrayLiteral("SQLite format 3\0");
constexpr quint8 kOuterVersion = 1;
constexpr quint8 kHeaderVersion = 1;
constexpr quint8 kV8SchemaVersion = 8;
constexpr quint8 kV8SyncFormat = 2;
constexpr quint16 kHeaderReserved = 0;
constexpr int kOuterPrefixSize = 12;
constexpr int kSealedOverhead = 24 + 16;   // XChaCha20 nonce + Poly1305 tag
constexpr int kHeaderOverhead = 4 + 1 + 1 + 1 + 1 + 16 + 8 + 4 + 4 + 8 + 32 + 2;
constexpr int kMaxDeviceIdBytes = 256;

V8MigrationArchive::Result failure(V8MigrationArchive::Reason reason, const QString &error)
{
    V8MigrationArchive::Result result;
    result.reason = reason;
    result.error = error;
    return result;
}

bool anySidecarExists(const QString &path)
{
    for (const char *suffix : { "-wal", "-shm", "-journal" })
        if (QFileInfo::exists(path + QLatin1StringView(suffix)))
            return true;
    return false;
}

bool hasOnlyOwnerPermissions(const QString &path)
{
#if defined(Q_OS_WIN) || defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    // The app sandbox/ACL is the relevant boundary there. QFile permissions do
    // not expose POSIX mode bits here, so no unverified promise is made.
    Q_UNUSED(path);
    return true;
#else
    const QFileDevice::Permissions others = QFileDevice::ReadGroup | QFileDevice::WriteGroup
                                            | QFileDevice::ExeGroup | QFileDevice::ReadOther
                                            | QFileDevice::WriteOther | QFileDevice::ExeOther;
    return (QFile::permissions(path) & others) == QFileDevice::Permissions();
#endif
}

bool readExact(QFile &file, char *data, qint64 size, QString *error, V8MigrationArchive::Reason *reason)
{
    qint64 done = 0;
    while (done < size) {
        const qint64 read = file.read(data + done, size - done);
        if (read < 0) {
            *error = file.errorString();
            *reason = V8MigrationArchive::Reason::ReadFailed;
            return false;
        }
        if (read == 0) {
            *error = u"The archive ends before the expected length."_s;
            *reason = V8MigrationArchive::Reason::Truncated;
            return false;
        }
        done += read;
    }
    return true;
}

bool readExact(QFile &file, QByteArray *data, int size, QString *error, V8MigrationArchive::Reason *reason)
{
    data->resize(size);
    return readExact(file, data->data(), size, error, reason);
}

bool hashFile(const QString &path, QByteArray *sha256, quint64 *size, QString *error,
              V8MigrationArchive::Reason *reason)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        *reason = V8MigrationArchive::Reason::ReadFailed;
        return false;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    quint64 total = 0;
    QByteArray block;
    while (!(block = file.read(V8MigrationArchive::BlockSize)).isEmpty()) {
        hash.addData(block);
        total += quint64(block.size());
        if (file.error() != QFileDevice::NoError) {
            *error = file.errorString();
            *reason = V8MigrationArchive::Reason::ReadFailed;
            return false;
        }
    }
    if (file.error() != QFileDevice::NoError) {
        *error = file.errorString();
        *reason = V8MigrationArchive::Reason::ReadFailed;
        return false;
    }
    *sha256 = hash.result();
    *size = total;
    return true;
}

QString quoted(const QString &name)
{
    QString out = name;
    out.replace(u'"', u"\"\""_s);
    return u'"' + out + u'"';
}

QString metaValue(const QSqlDatabase &db, const QString &key, bool *ok)
{
    QSqlQuery q(db);
    q.prepare(u"SELECT value FROM meta WHERE key = ?"_s);
    q.addBindValue(key);
    if (!q.exec() || !q.next()) {
        *ok = false;
        return {};
    }
    *ok = true;
    return q.value(0).toString();
}

bool verifySqlite(const QString &path, const V8MigrationArchive::Header &header, QString *error,
                  V8MigrationArchive::Reason *reason)
{
    const QString connection = u"qupil-v8m-check-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
        db.setDatabaseName(path);
        db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
        if (!db.open()) {
            *error = db.lastError().text();
            *reason = V8MigrationArchive::Reason::NotSqlite;
        } else {
            QSqlQuery query(db);
            if (!query.exec(u"PRAGMA query_only = 1"_s)) {
                *error = query.lastError().text();
                *reason = V8MigrationArchive::Reason::IntegrityCheckFailed;
            } else if (!query.exec(u"PRAGMA integrity_check"_s)) {
                *error = query.lastError().text();
                *reason = V8MigrationArchive::Reason::IntegrityCheckFailed;
            } else {
                bool integrityOk = true;
                bool sawIntegrityRow = false;
                while (query.next()) {
                    sawIntegrityRow = true;
                    if (query.value(0).toString() != u"ok"_s)
                        integrityOk = false;
                }
                if (!sawIntegrityRow || !integrityOk) {
                    *error = u"SQLite reported a damaged database."_s;
                    *reason = V8MigrationArchive::Reason::IntegrityCheckFailed;
                } else {
                    const QStringList tables = db.tables();
                    QStringList required { u"meta"_s, u"field_clock"_s, u"change_log"_s,
                                           u"origin"_s, u"device"_s };
                    for (const EntityDef &entity : Schema::entities())
                        required << entity.name;
                    for (const QString &table : std::as_const(required)) {
                        if (!tables.contains(table)) {
                            *error = u"The restored database is missing the table %1."_s.arg(table);
                            *reason = V8MigrationArchive::Reason::SchemaMismatch;
                            break;
                        }
                    }

                    // The complete V8 layout, not only the table names: an archive
                    // must not smuggle V9 or other columns into the restored file.
                    if (reason && *reason == V8MigrationArchive::Reason::None) {
                        QHash<QString, QHash<QString, QString>> expected;
                        expected.insert(u"meta"_s, { { u"key"_s, u"TEXT"_s }, { u"value"_s, u"TEXT"_s } });
                        expected.insert(u"field_clock"_s,
                                        { { u"entity"_s, u"TEXT"_s }, { u"row_id"_s, u"TEXT"_s },
                                          { u"field"_s, u"TEXT"_s }, { u"time"_s, u"INTEGER"_s },
                                          { u"origin"_s, u"INTEGER"_s } });
                        expected.insert(u"change_log"_s,
                                        { { u"origin"_s, u"INTEGER"_s }, { u"seq"_s, u"INTEGER"_s },
                                          { u"time"_s, u"INTEGER"_s }, { u"entity"_s, u"TEXT"_s },
                                          { u"row_id"_s, u"TEXT"_s }, { u"data"_s, u"TEXT"_s } });
                        expected.insert(u"origin"_s,
                                        { { u"num"_s, u"INTEGER"_s }, { u"id"_s, u"TEXT"_s } });
                        expected.insert(u"device"_s,
                                        { { u"id"_s, u"TEXT"_s }, { u"name"_s, u"TEXT"_s },
                                          { u"platform"_s, u"TEXT"_s }, { u"last_seen"_s, u"TEXT"_s },
                                          { u"paired"_s, u"INTEGER"_s }, { u"secret"_s, u"TEXT"_s } });
                        for (const EntityDef &entity : Schema::entities()) {
                            QHash<QString, QString> columns { { u"id"_s, u"TEXT"_s },
                                                             { u"deleted"_s, u"INTEGER"_s } };
                            for (const FieldDef &field : entity.fields)
                                columns.insert(field.name, field.type);
                            expected.insert(entity.name, columns);
                        }
                        for (auto it = expected.cbegin(); it != expected.cend() && *reason == V8MigrationArchive::Reason::None;
                             ++it) {
                            QHash<QString, QString> actual;
                            QSqlQuery columns(db);
                            if (!columns.exec(u"PRAGMA table_info(%1)"_s.arg(quoted(it.key())))) {
                                *error = columns.lastError().text();
                                *reason = V8MigrationArchive::Reason::SchemaMismatch;
                                break;
                            }
                            while (columns.next())
                                actual.insert(columns.value(1).toString(),
                                              columns.value(2).toString().toUpper());
                            if (actual.size() != it.value().size()) {
                                *error = u"The restored table %1 has an unexpected layout."_s.arg(it.key());
                                *reason = V8MigrationArchive::Reason::SchemaMismatch;
                                break;
                            }
                            for (auto column = it.value().cbegin(); column != it.value().cend(); ++column) {
                                if (actual.value(column.key()).compare(column.value(),
                                                                       Qt::CaseInsensitive)
                                    != 0) {
                                    *error = u"The restored table %1 has a wrong column type."_s.arg(it.key());
                                    *reason = V8MigrationArchive::Reason::SchemaMismatch;
                                    break;
                                }
                            }
                        }
                    }

                    if (reason && *reason == V8MigrationArchive::Reason::None) {
                        bool metaOk = false;
                        if (metaValue(db, u"schema_version"_s, &metaOk) != u"8"_s || !metaOk) {
                            *error = u"The restored database does not report schema 8."_s;
                            *reason = V8MigrationArchive::Reason::SchemaMismatch;
                        } else {
                            const QString device = metaValue(db, u"device_id"_s, &metaOk);
                            if (!metaOk || device != header.deviceId) {
                                *error = u"The restored database lost its original device id."_s;
                                *reason = V8MigrationArchive::Reason::SchemaMismatch;
                            }
                        }
                    }
                    if (reason && *reason == V8MigrationArchive::Reason::None) {
                        QSqlQuery v9(db);
                        if (!v9.exec(u"SELECT COUNT(*) FROM meta WHERE key LIKE 'v9_%'"_s) || !v9.next()) {
                            *error = u"The restored database metadata could not be read."_s;
                            *reason = V8MigrationArchive::Reason::IntegrityCheckFailed;
                        } else if (v9.value(0).toInt() != 0) {
                            *error = u"The restored database contains V9 activation metadata."_s;
                            *reason = V8MigrationArchive::Reason::SchemaMismatch;
                        }
                    }
                    if (reason && *reason == V8MigrationArchive::Reason::None) {
                        for (const QString &table : std::as_const(required)) {
                            QSqlQuery q(db);
                            if (!q.exec(u"SELECT COUNT(*) FROM %1"_s.arg(quoted(table))) || !q.next()) {
                                *error = u"The restored table %1 cannot be read."_s.arg(table);
                                *reason = V8MigrationArchive::Reason::SchemaMismatch;
                                break;
                            }
                        }
                    }
                    if (reason && *reason == V8MigrationArchive::Reason::None)
                        ok = true;
                }
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(connection);
    return ok;
}

} // namespace

qint64 V8MigrationArchive::s_writeLimit = -1;
std::function<void(const QString &)> V8MigrationArchive::s_restoreOpenedHook;

void V8MigrationArchive::removeRestoreTargetFile(const QString &path)
{
    QFile::remove(path);
}

bool V8MigrationArchive::writeExact(QFile &file, const QByteArray &data, QString *error, Reason *reason)
{
    if (s_writeLimit >= 0 && file.pos() + data.size() > s_writeLimit) {
        *error = u"The archive write limit was reached while writing."_s;
        *reason = Reason::WriteFailed;
        return false;
    }
    if (file.write(data) != data.size()) {
        *error = file.errorString();
        *reason = Reason::WriteFailed;
        return false;
    }
    return true;
}

QByteArray V8MigrationArchive::outerPrefix(const QByteArray &sealedHeader)
{
    QByteArray prefix;
    QDataStream stream(&prefix, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream.writeRawData(kOuterMagic.constData(), kOuterMagic.size());
    stream << quint8(kOuterVersion) << quint8(kHeaderVersion) << quint16(0)
           << quint32(sealedHeader.size());
    return prefix;
}

QByteArray V8MigrationArchive::headerAssociatedData(const QByteArray &prefix)
{
    QByteArray ad = kHeaderContext;
    ad += prefix;
    return ad;
}

QByteArray V8MigrationArchive::blockHash(const QByteArray &plainHeader)
{
    return QCryptographicHash::hash(plainHeader, QCryptographicHash::Sha256);
}

QByteArray V8MigrationArchive::blockAssociatedData(const QByteArray &archiveId, const QByteArray &headerHash,
                                                   quint32 index, quint32 plainLength, quint64 originalLength)
{
    QByteArray ad = kBlockContext;
    ad += archiveId;
    ad += headerHash;
    QDataStream stream(&ad, QIODevice::Append);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << index << plainLength << originalLength;
    return ad;
}

bool V8MigrationArchive::encodeHeader(const Header &header, QByteArray *plain, QString *error)
{
    plain->clear();
    if (header.archiveId.size() != ArchiveIdSize) {
        *error = u"The archive id must be 16 bytes."_s;
        return false;
    }
    if (header.sha256.size() != 32) {
        *error = u"The archive checksum must be 32 bytes."_s;
        return false;
    }
    if (!header.createdUtc.isValid()) {
        *error = u"The archive creation time is invalid."_s;
        return false;
    }
    if (header.schemaVersion < 0 || header.schemaVersion > 255 || header.syncFormat < 0
        || header.syncFormat > 255) {
        *error = u"The archive schema or sync format does not fit the header."_s;
        return false;
    }
    const QByteArray device = header.deviceId.toUtf8();
    if (device.isEmpty() || device.size() > kMaxDeviceIdBytes
        || QString::fromUtf8(device) != header.deviceId || header.deviceId != header.deviceId.trimmed()) {
        *error = u"The original device id is invalid."_s;
        return false;
    }
    const qint64 created = header.createdUtc.toUTC().toMSecsSinceEpoch();
    if (created <= 0) {
        *error = u"The archive creation time is invalid."_s;
        return false;
    }

    QDataStream stream(plain, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream.writeRawData(kHeaderMagic.constData(), kHeaderMagic.size());
    stream << quint8(kHeaderVersion) << quint8(header.schemaVersion) << quint8(header.syncFormat)
           << quint8(kHeaderReserved);
    stream.writeRawData(header.archiveId.constData(), header.archiveId.size());
    stream << qint64(created) << quint32(header.blockSize) << quint32(header.blockCount)
           << quint64(header.originalLength);
    stream.writeRawData(header.sha256.constData(), header.sha256.size());
    stream << quint16(device.size());
    stream.writeRawData(device.constData(), device.size());
    if (stream.status() != QDataStream::Ok) {
        *error = u"The archive header could not be serialized."_s;
        plain->clear();
        return false;
    }
    if (plain->size() > MaxHeaderBytes) {
        *error = u"The archive header is too large."_s;
        plain->clear();
        return false;
    }
    return true;
}

bool V8MigrationArchive::expectedArchiveLength(const Header &header, qint64 plainHeaderSize,
                                               quint64 *length, QString *error, Reason *reason)
{
    if (header.blockSize != quint32(BlockSize) || header.blockSize == 0) {
        *error = u"The archive block size is not supported."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    if (header.originalLength == 0) {
        *error = u"The archive has no original data."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    if (header.originalLength > quint64(MaxArchiveBytes)) {
        *error = u"The archive would exceed the supported size."_s;
        *reason = Reason::ArchiveTooLarge;
        return false;
    }
    const quint64 blocks = (header.originalLength + quint64(BlockSize) - 1) / quint64(BlockSize);
    if (blocks == 0 || blocks > std::numeric_limits<quint32>::max()
        || header.blockCount != blocks) {
        *error = u"The archive block count is inconsistent."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    if (plainHeaderSize <= 0 || plainHeaderSize > MaxHeaderBytes) {
        *error = u"The archive header size is invalid."_s;
        *reason = Reason::HeaderTooLarge;
        return false;
    }
    const quint64 total = quint64(kOuterPrefixSize) + quint64(plainHeaderSize) + quint64(kSealedOverhead)
                          + header.originalLength + blocks * quint64(kSealedOverhead);
    if (total > quint64(MaxArchiveBytes)) {
        *error = u"The archive would exceed the supported size."_s;
        *reason = Reason::ArchiveTooLarge;
        return false;
    }
    *length = total;
    return true;
}

bool V8MigrationArchive::decodeHeader(const QByteArray &plain, Header *header, QString *error, Reason *reason)
{
    if (plain.size() < kHeaderOverhead || plain.size() > MaxHeaderBytes) {
        *error = u"The archive header length is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    QBuffer buffer;
    buffer.setData(plain);
    if (!buffer.open(QIODevice::ReadOnly)) {
        *error = u"The archive header could not be read."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    QByteArray magic(kHeaderMagic.size(), Qt::Uninitialized);
    if (stream.readRawData(magic.data(), magic.size()) != magic.size() || magic != kHeaderMagic) {
        *error = u"The archive header magic is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    quint8 version = 0;
    quint8 schema = 0;
    quint8 sync = 0;
    quint8 reserved = 0;
    stream >> version >> schema >> sync >> reserved;
    if (stream.status() != QDataStream::Ok || version != kHeaderVersion || reserved != 0) {
        *error = u"The archive header version is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    if (schema != kV8SchemaVersion) {
        *error = u"The archive was not written from schema 8."_s;
        *reason = Reason::WrongSchemaVersion;
        return false;
    }
    if (sync != kV8SyncFormat) {
        *error = u"The archive sync format is not 2."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }

    Header out;
    out.archiveId.resize(ArchiveIdSize);
    if (stream.readRawData(out.archiveId.data(), out.archiveId.size()) != out.archiveId.size()) {
        *error = u"The archive header has no archive id."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    qint64 created = 0;
    quint32 blockSize = 0;
    quint32 blockCount = 0;
    quint64 originalLength = 0;
    stream >> created >> blockSize >> blockCount >> originalLength;
    out.sha256.resize(32);
    if (stream.status() != QDataStream::Ok
        || stream.readRawData(out.sha256.data(), out.sha256.size()) != out.sha256.size()) {
        *error = u"The archive header is incomplete."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    quint16 deviceLength = 0;
    stream >> deviceLength;
    if (stream.status() != QDataStream::Ok || deviceLength == 0 || deviceLength > kMaxDeviceIdBytes
        || plain.size() != kHeaderOverhead + int(deviceLength)) {
        *error = u"The archive header device id length is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    QByteArray device(deviceLength, Qt::Uninitialized);
    if (stream.readRawData(device.data(), device.size()) != device.size() || !stream.atEnd()) {
        *error = u"The archive header device id is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    out.deviceId = QString::fromUtf8(device);
    if (out.deviceId.isEmpty() || out.deviceId.toUtf8() != device
        || out.deviceId != out.deviceId.trimmed()) {
        *error = u"The archive header device id is not valid UTF-8."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    if (created <= 0) {
        *error = u"The archive creation time is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    out.createdUtc = QDateTime::fromMSecsSinceEpoch(created, QTimeZone::UTC);
    if (!out.createdUtc.isValid()) {
        *error = u"The archive creation time is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    out.schemaVersion = schema;
    out.syncFormat = sync;
    out.blockSize = blockSize;
    out.blockCount = blockCount;
    out.originalLength = originalLength;

    quint64 expected = 0;
    if (!expectedArchiveLength(out, plain.size(), &expected, error, reason))
        return false;
    *header = out;
    return true;
}

bool V8MigrationArchive::readArchiveHeader(QFile &archive, const QByteArray &key, Header *header,
                                           QByteArray *plainHeader, QString *error, Reason *reason)
{
    if (!archive.isOpen() || !archive.isReadable()) {
        *error = u"The archive could not be opened for reading."_s;
        *reason = Reason::ReadFailed;
        return false;
    }
    const qint64 size = archive.size();
    if (size > MaxArchiveBytes) {
        *error = u"The archive exceeds the supported size."_s;
        *reason = Reason::ArchiveTooLarge;
        return false;
    }
    QByteArray prefix;
    if (!readExact(archive, &prefix, kOuterPrefixSize, error, reason))
        return false;
    QDataStream stream(prefix);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    QByteArray magic(kOuterMagic.size(), Qt::Uninitialized);
    if (stream.readRawData(magic.data(), magic.size()) != magic.size() || magic != kOuterMagic) {
        *error = u"The archive magic is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    quint8 version = 0;
    quint8 headerVersion = 0;
    quint16 reserved = 0;
    quint32 sealedLength = 0;
    stream >> version >> headerVersion >> reserved >> sealedLength;
    if (stream.status() != QDataStream::Ok || reserved != 0) {
        *error = u"The archive prefix is invalid."_s;
        *reason = Reason::HeaderInvalid;
        return false;
    }
    if (headerVersion != kHeaderVersion) {
        *error = u"The archive header version is invalid."_s;
        *reason = Reason::UnsupportedVersion;
        return false;
    }
    if (version != kOuterVersion) {
        *error = u"The archive format version is not supported."_s;
        *reason = Reason::UnsupportedVersion;
        return false;
    }
    if (sealedLength < quint32(kSealedOverhead) || sealedLength > quint32(MaxHeaderBytes + kSealedOverhead)) {
        *error = u"The sealed archive header length is invalid."_s;
        *reason = sealedLength > quint32(MaxHeaderBytes + kSealedOverhead) ? Reason::HeaderTooLarge
                                                                           : Reason::HeaderInvalid;
        return false;
    }
    if (size < qint64(kOuterPrefixSize) + qint64(sealedLength)) {
        *error = u"The archive ends inside the header."_s;
        *reason = Reason::Truncated;
        return false;
    }
    QByteArray sealed;
    if (!readExact(archive, &sealed, int(sealedLength), error, reason))
        return false;
    const std::optional<QByteArray> plain = Crypto::open(key, sealed, headerAssociatedData(prefix));
    if (!plain) {
        *error = u"The archive header could not be authenticated."_s;
        *reason = Reason::AuthenticationFailed;
        return false;
    }
    if (plain->size() > MaxHeaderBytes) {
        *error = u"The archive header exceeds the supported size."_s;
        *reason = Reason::HeaderTooLarge;
        return false;
    }
    if (!decodeHeader(*plain, header, error, reason))
        return false;
    *plainHeader = *plain;
    return true;
}

QString V8MigrationArchive::fileName(const QDateTime &createdUtc, const QByteArray &archiveId)
{
    if (!createdUtc.isValid() || archiveId.size() != ArchiveIdSize)
        return {};
    const QString stamp = createdUtc.toUTC().toString(u"yyyyMMdd'T'HHmmss'Z'"_s);
    return u"v8m-%1-%2.qv8a"_s.arg(stamp, QString::fromLatin1(archiveId.toHex()));
}

V8MigrationArchive::Result V8MigrationArchive::create(Database &database, const QString &directory,
                                                      const QByteArray &key, const CreateOptions &options)
{
    if (key.size() != KeySize)
        return failure(Reason::InvalidKey, u"The archive key must be 32 bytes."_s);
    if (!database.isOpen())
        return failure(Reason::DatabaseNotOpen, u"The V8 database is not open."_s);
    if (database.schemaVersion() != kV8SchemaVersion)
        return failure(Reason::WrongSchemaVersion, u"Only a schema 8 database can be archived."_s);
    {
        QSqlQuery v9(database.connection());
        if (!v9.exec(u"SELECT COUNT(*) FROM meta WHERE key LIKE 'v9_%'"_s) || !v9.next())
            return failure(Reason::BackupFailed, u"The database metadata could not be inspected."_s);
        if (v9.value(0).toInt() != 0)
            return failure(Reason::WrongSchemaVersion,
                           u"The database contains V9 activation metadata."_s);
    }
    if (directory.isEmpty() || !QFileInfo(directory).isDir())
        return failure(Reason::InvalidArgument, u"The archive directory does not exist."_s);

    Header header;
    header.archiveId = options.archiveId.isEmpty() ? Crypto::randomBytes(ArchiveIdSize) : options.archiveId;
    if (header.archiveId.size() != ArchiveIdSize)
        return failure(Reason::InvalidArchiveId, u"The archive id must be 16 bytes."_s);
    header.createdUtc = options.createdUtc.isValid() ? options.createdUtc.toUTC()
                                                     : QDateTime::currentDateTimeUtc();
    if (!header.createdUtc.isValid())
        return failure(Reason::InvalidCreatedAt, u"The archive creation time is invalid."_s);
    header.schemaVersion = kV8SchemaVersion;
    header.syncFormat = kV8SyncFormat;
    header.blockSize = quint32(BlockSize);
    header.deviceId = database.deviceId();
    if (header.deviceId.isEmpty())
        return failure(Reason::InvalidArgument, u"The database has no device id."_s);

    const QString path = QDir(directory).filePath(fileName(header.createdUtc, header.archiveId));
    if (path.isEmpty())
        return failure(Reason::InvalidArgument, u"The archive file name could not be built."_s);

    QString privateRoot = options.privateDirectory;
    if (privateRoot.isEmpty())
        privateRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (privateRoot.isEmpty())
        return failure(Reason::TempDirectoryFailed, u"No private app data directory is available."_s);
    if (!QFileInfo(privateRoot).isDir() && !QDir().mkpath(privateRoot))
        return failure(Reason::TempDirectoryFailed, u"The private app data directory could not be created."_s);
    QTemporaryDir temporary(QDir(privateRoot).filePath(u"qupil-v8m-XXXXXX"_s));
    if (!temporary.isValid())
        return failure(Reason::TempDirectoryFailed, u"A private temporary directory could not be created."_s);
    QFile::setPermissions(temporary.path(), QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                                | QFileDevice::ExeOwner);
    if (!hasOnlyOwnerPermissions(temporary.path()))
        return failure(Reason::TempDirectoryFailed,
                       u"The private temporary directory has unsafe permissions."_s);
    const QString snapshot = temporary.filePath(u"snapshot.db"_s);
    if (QFileInfo::exists(snapshot))
        return failure(Reason::TempDirectoryFailed, u"The temporary snapshot path is not free."_s);

    QString error;
    if (!database.backupTo(snapshot, &error))
        return failure(Reason::BackupFailed, error);
    QFile::setPermissions(snapshot, QFileDevice::ReadOwner | QFileDevice::WriteOwner);

    Reason reason = Reason::None;
    if (!hashFile(snapshot, &header.sha256, &header.originalLength, &error, &reason))
        return failure(reason, error);
    if (header.originalLength == 0)
        return failure(Reason::BackupFailed, u"The database snapshot is empty."_s);
    if (header.originalLength > quint64(MaxArchiveBytes))
        return failure(Reason::ArchiveTooLarge, u"The database snapshot exceeds the supported size."_s);
    header.blockCount = quint32((header.originalLength + quint64(BlockSize) - 1) / quint64(BlockSize));

    QByteArray plainHeader;
    if (!encodeHeader(header, &plainHeader, &error))
        return failure(Reason::HeaderInvalid, error);
    quint64 expectedLength = 0;
    if (!expectedArchiveLength(header, plainHeader.size(), &expectedLength, &error, &reason))
        return failure(reason, error);

    const QByteArray placeholder(plainHeader.size() + kSealedOverhead, '\0');
    const QByteArray placeholderPrefix = outerPrefix(placeholder);
    const QByteArray sealedHeader = Crypto::seal(key, plainHeader,
                                                 headerAssociatedData(placeholderPrefix));
    if (sealedHeader.size() != placeholder.size())
        return failure(Reason::HeaderInvalid, u"The sealed archive header has an invalid length."_s);
    const QByteArray prefix = outerPrefix(sealedHeader);

    QFile archive(path);
    if (!archive.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        if (QFileInfo::exists(path))
            return failure(Reason::ArchiveExists, u"An archive with this name already exists."_s);
        return failure(Reason::WriteFailed, archive.errorString());
    }
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);

    auto abortCreated = [&](Reason abortReason, const QString &abortError) {
        archive.close();
        QFile::remove(path);
        if (QFileInfo::exists(path))
            return failure(Reason::CleanupFailed,
                           abortError + u" The incomplete archive could not be removed."_s);
        return failure(abortReason, abortError);
    };

    if (!writeExact(archive, prefix, &error, &reason)
        || !writeExact(archive, sealedHeader, &error, &reason))
        return abortCreated(reason, error);

    QFile snapshotFile(snapshot);
    if (!snapshotFile.open(QIODevice::ReadOnly))
        return abortCreated(Reason::ReadFailed, snapshotFile.errorString());

    QCryptographicHash hash(QCryptographicHash::Sha256);
    quint64 written = 0;
    const QByteArray headerHash = blockHash(plainHeader);
    Crypto::wipe(plainHeader);
    for (quint32 index = 0; index < header.blockCount; ++index) {
        const quint64 remaining = header.originalLength - written;
        const int plainLength = int(std::min<quint64>(quint64(BlockSize), remaining));
        QByteArray plain;
        if (!readExact(snapshotFile, &plain, plainLength, &error, &reason))
            return abortCreated(reason, error);
        hash.addData(plain);
        written += quint64(plain.size());
        const int sealedPlainSize = plain.size();
        const QByteArray ad = blockAssociatedData(header.archiveId, headerHash, index,
                                                  quint32(sealedPlainSize), header.originalLength);
        const QByteArray sealed = Crypto::seal(key, plain, ad);
        Crypto::wipe(plain);
        if (sealed.size() != sealedPlainSize + kSealedOverhead)
            return abortCreated(Reason::HeaderInvalid, u"A sealed archive block has an invalid length."_s);
        if (!writeExact(archive, sealed, &error, &reason))
            return abortCreated(reason, error);
    }
    snapshotFile.close();
    if (written != header.originalLength || hash.result() != header.sha256)
        return abortCreated(Reason::ChecksumMismatch, u"The source snapshot changed while archiving."_s);
    if (!archive.flush())
        return abortCreated(Reason::WriteFailed, archive.errorString());
    archive.close();

    // The source snapshot is no longer needed. Remove it before the restore proof.
    QFile::remove(snapshot);
    for (const char *suffix : { "-wal", "-shm", "-journal" })
        QFile::remove(snapshot + QLatin1StringView(suffix));
    if (QFileInfo::exists(snapshot))
        return abortCreated(Reason::CleanupFailed, u"The temporary plaintext copy could not be removed."_s);

    // A checksum alone does not prove restorability. Restore into the private
    // work directory and run the complete read-only SQLite checks before this
    // archive is reported as successful.
    const QString proofPath = temporary.filePath(u"restore-proof.db"_s);
    Result checked = restore(path, key, proofPath);
    if (!checked.ok) {
        QFile::remove(proofPath);
        for (const char *suffix : { "-wal", "-shm", "-journal" })
            QFile::remove(proofPath + QLatin1StringView(suffix));
        QFile::remove(path);
        return failure(checked.reason, checked.error);
    }
    if (checked.header.archiveId != header.archiveId
        || checked.header.deviceId != header.deviceId
        || checked.header.originalLength != header.originalLength
        || checked.header.sha256 != header.sha256) {
        QFile::remove(proofPath);
        for (const char *suffix : { "-wal", "-shm", "-journal" })
            QFile::remove(proofPath + QLatin1StringView(suffix));
        QFile::remove(path);
        return failure(Reason::ChecksumMismatch, u"The new archive did not verify with the expected header."_s);
    }
    QFile::remove(proofPath);
    for (const char *suffix : { "-wal", "-shm", "-journal" })
        QFile::remove(proofPath + QLatin1StringView(suffix));
    if (QFileInfo::exists(proofPath) || anySidecarExists(proofPath)) {
        QFile::remove(path);
        return failure(Reason::CleanupFailed, u"The temporary restore proof could not be removed."_s);
    }
    if (!temporary.remove() && QFileInfo::exists(temporary.path())) {
        QFile::remove(path);
        return failure(Reason::CleanupFailed, u"The private work directory could not be removed."_s);
    }
    if (QFileInfo(path).size() != checked.archiveLength) {
        QFile::remove(path);
        return failure(Reason::ChecksumMismatch, u"The new archive changed after verification."_s);
    }
    checked.archivePath = path;
    checked.restoredPath.clear();
    checked.archiveVerified = true;
    checked.restoreVerified = true;
    return checked;
}

V8MigrationArchive::Result V8MigrationArchive::verify(const QString &archivePath, const QByteArray &key)
{
    if (key.size() != KeySize)
        return failure(Reason::InvalidKey, u"The archive key must be 32 bytes."_s);
    if (archivePath.isEmpty() || !QFileInfo(archivePath).isFile())
        return failure(Reason::InvalidArgument, u"The archive file does not exist."_s);
    QFile archive(archivePath);
    if (!archive.open(QIODevice::ReadOnly))
        return failure(Reason::ReadFailed, archive.errorString());

    const qint64 actualLength = archive.size();
    if (actualLength > MaxArchiveBytes)
        return failure(Reason::ArchiveTooLarge, u"The archive exceeds the supported size."_s);

    Header header;
    QByteArray plainHeader;
    QString error;
    Reason reason = Reason::None;
    if (!readArchiveHeader(archive, key, &header, &plainHeader, &error, &reason))
        return failure(reason, error);

    quint64 expectedLength = 0;
    if (!expectedArchiveLength(header, plainHeader.size(), &expectedLength, &error, &reason))
        return failure(reason, error);
    if (quint64(actualLength) < expectedLength)
        return failure(Reason::Truncated, u"The archive is shorter than its header announces."_s);
    if (quint64(actualLength) > expectedLength)
        return failure(Reason::TrailingData, u"The archive contains data after its last block."_s);

    const QByteArray headerHash = blockHash(plainHeader);
    Crypto::wipe(plainHeader);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    quint64 total = 0;
    for (quint32 index = 0; index < header.blockCount; ++index) {
        const quint64 remaining = header.originalLength - total;
        const int plainLength = int(std::min<quint64>(quint64(BlockSize), remaining));
        QByteArray sealed;
        if (!readExact(archive, &sealed, plainLength + kSealedOverhead, &error, &reason))
            return failure(reason, error);
        const QByteArray ad = blockAssociatedData(header.archiveId, headerHash, index,
                                                  quint32(plainLength), header.originalLength);
        std::optional<QByteArray> plain = Crypto::open(key, sealed, ad);
        if (!plain || plain->size() != plainLength)
            return failure(Reason::BlockAuthenticationFailed,
                           u"An archive block could not be authenticated."_s);
        if (index == 0 && (plain->size() < kSqliteMagic.size() || !plain->startsWith(kSqliteMagic)))
            return failure(Reason::NotSqlite, u"The archive does not contain an SQLite database."_s);
        hash.addData(*plain);
        total += quint64(plain->size());
        Crypto::wipe(*plain);
    }
    if (total != header.originalLength)
        return failure(Reason::Truncated, u"The archive contains too few plain bytes."_s);
    if (archive.pos() != qint64(expectedLength) || archive.size() != qint64(expectedLength)
        || !archive.atEnd())
        return failure(Reason::TrailingData, u"The archive changed while it was being verified."_s);
    if (hash.result() != header.sha256)
        return failure(Reason::ChecksumMismatch, u"The archive checksum does not match its header."_s);

    Result result;
    result.ok = true;
    result.archivePath = archivePath;
    result.archiveLength = actualLength;
    result.header = header;
    result.archiveVerified = true;
    result.restoreVerified = false;
    return result;
}

bool V8MigrationArchive::matchesSnapshot(const QString &path, const Header &header, QString *error)
{
    if (path.isEmpty() || header.sha256.size() != 32 || header.originalLength == 0) {
        if (error)
            *error = u"The restore copy or archive header is incomplete."_s;
        return false;
    }
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile() || info.isSymLink()
        || quint64(info.size()) != header.originalLength) {
        if (error)
            *error = u"The restore copy is missing, not a regular file or has the wrong length."_s;
        return false;
    }
    QByteArray sha256;
    quint64 size = 0;
    QString hashError;
    Reason reason = Reason::None;
    if (!hashFile(path, &sha256, &size, &hashError, &reason)) {
        if (error)
            *error = hashError;
        return false;
    }
    if (size != header.originalLength || sha256 != header.sha256) {
        if (error)
            *error = u"The restore copy does not match the archived snapshot hash."_s;
        return false;
    }
    return true;
}

V8MigrationArchive::Result V8MigrationArchive::restore(const QString &archivePath, const QByteArray &key,
                                                       const QString &targetPath)
{
    if (key.size() != KeySize)
        return failure(Reason::InvalidKey, u"The archive key must be 32 bytes."_s);
    if (archivePath.isEmpty() || !QFileInfo(archivePath).isFile())
        return failure(Reason::InvalidArgument, u"The archive file does not exist."_s);
    if (targetPath.isEmpty())
        return failure(Reason::InvalidArgument, u"The restore target is empty."_s);
    if (QFileInfo::exists(targetPath) || anySidecarExists(targetPath))
        return failure(Reason::TargetExists, u"The restore target already exists."_s);
    if (!QFileInfo(QFileInfo(targetPath).absolutePath()).isDir())
        return failure(Reason::InvalidArgument, u"The restore target directory does not exist."_s);

    QFile archive(archivePath);
    if (!archive.open(QIODevice::ReadOnly))
        return failure(Reason::ReadFailed, archive.errorString());
    const qint64 archiveLength = archive.size();
    if (archiveLength > MaxArchiveBytes)
        return failure(Reason::ArchiveTooLarge, u"The archive exceeds the supported size."_s);

    Header header;
    QByteArray plainHeader;
    QString error;
    Reason reason = Reason::None;
    if (!readArchiveHeader(archive, key, &header, &plainHeader, &error, &reason))
        return failure(reason, error);
    quint64 expectedLength = 0;
    if (!expectedArchiveLength(header, plainHeader.size(), &expectedLength, &error, &reason))
        return failure(reason, error);
    if (quint64(archiveLength) < expectedLength)
        return failure(Reason::Truncated, u"The archive is shorter than its header announces."_s);
    if (quint64(archiveLength) > expectedLength)
        return failure(Reason::TrailingData, u"The archive contains data after its last block."_s);
    if (QFileInfo::exists(targetPath) || anySidecarExists(targetPath))
        return failure(Reason::TargetExists, u"The restore target already exists."_s);

    QFile target(targetPath);
    if (!target.open(QIODevice::WriteOnly | QIODevice::NewOnly,
                     QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
        if (QFileInfo::exists(targetPath) || anySidecarExists(targetPath))
            return failure(Reason::TargetExists, u"The restore target already exists."_s);
        return failure(Reason::WriteFailed, target.errorString());
    }
    if (!hasOnlyOwnerPermissions(targetPath)) {
        target.close();
        removeRestoreTargetFile(targetPath);
        return failure(Reason::CleanupFailed,
                       u"The restore target was not created with private permissions."_s);
    }
    if (s_restoreOpenedHook)
        s_restoreOpenedHook(targetPath);
    if (anySidecarExists(targetPath)) {
        target.close();
        removeRestoreTargetFile(targetPath);
        return failure(Reason::CleanupFailed,
                       u"A SQLite sidecar for the restore target appeared; it was left untouched."_s);
    }
    auto abortRestore = [&](Reason abortReason, const QString &abortError) {
        target.close();
        removeRestoreTargetFile(targetPath);
        if (QFileInfo::exists(targetPath))
            return failure(Reason::CleanupFailed,
                           abortError + u" The incomplete target could not be removed."_s);
        if (anySidecarExists(targetPath))
            return failure(Reason::CleanupFailed,
                           abortError + u" SQLite sidecars were left untouched."_s);
        return failure(abortReason, abortError);
    };

    const QByteArray headerHash = blockHash(plainHeader);
    Crypto::wipe(plainHeader);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    quint64 total = 0;
    for (quint32 index = 0; index < header.blockCount; ++index) {
        const quint64 remaining = header.originalLength - total;
        const int plainLength = int(std::min<quint64>(quint64(BlockSize), remaining));
        QByteArray sealed;
        if (!readExact(archive, &sealed, plainLength + kSealedOverhead, &error, &reason))
            return abortRestore(reason, error);
        const QByteArray ad = blockAssociatedData(header.archiveId, headerHash, index,
                                                  quint32(plainLength), header.originalLength);
        std::optional<QByteArray> plain = Crypto::open(key, sealed, ad);
        if (!plain || plain->size() != plainLength)
            return abortRestore(Reason::BlockAuthenticationFailed,
                                u"An archive block could not be authenticated."_s);
        if (index == 0 && (plain->size() < kSqliteMagic.size() || !plain->startsWith(kSqliteMagic)))
            return abortRestore(Reason::NotSqlite, u"The archive does not contain an SQLite database."_s);
        hash.addData(*plain);
        total += quint64(plain->size());
        const bool writtenBlock = writeExact(target, *plain, &error, &reason);
        Crypto::wipe(*plain);
        if (!writtenBlock)
            return abortRestore(reason, error);
    }
    if (total != header.originalLength || hash.result() != header.sha256)
        return abortRestore(Reason::ChecksumMismatch, u"The restored data does not match the archive checksum."_s);
    if (archive.pos() != qint64(expectedLength) || archive.size() != qint64(expectedLength)
        || !archive.atEnd())
        return abortRestore(Reason::TrailingData, u"The archive changed while it was being restored."_s);
    if (!target.flush())
        return abortRestore(Reason::WriteFailed, target.errorString());
    target.close();

    QByteArray restoredHash;
    quint64 restoredSize = 0;
    if (!hashFile(targetPath, &restoredHash, &restoredSize, &error, &reason))
        return abortRestore(reason, error);
    if (restoredSize != header.originalLength || restoredHash != header.sha256)
        return abortRestore(Reason::ChecksumMismatch,
                            u"The restored file does not match the archive checksum."_s);

    if (!verifySqlite(targetPath, header, &error, &reason))
        return abortRestore(reason, error);

    // The read-only SQLite check must not change the restored main file.
    QByteArray afterHash;
    quint64 afterSize = 0;
    if (!hashFile(targetPath, &afterHash, &afterSize, &error, &reason))
        return abortRestore(reason, error);
    if (afterSize != restoredSize || afterHash != restoredHash)
        return abortRestore(Reason::ChecksumMismatch,
                            u"The read-only SQLite check changed the restored file."_s);
    // Sidecars may belong to another process that touched the same target during
    // the restore. Never delete them; fail closed and leave them untouched.
    if (anySidecarExists(targetPath))
        return abortRestore(Reason::CleanupFailed,
                            u"The SQLite check left sidecar files; they were not removed."_s);

    Result result;
    result.ok = true;
    result.archivePath = archivePath;
    result.restoredPath = targetPath;
    result.archiveLength = archiveLength;
    result.header = header;
    result.archiveVerified = true;
    result.restoreVerified = true;
    return result;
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
