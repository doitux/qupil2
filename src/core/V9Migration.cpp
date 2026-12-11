// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9Migration.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QSqlQuery>

#include <algorithm>

#include "Crypto.h"
#include "Database.h"
#include "LegacySyncGuard.h"
#include "Store.h"
#include "SyncCoordinator.h"
#include "V8MigrationArchive.h"
#include "V9Baseline.h"
#include "V9HistoryContextProvider.h"

using namespace Qt::StringLiterals;

namespace Qupil {

const QString V9Migration::JournalFile = u"v9-migration.json"_s;
const QString V9Migration::KeyFile = u"v8-migration.key"_s;

namespace {

struct Journal
{
    V9Migration::Stage stage = V9Migration::Stage::Prepared;
    QString livePath;
    QString archivePath;
    QString restorePath;
    QString oldDeviceId;
    QString newDeviceId;
    QString baselineHash;
    QString baselineId;
    QByteArray postFingerprint;
    V9BaselineInitializer::Options baseline;
    QString error;
};

QString journalStageName(V9Migration::Stage stage)
{
    switch (stage) {
    case V9Migration::Stage::Prepared: return u"prepared"_s;
    case V9Migration::Stage::V9Schema: return u"v9_schema"_s;
    case V9Migration::Stage::Active: return u"active"_s;
    case V9Migration::Stage::RollingBack: return u"rolling_back"_s;
    case V9Migration::Stage::RolledBack: return u"rolled_back"_s;
    case V9Migration::Stage::Failed: return u"failed"_s;
    }
    return u"unknown"_s;
}

std::optional<V9Migration::Stage> stageFromName(const QString &name)
{
    if (name == u"prepared"_s)
        return V9Migration::Stage::Prepared;
    if (name == u"v9_schema"_s)
        return V9Migration::Stage::V9Schema;
    if (name == u"active"_s)
        return V9Migration::Stage::Active;
    if (name == u"rolling_back"_s)
        return V9Migration::Stage::RollingBack;
    if (name == u"rolled_back"_s)
        return V9Migration::Stage::RolledBack;
    if (name == u"failed"_s)
        return V9Migration::Stage::Failed;
    return std::nullopt;
}

bool addBlock(QCryptographicHash &hash, const QByteArray &data)
{
    QByteArray length;
    QDataStream stream(&length, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << quint32(data.size());
    if (stream.status() != QDataStream::Ok)
        return false;
    hash.addData(length);
    hash.addData(data);
    return true;
}

QStringList sortedList(const QSet<QString> &values)
{
    QStringList list = values.values();
    std::sort(list.begin(), list.end());
    return list;
}

bool writeJournal(const QString &path, const Journal &journal, QString *error)
{
    const QJsonObject options {
        { u"groupId"_s, journal.baseline.groupId },
        { u"historyId"_s, journal.baseline.historyId },
        { u"baselineId"_s, journal.baseline.baselineId },
        { u"newDeviceId"_s, journal.baseline.newDeviceId },
        { u"activeOrigins"_s, QJsonArray::fromStringList(journal.baseline.activeOrigins) },
    };
    const QJsonObject object {
        { u"v"_s, V9Migration::JournalVersion },
        { u"stage"_s, journalStageName(journal.stage) },
        { u"live"_s, journal.livePath },
        { u"archive"_s, journal.archivePath },
        { u"restore"_s, journal.restorePath },
        { u"oldDevice"_s, journal.oldDeviceId },
        { u"newDevice"_s, journal.newDeviceId },
        { u"baselineHash"_s, journal.baselineHash },
        { u"baselineId"_s, journal.baselineId },
        { u"postFingerprint"_s, QString::fromLatin1(journal.postFingerprint.toBase64()) },
        { u"options"_s, options },
        { u"error"_s, journal.error },
        { u"updated"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
    };
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (file.write(data) != data.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

std::optional<Journal> readJournal(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.exists())
        return std::nullopt;
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return std::nullopt;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != V9Migration::JournalVersion) {
        if (error)
            *error = u"the V9 migration journal is malformed"_s;
        return std::nullopt;
    }
    const QJsonObject object = document.object();
    const auto stage = stageFromName(object.value(u"stage"_s).toString());
    if (!stage) {
        if (error)
            *error = u"the V9 migration journal has an unknown stage"_s;
        return std::nullopt;
    }
    Journal journal;
    journal.stage = *stage;
    journal.livePath = object.value(u"live"_s).toString();
    journal.archivePath = object.value(u"archive"_s).toString();
    journal.restorePath = object.value(u"restore"_s).toString();
    journal.oldDeviceId = object.value(u"oldDevice"_s).toString();
    journal.newDeviceId = object.value(u"newDevice"_s).toString();
    journal.baselineHash = object.value(u"baselineHash"_s).toString();
    journal.baselineId = object.value(u"baselineId"_s).toString();
    journal.postFingerprint = QByteArray::fromBase64(
        object.value(u"postFingerprint"_s).toString().toLatin1());
    journal.error = object.value(u"error"_s).toString();
    const QJsonObject options = object.value(u"options"_s).toObject();
    journal.baseline.groupId = options.value(u"groupId"_s).toString();
    journal.baseline.historyId = options.value(u"historyId"_s).toString();
    journal.baseline.baselineId = options.value(u"baselineId"_s).toString();
    journal.baseline.newDeviceId = options.value(u"newDeviceId"_s).toString();
    for (const QJsonValue &value : options.value(u"activeOrigins"_s).toArray())
        if (value.isString())
            journal.baseline.activeOrigins << value.toString();
    if (journal.livePath.isEmpty()) {
        if (error)
            *error = u"the V9 migration journal has no live database path"_s;
        return std::nullopt;
    }
    return journal;
}

V9Migration::Result failure(V9Migration::Reason reason, const QString &error)
{
    V9Migration::Result result;
    result.reason = reason;
    result.error = error;
    return result;
}

bool removeSidecars(const QString &livePath, QString *error)
{
    for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
        const QString path = livePath + suffix;
        if (QFileInfo::exists(path) && !QFile::remove(path)) {
            if (error)
                *error = u"could not remove %1"_s.arg(path);
            return false;
        }
    }
    return true;
}

V9Migration::Result restoreFromArchive(const Journal &journal, const QByteArray &key,
                                       const QString &journalFile, bool removeJournalOnSuccess)
{
    const QString restorePath =
        journal.restorePath.isEmpty() ? journal.livePath + u".v9-rollback"_s : journal.restorePath;
    Journal rolling = journal;
    rolling.stage = V9Migration::Stage::RollingBack;
    rolling.restorePath = restorePath;
    QString error;
    if (!writeJournal(journalFile, rolling, &error))
        return failure(V9Migration::Reason::JournalFailed, error);

    if (QFileInfo::exists(restorePath) && !QFile::remove(restorePath))
        return failure(V9Migration::Reason::RollbackFailed, u"the old rollback target exists"_s);

    const V8MigrationArchive::Result restored =
        V8MigrationArchive::restore(journal.archivePath, key, restorePath);
    if (!restored.ok || !restored.restoreVerified)
        return failure(V9Migration::Reason::RollbackFailed,
                       restored.error.isEmpty() ? u"the V8 archive could not be restored"_s : restored.error);

    if (!removeSidecars(journal.livePath, &error))
        return failure(V9Migration::Reason::RollbackFailed, error);
    if (QFileInfo::exists(journal.livePath) && !QFile::remove(journal.livePath))
        return failure(V9Migration::Reason::RollbackFailed, u"the live database could not be replaced"_s);
    if (!QFile::rename(restorePath, journal.livePath))
        return failure(V9Migration::Reason::RollbackFailed, u"the restored database could not be moved into place"_s);

    Database check;
    if (!check.open(journal.livePath, &error))
        return failure(V9Migration::Reason::RollbackFailed, error);
    if (check.schemaVersion() != 8 || check.deviceId().isEmpty())
        return failure(V9Migration::Reason::RollbackFailed, u"the restored database is not a valid V8 database"_s);
    check.close();

    Journal rolled = rolling;
    rolled.stage = V9Migration::Stage::RolledBack;
    rolled.restorePath.clear();
    if (removeJournalOnSuccess)
        QFile::remove(journalFile);
    else
        writeJournal(journalFile, rolled, nullptr);

    V9Migration::Result result;
    result.ok = true;
    result.reason = V9Migration::Reason::None;
    result.archivePath = journal.archivePath;
    result.journalPath = journalFile;
    result.oldDeviceId = journal.oldDeviceId;
    return result;
}

} // namespace

QString V9Migration::journalPath(const QString &dataDirectory)
{
    return QDir(dataDirectory).filePath(JournalFile);
}

QString V9Migration::keyPath(const QString &dataDirectory)
{
    return QDir(dataDirectory).filePath(KeyFile);
}

QString V9Migration::stageName(Stage stage)
{
    return journalStageName(stage);
}

QByteArray V9Migration::loadOrCreateArchiveKey(const QString &dataDirectory, QString *error)
{
    if (!QDir().mkpath(dataDirectory)) {
        if (error)
            *error = u"the migration directory could not be created"_s;
        return {};
    }
    const QString path = keyPath(dataDirectory);
    QFile existing(path);
    if (existing.exists()) {
        if (!existing.open(QIODevice::ReadOnly) || existing.size() != KeySize) {
            if (error)
                *error = u"the local migration key is damaged"_s;
            return {};
        }
        return existing.readAll();
    }
    const QByteArray key = Crypto::randomBytes(KeySize);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(key) != key.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return {};
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
    return key;
}

QByteArray V9Migration::loadArchiveKey(const QString &dataDirectory, QString *error)
{
    QFile file(keyPath(dataDirectory));
    if (!file.exists()) {
        if (error)
            *error = u"the local migration key is missing"_s;
        return {};
    }
    if (!file.open(QIODevice::ReadOnly) || file.size() != KeySize) {
        if (error)
            *error = u"the local migration key is damaged"_s;
        return {};
    }
    return file.readAll();
}

std::optional<QByteArray> V9Migration::fingerprint(Database &db, QString *error)
{
    if (db.schemaVersion() != 9) {
        if (error)
            *error = u"the database is not V9"_s;
        return std::nullopt;
    }
    Store store(&db);
    const auto baseline = V9Baseline::capture(store, error);
    if (!baseline)
        return std::nullopt;
    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
    if (!context.loaded) {
        if (error)
            *error = context.error;
        return std::nullopt;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!addBlock(hash, QByteArrayLiteral("qupil-v9-post-migration-v1"))
        || !addBlock(hash, db.deviceId().toUtf8())
        || !addBlock(hash, baseline->dataDigest)
        || !addBlock(hash, baseline->value.versionVectorHash)
        || !addBlock(hash, QString::number(context.context.formatVersion).toUtf8())
        || !addBlock(hash, QString::number(context.context.schemaVersion).toUtf8())
        || !addBlock(hash, context.context.groupId.toUtf8())
        || !addBlock(hash, context.context.historyId.toUtf8())
        || !addBlock(hash, context.context.baselineId.toUtf8())
        || !addBlock(hash, db.meta(V9BaselineInitializer::BaselineHashKey).toUtf8())
        || !addBlock(hash, sortedList(context.context.activeOrigins).join(u'\n').toUtf8())
        || !addBlock(hash, sortedList(context.context.closedV8Origins).join(u'\n').toUtf8())) {
        if (error)
            *error = u"the V9 migration fingerprint could not be built"_s;
        return std::nullopt;
    }
    return hash.result();
}

V9Migration::Result V9Migration::migrate(Database &db, const Options &options)
{
    if (!db.isOpen() || db.schemaVersion() != 8)
        return failure(Reason::WrongSchema, u"the database is not an open V8 database"_s);
    if (db.path().isEmpty() || options.dataDirectory.isEmpty())
        return failure(Reason::InvalidArgument, u"the database or migration directory is missing"_s);
    if (QFileInfo::exists(journalPath(options.dataDirectory)))
        return failure(Reason::JournalExists, u"an unfinished V9 migration journal exists"_s);

    const LegacySyncGuard::Result guard = LegacySyncGuard::check(db);
    if (!guard.allowed())
        return failure(Reason::ProtectedState, guard.error);
    const QString coordinatorState = db.meta(SyncCoordinator::StateKey);
    if (!coordinatorState.isEmpty() && coordinatorState != SyncCoordinator::stateName(SyncCoordinator::State::Idle))
        return failure(Reason::ProtectedState, u"a sync or maintenance operation is still active"_s);

    QString error;
    const QByteArray key = loadOrCreateArchiveKey(options.dataDirectory, &error);
    if (key.size() != KeySize)
        return failure(Reason::KeyFailed, error);

    const QString archiveDir = QDir(options.dataDirectory).filePath(u"v9-archive"_s);
    if (!QDir().mkpath(archiveDir))
        return failure(Reason::ArchiveFailed, u"the archive directory could not be created"_s);
    V8MigrationArchive::CreateOptions archiveOptions;
    archiveOptions.privateDirectory = options.dataDirectory;
    const V8MigrationArchive::Result archive =
        V8MigrationArchive::create(db, archiveDir, key, archiveOptions);
    if (!archive.ok || !archive.archiveVerified || !archive.restoreVerified)
        return failure(Reason::ArchiveFailed,
                       archive.error.isEmpty() ? u"the V8 archive could not be verified"_s : archive.error);

    Journal journal;
    journal.stage = Stage::Prepared;
    journal.livePath = db.path();
    journal.archivePath = archive.archivePath;
    journal.oldDeviceId = db.deviceId();
    journal.baseline = options.baseline;
    const QString journalFile = journalPath(options.dataDirectory);
    if (!writeJournal(journalFile, journal, &error))
        return failure(Reason::JournalFailed, error);

    if (options.failPoint == FailPoint::AfterArchive)
        return failure(Reason::InjectedFailure, u"injected failure after archive"_s);

    db.close();
    if (!db.openInternal(db.path(), 9, true, &error))
        return failure(Reason::V9OpenFailed, error);

    journal.stage = Stage::V9Schema;
    if (!writeJournal(journalFile, journal, &error)) {
        db.close();
        return failure(Reason::JournalFailed, error);
    }
    if (options.failPoint == FailPoint::AfterV9Open)
        return failure(Reason::InjectedFailure, u"injected failure after V9 open"_s);

    // A real failure after the schema change must not leave an unmarked V9
    // database behind. Injected test failures intentionally stop here so that
    // recover() can prove the restart path.
    const auto failAfterSchema = [&](Reason reason, const QString &text) {
        db.close();
        if (options.failPoint == FailPoint::None) {
            const Result rolled = restoreFromArchive(journal, key, journalFile, true);
            if (!rolled.ok)
                return failure(Reason::RollbackFailed,
                               text + u" / rollback: "_s + rolled.error);
        }
        return failure(reason, text);
    };

    Store store(&db);
    if (store.catchUp() < 0)
        return failAfterSchema(Reason::CatchUpFailed, store.lastError());
    if (options.failPoint == FailPoint::AfterCatchUp)
        return failure(Reason::InjectedFailure, u"injected failure after catch-up"_s);

    const V9BaselineInitializer::Result init =
        V9BaselineInitializer::initialize(db, archive, options.baseline);
    if (!init.ok)
        return failAfterSchema(Reason::BaselineFailed, init.error);

    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
    if (!context.loaded || context.context.state != V9HistoryGate::State::V9Active
        || context.context.baselineId != init.baselineId)
        return failAfterSchema(Reason::VerifyFailed,
                               context.loaded ? u"the V9 context is not active after migration"_s : context.error);

    const auto postFingerprint = fingerprint(db, &error);
    if (!postFingerprint)
        return failAfterSchema(Reason::FingerprintFailed, error);

    if (options.failPoint == FailPoint::AfterInitializer)
        return failure(Reason::InjectedFailure, u"injected failure before active journal"_s);

    journal.stage = Stage::Active;
    journal.newDeviceId = init.newDeviceId;
    journal.baselineHash = init.v8BaselineHash;
    journal.baselineId = init.baselineId;
    journal.postFingerprint = *postFingerprint;
    if (!writeJournal(journalFile, journal, &error))
        return failAfterSchema(Reason::JournalFailed, error);

    Result result;
    result.ok = true;
    result.archivePath = journal.archivePath;
    result.journalPath = journalFile;
    result.oldDeviceId = journal.oldDeviceId;
    result.newDeviceId = init.newDeviceId;
    result.baselineHash = init.v8BaselineHash;
    result.baselineId = init.baselineId;
    result.archivedRows = init.archivedRows;
    result.postFingerprint = *postFingerprint;
    return result;
}

V9Migration::Result V9Migration::recover(const QString &livePath, const QString &dataDirectory, QString *error)
{
    const QString journalFile = journalPath(dataDirectory);
    const auto journal = readJournal(journalFile, error);
    if (!journal)
        return failure(Reason::NoJournal, error ? *error : u"no migration journal exists"_s);
    const QByteArray key = loadArchiveKey(dataDirectory, error);
    if (key.size() != KeySize)
        return failure(Reason::KeyFailed, error ? *error : u"the migration key is unavailable"_s);

    const int liveSchema = Database::schemaVersionOf(livePath);
    if (journal->stage == Stage::Prepared && liveSchema <= 8) {
        QFile::remove(journalFile);
        Result result;
        result.ok = true;
        result.archivePath = journal->archivePath;
        result.journalPath = journalFile;
        result.oldDeviceId = journal->oldDeviceId;
        return result;
    }
    if (journal->stage == Stage::Active) {
        Database db;
        QString openError;
        if (db.openInternal(livePath, 9, true, &openError)) {
            const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
            if (context.loaded && context.context.state == V9HistoryGate::State::V9Active
                && context.context.baselineId == journal->baselineId) {
                // Keep the active journal: it documents the migration and keeps
                // a guarded rollback available after a restart.
                Result result;
                result.ok = true;
                result.archivePath = journal->archivePath;
                result.journalPath = journalFile;
                result.oldDeviceId = journal->oldDeviceId;
                result.newDeviceId = journal->newDeviceId;
                result.postFingerprint = journal->postFingerprint;
                return result;
            }
        }
        db.close();
    } else if (journal->stage == Stage::V9Schema || liveSchema == 9) {
        Database db;
        QString openError;
        if (db.openInternal(livePath, 9, true, &openError)) {
            const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
            const V8MigrationArchive::Result proof = V8MigrationArchive::verify(journal->archivePath, key);
            if (context.loaded && context.context.state == V9HistoryGate::State::V9Active
                && proof.ok && proof.header.deviceId == journal->oldDeviceId) {
                Journal active = *journal;
                active.stage = Stage::Active;
                active.newDeviceId = db.deviceId();
                active.baselineId = context.context.baselineId;
                active.baselineHash = db.meta(V9BaselineInitializer::BaselineHashKey);
                QString fingerprintError;
                const auto current = fingerprint(db, &fingerprintError);
                if (!current) {
                    db.close();
                    return failure(Reason::FingerprintFailed,
                                   fingerprintError.isEmpty() ? u"the active V9 state is unreadable"_s
                                                              : fingerprintError);
                }
                active.postFingerprint = *current;
                if (!writeJournal(journalFile, active, error)) {
                    db.close();
                    return failure(Reason::JournalFailed, error ? *error : u"journal write failed"_s);
                }
                db.close();
                Result result;
                result.ok = true;
                result.archivePath = journal->archivePath;
                result.journalPath = journalFile;
                result.oldDeviceId = journal->oldDeviceId;
                result.newDeviceId = active.newDeviceId;
                result.baselineHash = active.baselineHash;
                result.baselineId = active.baselineId;
                result.postFingerprint = active.postFingerprint;
                return result;
            }
        }
        db.close();
    }

    // Everything else is an unfinished V9 state or a rollback interrupted by a
    // crash. The verified V8 archive is the only safe source.
    return restoreFromArchive(*journal, key, journalFile, true);
}

V9Migration::Result V9Migration::rollback(const QString &livePath, const QString &dataDirectory,
                                          const QByteArray &expectedFingerprint, QString *error)
{
    const QString journalFile = journalPath(dataDirectory);
    const auto journal = readJournal(journalFile, error);
    if (!journal)
        return failure(Reason::NoJournal, error ? *error : u"no migration journal exists"_s);
    if (journal->stage != Stage::Active)
        return failure(Reason::NoJournal, u"the migration is not active"_s);
    const QByteArray key = loadArchiveKey(dataDirectory, error);
    if (key.size() != KeySize)
        return failure(Reason::KeyFailed, error ? *error : u"the migration key is unavailable"_s);
    if (!QFileInfo::exists(livePath) || QFileInfo(livePath).size() == 0)
        return failure(Reason::V9OpenFailed, u"the live database is missing; use recover()"_s);

    Database db;
    QString openError;
    if (!db.openInternal(livePath, 9, true, &openError))
        return failure(Reason::V9OpenFailed, openError);
    const auto current = fingerprint(db, error);
    db.close();
    if (!current)
        return failure(Reason::FingerprintFailed, error ? *error : u"the current V9 state is unreadable"_s);
    if (*current != expectedFingerprint || (!journal->postFingerprint.isEmpty()
                                            && *current != journal->postFingerprint)) {
        return failure(Reason::NewDataPresent,
                       u"new V9 data exists; rollback would overwrite it"_s);
    }
    return restoreFromArchive(*journal, key, journalFile, true);
}

QString V9Migration::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid migration argument"_s;
    case Reason::DatabaseNotOpen: return u"database is not open"_s;
    case Reason::WrongSchema: return u"database is not V8"_s;
    case Reason::AlreadyV9: return u"database is already V9"_s;
    case Reason::ProtectedState: return u"database is in a protected state"_s;
    case Reason::JournalExists: return u"a migration journal already exists"_s;
    case Reason::JournalFailed: return u"migration journal write failed"_s;
    case Reason::JournalUnreadable: return u"migration journal is unreadable"_s;
    case Reason::KeyFailed: return u"migration archive key is unavailable"_s;
    case Reason::ArchiveFailed: return u"V8 archive creation failed"_s;
    case Reason::V9OpenFailed: return u"protected V9 open failed"_s;
    case Reason::CatchUpFailed: return u"V9 field catch-up failed"_s;
    case Reason::BaselineFailed: return u"V9 baseline initialization failed"_s;
    case Reason::VerifyFailed: return u"V9 verification failed"_s;
    case Reason::FingerprintFailed: return u"V9 fingerprint failed"_s;
    case Reason::RollbackFailed: return u"V8 archive rollback failed"_s;
    case Reason::NewDataPresent: return u"new V9 data prevents rollback"_s;
    case Reason::RecoveryFailed: return u"migration recovery failed"_s;
    case Reason::NoJournal: return u"no migration journal"_s;
    case Reason::InjectedFailure: return u"injected test failure"_s;
    }
    return u"unknown migration failure"_s;
}

} // namespace Qupil
