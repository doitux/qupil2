// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDate>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSemaphore>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QMap>
#include <QMutex>
#include <QProcess>
#include <QQueue>
#include <QThread>
#include <QWaitCondition>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

#include <algorithm>
#include <atomic>
#include <functional>
#include <limits>
#include <memory>
#include <optional>

#include "Birthday.h"
#include "Clock.h"
#include "Crypto.h"
#include "Csv.h"
#include "Database.h"
#include "FolderSync.h"
#include "DemoData.h"
#include "Ids.h"
#include "LegacyFixture.h"
#include "LegacyImporter.h"
#include "LegacySyncGuard.h"
#include "Schema.h"
#include "LessonAlerts.h"
#include "Performers.h"
#include "Mdns.h"
#include "Store.h"
#include "StudentArchiveConsistency.h"
#include "TextPack.h"
#include "SyncCoordinator.h"
#include "SyncTestSupport.h"
#include "TakeOver.h"
#include "V9BatchEnvelopeCodec.h"
#include "V9BatchFileAdapter.h"
#include "V9BatchTransportPayload.h"
#include "V8MigrationArchive.h"
#include "V9Baseline.h"
#include "V9BaselineInitializer.h"
#include "V9HistoryContextProvider.h"
#include "V9Migration.h"
#include "V9RecoveryLock.h"
#include "V9HistoryGate.h"
#include "V9OldDeviceBoundary.h"
#include "V9ReceiveService.h"
#include "V9SyncWorker.h"
#include "Wav.h"
#include "WifiSession.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace Qupil {
//! Test-only access to Database::openInternal(); no QML or AppController path can reach it.
class DatabaseTestAccess
{
public:
    static bool openV9(Database &db, const QString &path, bool approved, QString *error)
    {
        return db.openInternal(path, 9, approved, error);
    }
    static bool openTarget(Database &db, const QString &path, int target, bool approved, QString *error)
    {
        return db.openInternal(path, target, approved, error);
    }
    static void setCompactCheckHook(Database &db, std::function<bool()> hook)
    {
        db.m_compactCheckHook = hook;
    }
    static void setAccessHook(std::function<void(Database::AccessTestPoint, const QString &)> hook)
    {
        Database::setAccessHookForTest(std::move(hook));
    }
    static bool recoveryGate(const QString &path, QString *error)
    {
        return Database::beginRecoveryAccess(path, nullptr, error);
    }
};

//! Test-only access to the canonical archive header and block layout.
class V8MigrationArchiveTestAccess
{
public:
    static QByteArray encodePlain(const V8MigrationArchive::Header &header, QString *error)
    {
        QByteArray plain;
        return V8MigrationArchive::encodeHeader(header, &plain, error) ? plain : QByteArray();
    }

    //! Wraps an already serialized header; used for deliberately malformed headers.
    static QByteArray wrapPlainHeader(const QByteArray &plain, const QByteArray &key)
    {
        if (key.size() != V8MigrationArchive::KeySize || plain.isEmpty())
            return {};
        const QByteArray placeholder(plain.size() + 24 + 16, '\0');
        const QByteArray ad = V8MigrationArchive::headerAssociatedData(
            V8MigrationArchive::outerPrefix(placeholder));
        const QByteArray sealed = Crypto::seal(key, plain, ad);
        if (sealed.size() != placeholder.size())
            return {};
        return V8MigrationArchive::outerPrefix(sealed) + sealed;
    }

    static QByteArray build(const V8MigrationArchive::Header &header, const QByteArray &data,
                            const QByteArray &key, QString *error)
    {
        const QByteArray plain = encodePlain(header, error);
        if (plain.isEmpty())
            return {};
        QByteArray out = wrapPlainHeader(plain, key);
        if (out.isEmpty())
            return {};
        const QByteArray headerHash = V8MigrationArchive::blockHash(plain);
        for (quint32 index = 0; index < header.blockCount; ++index) {
            const qint64 offset = qint64(index) * qint64(header.blockSize);
            if (offset >= data.size())
                break;
            const int length = int(std::min<qint64>(header.blockSize, data.size() - offset));
            const QByteArray ad = V8MigrationArchive::blockAssociatedData(
                header.archiveId, headerHash, index, quint32(length), header.originalLength);
            out += Crypto::seal(key, data.mid(int(offset), length), ad);
        }
        return out;
    }

    static int dataOffset(const QByteArray &archive)
    {
        QDataStream stream(archive);
        stream.setVersion(QDataStream::Qt_6_0);
        stream.setByteOrder(QDataStream::BigEndian);
        quint32 sealedLength = 0;
        stream.skipRawData(8);
        stream >> sealedLength;
        return stream.status() == QDataStream::Ok ? 12 + int(sealedLength) : 0;
    }

    static qint64 writeLimit() { return V8MigrationArchive::s_writeLimit; }
    static void setWriteLimit(qint64 limit) { V8MigrationArchive::s_writeLimit = limit; }
    static void setRestoreOpenedHook(std::function<void(const QString &)> hook)
    {
        V8MigrationArchive::s_restoreOpenedHook = std::move(hook);
    }
    static void removeRestoreTargetFile(const QString &path)
    {
        V8MigrationArchive::removeRestoreTargetFile(path);
    }
};
} // namespace Qupil

class TestCore : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString file(const QString &name) const { return m_dir.filePath(name); }

    //! Imports a 1.x database made of the given statements into \a db
    LegacyImporter::Result importLegacy(const QString &name, const QStringList &statements, Database &db)
    {
        LegacyImporter::Result failed;
        const QString legacy = file(name + u".qupil1.db"_s);
        failed.error = LegacyFixture::create(legacy, statements);
        if (!failed.error.isEmpty() || !db.open(file(name + u".db"_s), &failed.error))
            return failed;
        Store store(&db);
        LegacyImporter importer;
        return importer.run(legacy, &store);
    }

    static QByteArray contents(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

    static bool hasColumn(Database &db, const QString &table, const QString &column)
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"PRAGMA table_info(%1)"_s.arg(table)))
            return false;
        while (q.next())
            if (q.value(1).toString() == column)
                return true;
        return false;
    }

    static QStringList changeLogSnapshot(Database &db)
    {
        QStringList out;
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT origin, seq, time, entity, row_id, data FROM change_log ORDER BY origin, seq"_s))
            return {};
        while (q.next())
            out << QString::number(q.value(0).toInt()) + u'|' + QString::number(q.value(1).toLongLong()) + u'|'
                       + QString::number(q.value(2).toLongLong()) + u'|' + q.value(3).toString() + u'|'
                       + q.value(4).toString() + u'|' + q.value(5).toString();
        return out;
    }

    static QString journalMode(const QString &path)
    {
        const QString connection = u"qupil-journal-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
        QString mode;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
            db.setDatabaseName(path);
            db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
            if (db.open()) {
                QSqlQuery q(db);
                if (q.exec(u"PRAGMA journal_mode"_s) && q.next())
                    mode = q.value(0).toString().toLower();
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connection);
        return mode;
    }

    static QString quotedIdentifier(const QString &name)
    {
        QString out = name;
        out.replace(u'"', u"\"\""_s);
        return u'"' + out + u'"';
    }

    //! Complete logical snapshot of every user table, including unknown ones.
    static QStringList databaseSnapshot(QSqlDatabase db, QString *error)
    {
        QStringList out;
        QSqlQuery tables(db);
        if (!tables.exec(u"SELECT name FROM sqlite_master WHERE type = 'table' "
                         "AND name NOT LIKE 'sqlite_%' ORDER BY name"_s)) {
            *error = tables.lastError().text();
            return {};
        }
        QStringList names;
        while (tables.next())
            names << tables.value(0).toString();
        for (const QString &name : std::as_const(names)) {
            QSqlQuery columns(db);
            if (!columns.exec(u"PRAGMA table_info(%1)"_s.arg(quotedIdentifier(name)))) {
                *error = columns.lastError().text();
                return {};
            }
            QStringList columnNames;
            while (columns.next())
                columnNames << columns.value(1).toString();
            out << u"TABLE "_s + name + u'|' + columnNames.join(u',');

            QSqlQuery rows(db);
            if (!rows.exec(u"SELECT * FROM %1"_s.arg(quotedIdentifier(name)))) {
                *error = rows.lastError().text();
                return {};
            }
            QList<QByteArray> encoded;
            while (rows.next()) {
                QByteArray row;
                QDataStream stream(&row, QIODevice::WriteOnly);
                stream.setVersion(QDataStream::Qt_6_0);
                for (int i = 0; i < columnNames.size(); ++i)
                    stream << rows.value(i);
                encoded << row.toHex();
            }
            std::sort(encoded.begin(), encoded.end());
            for (const QByteArray &row : std::as_const(encoded))
                out << u"ROW "_s + name + u'|' + QString::fromLatin1(row);
        }
        return out;
    }

    static QStringList databaseSnapshot(Database &db, QString *error)
    {
        return databaseSnapshot(db.connection(), error);
    }

    static QStringList databaseSnapshotAt(const QString &path, QString *error)
    {
        const QString connection = u"qupil-snapshot-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
        QStringList out;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
            db.setDatabaseName(path);
            db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
            if (!db.open()) {
                *error = db.lastError().text();
            } else {
                out = databaseSnapshot(db, error);
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connection);
        return out;
    }

    static QString readOnlyValue(const QString &path, const QString &sql, QString *error)
    {
        const QString connection = u"qupil-read-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
        QString value;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
            db.setDatabaseName(path);
            db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
            if (!db.open()) {
                *error = db.lastError().text();
            } else {
                QSqlQuery q(db);
                if (!q.exec(sql)) {
                    *error = q.lastError().text();
                } else if (q.next()) {
                    value = q.value(0).toString();
                }
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connection);
        return value;
    }

    static bool writeNewFile(const QString &path, const QByteArray &data)
    {
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return false;
        return f.write(data) == data.size() && f.flush();
    }

    static QByteArray archiveKey(char fill = 'K')
    {
        return QByteArray(V8MigrationArchive::KeySize, fill);
    }

    static V8MigrationArchive::CreateOptions archiveOptions(const QByteArray &id, const QDateTime &at)
    {
        V8MigrationArchive::CreateOptions options;
        options.archiveId = id;
        options.createdUtc = at;
        return options;
    }

    static void addCompleteV8Data(Database &db, Store &store, const QString &prefix)
    {
        const QString student = store.create(u"student"_s, {
            { u"surname"_s, prefix + u"-Muster"_s }, { u"forename"_s, u"Lena"_s },
            { u"notes"_s, u"<b>synthetisch</b>"_s }, { u"email"_s, u"lena@example.org"_s },
        });
        QVERIFY(!student.isEmpty());
        QVERIFY(store.update(u"student"_s, student, { { u"phone"_s, u"0123"_s } }));
        QVERIFY(store.update(u"student"_s, student, { { u"notes"_s, u"<b>später</b>"_s } }));

        const QString archived = store.create(u"student_archive"_s, {
            { u"surname"_s, prefix + u"-Archiv"_s }, { u"forename"_s, u"Alt"_s },
            { u"content"_s, u"<p>alt</p>"_s }, { u"archived_on"_s, u"2025-01-02"_s },
        });
        const QString lesson = store.create(u"lesson"_s, {
            { u"name"_s, prefix + u"-Unterricht"_s }, { u"kind"_s, 1 }, { u"weekday"_s, 2 },
            { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s },
        });
        const QString membership = store.create(u"membership"_s, {
            { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
            { u"start_date"_s, u"2025-01-01"_s }, { u"shared_key"_s, prefix + u"-shared"_s },
        });
        const QString piece = store.create(u"piece"_s, {
            { u"membership_id"_s, membership }, { u"title"_s, u"Synthetisches Stück"_s },
            { u"composer"_s, u"Muster"_s }, { u"state"_s, 2 }, { u"group_key"_s, prefix + u"-group"_s },
        });
        const QString note = store.create(u"note"_s, {
            { u"membership_id"_s, membership }, { u"date"_s, u"2025-02-03"_s },
            { u"content"_s, u"<p>Notiz</p>"_s }, { u"group_key"_s, prefix + u"-group"_s },
        });
        const QString plan = store.create(u"plan"_s, {
            { u"membership_id"_s, membership }, { u"date"_s, u"2025-02-04"_s },
            { u"content"_s, u"Plan A"_s },
        });
        const QString task = store.create(u"task"_s, {
            { u"membership_id"_s, membership }, { u"date"_s, u"2025-02-05"_s },
            { u"title"_s, u"Aufgabe"_s }, { u"hints"_s, u"Hinweis"_s }, { u"kind"_s, 0 },
            { u"position"_s, 1 },
        });
        const QString coupling = store.create(u"coupling"_s, {
            { u"student_id"_s, student }, { u"server"_s, u"https://example.invalid"_s },
            { u"folder"_s, u"Qupil"_s }, { u"key"_s, u"c3ludGhldGlzY2g="_s },
        });
        const QString activity = store.create(u"activity"_s, {
            { u"student_id"_s, student }, { u"continuous"_s, 1 }, { u"description"_s, u"Orchester"_s },
            { u"weekday"_s, 3 },
        });
        const QString library = store.create(u"library_item"_s, {
            { u"author"_s, u"Muster"_s }, { u"title"_s, u"Bibliothek"_s }, { u"number"_s, 7 },
        });
        const QString event = store.create(u"event"_s, {
            { u"title"_s, prefix + u"-Vorspiel"_s }, { u"date"_s, u"2025-03-04"_s },
        });
        const QString eventArchive = store.create(u"event_archive"_s, {
            { u"title"_s, u"Alt"_s }, { u"content"_s, u"<p>alt</p>"_s },
        });
        const QString external = store.create(u"external_piece"_s, {
            { u"composer"_s, u"Muster"_s }, { u"title"_s, u"Extern"_s },
        });
        const QString eventItem = store.create(u"event_item"_s, {
            { u"event_id"_s, event }, { u"piece_id"_s, piece }, { u"external_id"_s, external },
            { u"position"_s, 1 },
        });
        const QString reminder = store.create(u"reminder"_s, {
            { u"text"_s, u"Erinnern"_s }, { u"mode"_s, 2 }, { u"student_id"_s, student },
            { u"sound"_s, 1 },
        });
        const QString instrument = store.create(u"instrument"_s, {
            { u"name"_s, u"Klavier"_s }, { u"sizes"_s, u"1/2,3/4"_s }, { u"position"_s, 1 },
        });
        const QString setting = store.create(u"setting"_s, {
            { u"id"_s, prefix + u"-setting"_s }, { u"value"_s, u"dark"_s },
        });
        QVERIFY(!archived.isEmpty() && !lesson.isEmpty() && !membership.isEmpty() && !piece.isEmpty());
        QVERIFY(!note.isEmpty() && !plan.isEmpty() && !task.isEmpty() && !coupling.isEmpty());
        QVERIFY(!activity.isEmpty() && !library.isEmpty() && !event.isEmpty() && !eventArchive.isEmpty());
        QVERIFY(!eventItem.isEmpty() && !reminder.isEmpty() && !instrument.isEmpty() && !setting.isEmpty());

        // A tombstone and a second student that stays untouched
        const QString tombstone = store.create(u"student"_s, {
            { u"surname"_s, prefix + u"-Gelöscht"_s }, { u"forename"_s, u"Weg"_s },
        });
        QVERIFY(!tombstone.isEmpty());
        QVERIFY(store.remove(u"student"_s, tombstone));
        QVERIFY(!store.create(u"student"_s, {
            { u"surname"_s, prefix + u"-Unverändert"_s }, { u"forename"_s, u"Bleibt"_s },
        }).isEmpty());

        // An old V8 origin with historical rows and field clocks
        const QString oldOrigin = u"0190a0b0-0000-7000-8000-0000000000a1"_s;
        const QString oldStudent = newId();
        Change oldCreate;
        oldCreate.origin = oldOrigin;
        oldCreate.seq = 1;
        oldCreate.time = HybridClock::make(1'700'000'000'000, 0);
        oldCreate.entity = u"student"_s;
        oldCreate.rowId = oldStudent;
        oldCreate.fields = { { u"surname"_s, u"Altbestand"_s }, { u"forename"_s, u"Historisch"_s } };
        oldCreate.schema = 8;
        Change oldUpdate = oldCreate;
        oldUpdate.seq = 2;
        oldUpdate.time = HybridClock::make(1'700'000'000'001, 0);
        oldUpdate.fields = { { u"notes"_s, u"alter Stand"_s } };
        QVERIFY(store.applyRemote({ oldCreate, oldUpdate }) > 0);

        // A change of an unknown entity and an unknown field of a known entity
        Change unknownEntity;
        unknownEntity.origin = u"0190a0b0-0000-7000-8000-0000000000a2"_s;
        unknownEntity.seq = 1;
        unknownEntity.time = HybridClock::make(1'800'000'000'000, 0);
        unknownEntity.entity = u"future_entity"_s;
        unknownEntity.rowId = newId();
        unknownEntity.fields = { { u"payload"_s, u"future data"_s } };
        unknownEntity.schema = 8;
        Change unknownField;
        unknownField.origin = u"0190a0b0-0000-7000-8000-0000000000a3"_s;
        unknownField.seq = 1;
        unknownField.time = HybridClock::make(1'800'000'000'001, 0);
        unknownField.entity = u"student"_s;
        unknownField.rowId = student;
        unknownField.fields = { { u"future_field"_s, u"kept"_s } };
        unknownField.schema = 8;
        QVERIFY(store.applyRemote({ unknownEntity, unknownField }) >= 0);

        // Unknown and empty tables, plus enough data for several 1 MiB blocks
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"CREATE TABLE extra_unknown (id INTEGER PRIMARY KEY, name TEXT, payload BLOB)"_s));
        QVERIFY(q.exec(u"CREATE INDEX idx_extra_unknown_name ON extra_unknown(name)"_s));
        QVERIFY(q.exec(u"CREATE TABLE empty_but_valid (id TEXT PRIMARY KEY, value TEXT)"_s));
        QByteArray blob(2 * 1024 * 1024 + 123, Qt::Uninitialized);
        for (int i = 0; i < blob.size(); ++i)
            blob[i] = char((i * 31 + 7) & 0xff);
        QVERIFY(q.prepare(u"INSERT INTO extra_unknown (id, name, payload) VALUES (1, ?, ?)"_s));
        q.addBindValue(u"synthetisch"_s);
        q.addBindValue(blob);
        QVERIFY(q.exec());
    }

    static QStringList changeLogSchemaSnapshot(const QSqlDatabase &db)
    {
        QStringList out;
        QSqlQuery q(db);
        if (!q.exec(u"SELECT origin, seq, schema FROM change_log ORDER BY origin, seq"_s))
            return {};
        while (q.next())
            out << QString::number(q.value(0).toInt()) + u'|' + QString::number(q.value(1).toLongLong()) + u'|'
                       + QString::number(q.value(2).toInt());
        return out;
    }

    static QStringList fieldClockSnapshot(Database &db)
    {
        QStringList out;
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT entity, row_id, field, time, origin FROM field_clock "
                    "ORDER BY entity, row_id, field"_s))
            return {};
        while (q.next())
            out << q.value(0).toString() + u'|' + q.value(1).toString() + u'|' + q.value(2).toString() + u'|'
                       + QString::number(q.value(3).toLongLong()) + u'|' + QString::number(q.value(4).toInt());
        return out;
    }

    static QStringList fieldClockTimes(Database &db, const QString &entity, const QString &row)
    {
        QStringList out;
        QSqlQuery q(db.connection());
        q.prepare(u"SELECT field, time FROM field_clock WHERE entity = ? AND row_id = ? ORDER BY field"_s);
        q.addBindValue(entity);
        q.addBindValue(row);
        if (q.exec())
            while (q.next())
                out << q.value(0).toString() + u':' + QString::number(q.value(1).toLongLong());
        return out;
    }

    static QStringList v8OriginLogSnapshot(Database &db)
    {
        QStringList out;
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT o.id, c.seq, c.time, c.entity, c.row_id, c.data "
                    "FROM change_log c JOIN origin o ON o.num = c.origin "
                    "ORDER BY o.id, c.seq"_s))
            return {};
        while (q.next())
            out << q.value(0).toString() + u'|' + QString::number(q.value(1).toLongLong()) + u'|'
                       + QString::number(q.value(2).toLongLong()) + u'|' + q.value(3).toString() + u'|'
                       + q.value(4).toString() + u'|' + q.value(5).toString();
        return out;
    }

    static QStringList archivedV8LogSnapshot(Database &db)
    {
        QStringList out;
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT origin_id, seq, time, entity, row_id, data, schema "
                    "FROM v8_change_archive ORDER BY origin_id, seq"_s))
            return {};
        while (q.next())
            out << q.value(0).toString() + u'|' + QString::number(q.value(1).toLongLong()) + u'|'
                       + QString::number(q.value(2).toLongLong()) + u'|' + q.value(3).toString() + u'|'
                       + q.value(4).toString() + u'|' + q.value(5).toString() + u'|'
                       + QString::number(q.value(6).toInt());
        return out;
    }

    static QStringList originIds(Database &db)
    {
        QStringList out;
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT id FROM origin ORDER BY id"_s))
            return {};
        while (q.next())
            out << q.value(0).toString();
        return out;
    }

    static QStringList businessSnapshot(Database &db, QString *error)
    {
        QStringList out = databaseSnapshot(db, error);
        out.removeIf([](const QString &line) {
            return line.startsWith(u"TABLE meta|"_s) || line.startsWith(u"ROW meta|"_s)
                   || line.startsWith(u"TABLE change_log|"_s) || line.startsWith(u"ROW change_log|"_s)
                   || line.startsWith(u"TABLE origin|"_s) || line.startsWith(u"ROW origin|"_s)
                   || line.startsWith(u"TABLE field_clock|"_s) || line.startsWith(u"ROW field_clock|"_s)
                   || line.startsWith(u"TABLE v8_change_archive|"_s)
                   || line.startsWith(u"ROW v8_change_archive|"_s);
        });
        return out;
    }

    static bool createCompactedV8Baseline(Database &db, Store &store, QString *error)
    {
        db.clock().setWallClock(&TestCore::fakeWall);
        const QString student = store.create(u"student"_s, {
            { u"surname"_s, u"Altbestand"_s }, { u"forename"_s, u"Lena"_s },
        });
        if (student.isEmpty()) {
            *error = u"could not create the baseline student"_s;
            return false;
        }
        if (!store.update(u"student"_s, student, { { u"phone"_s, u"0123"_s } })
            || !store.update(u"student"_s, student, { { u"email"_s, u"lena@example.org"_s } })
            || !store.update(u"student"_s, student, { { u"notes"_s, u"<b>alt</b>"_s } })) {
            *error = u"could not create the compacted baseline updates"_s;
            return false;
        }
        const QString tombstone = store.create(u"student"_s, {
            { u"surname"_s, u"Gelöscht"_s }, { u"forename"_s, u"Weg"_s },
        });
        if (tombstone.isEmpty() || !store.remove(u"student"_s, tombstone)) {
            *error = u"could not create the baseline tombstone"_s;
            return false;
        }

        // An old remote V8 origin with historical data and an unknown change.
        const QString oldOrigin = u"0190a0b0-0000-7000-8000-0000000000c1"_s;
        const QString oldRow = newId();
        Change oldCreate;
        oldCreate.origin = oldOrigin;
        oldCreate.seq = 1;
        oldCreate.time = HybridClock::make(1'700'000'000'000, 0);
        oldCreate.entity = u"student"_s;
        oldCreate.rowId = oldRow;
        oldCreate.fields = { { u"surname"_s, u"Altgerät"_s }, { u"forename"_s, u"Bestand"_s } };
        oldCreate.schema = Change::SchemaUnknown;
        Change oldUpdate = oldCreate;
        oldUpdate.seq = 4;   // a deliberate compacted gap
        oldUpdate.time = HybridClock::make(1'700'000'000'500, 0);
        oldUpdate.fields = { { u"notes"_s, u"alter Stand"_s } };
        Change unknown;
        unknown.origin = u"0190a0b0-0000-7000-8000-0000000000c2"_s;
        unknown.seq = 1;
        unknown.time = HybridClock::make(1'700'000'001'000, 0);
        unknown.entity = u"future_entity"_s;
        unknown.rowId = newId();
        unknown.fields = { { u"payload"_s, u"future data"_s } };
        unknown.schema = Change::SchemaUnknown;
        if (store.applyRemote({ oldCreate, oldUpdate, unknown }) < 0) {
            *error = u"could not create the old origin history"_s;
            return false;
        }

        // Move beyond the two-second compaction window, then compact the rapid
        // local writes. The resulting local sequence numbers have a real gap.
        db.clock().observe(HybridClock::make(1'900'000'000'000, 0));
        if (!store.update(u"student"_s, student, { { u"forename"_s, u"Neu"_s } })) {
            *error = u"could not create the post-compaction update"_s;
            return false;
        }
        if (!db.compactChangeLog(error))
            return false;

        bool hasGap = false;
        qint64 previous = 0;
        QSqlQuery localSeqs(db.connection());
        localSeqs.prepare(u"SELECT seq FROM change_log WHERE origin = ? ORDER BY seq"_s);
        localSeqs.addBindValue(db.localOrigin());
        if (!localSeqs.exec()) {
            *error = localSeqs.lastError().text();
            return false;
        }
        while (localSeqs.next()) {
            const qint64 seq = localSeqs.value(0).toLongLong();
            if (previous > 0 && seq > previous + 1)
                hasGap = true;
            previous = seq;
        }
        if (!hasGap) {
            *error = u"the synthetic V8 history was not compacted into a gap"_s;
            return false;
        }

        QSqlQuery extra(db.connection());
        if (!extra.exec(u"CREATE TABLE extra_baseline (id INTEGER PRIMARY KEY, value TEXT)"_s)
            || !extra.exec(u"INSERT INTO extra_baseline (id, value) VALUES (1, 'keep')"_s)) {
            *error = extra.lastError().text();
            return false;
        }
        return true;
    }

    struct BaselineFixture
    {
        QString dir;
        QString source;
        QString archivePath;
        QByteArray sourceBytes;
        QByteArray archiveBytes;
        QByteArray key;
        V8MigrationArchive::Result proof;
        QString oldDevice;
        QStringList oldLog;
        QStringList oldClocks;
        QStringList oldOrigins;
        QStringList oldBusiness;
    };

    std::optional<BaselineFixture> makeBaselineFixture(const QString &name, QString *error)
    {
        BaselineFixture fixture;
        fixture.dir = file(name);
        if (!QDir().mkpath(fixture.dir)) {
            *error = u"could not create the baseline directory"_s;
            return std::nullopt;
        }
        fixture.source = QDir(fixture.dir).filePath(u"source.db"_s);
        fixture.key = archiveKey('V');
        Database db;
        if (!db.open(fixture.source)) {
            *error = u"could not open the V8 baseline source"_s;
            return std::nullopt;
        }
        Store store(&db);
        if (!createCompactedV8Baseline(db, store, error))
            return std::nullopt;
        fixture.oldDevice = db.deviceId();
        fixture.oldLog = v8OriginLogSnapshot(db);
        fixture.oldClocks = fieldClockSnapshot(db);
        fixture.oldOrigins = originIds(db);
        fixture.oldBusiness = businessSnapshot(db, error);
        if (fixture.oldLog.isEmpty() || fixture.oldBusiness.isEmpty()) {
            *error = u"the synthetic V8 baseline has no history or business data"_s;
            return std::nullopt;
        }
        fixture.proof = V8MigrationArchive::create(db, fixture.dir, fixture.key);
        if (!fixture.proof.ok || !fixture.proof.archiveVerified || !fixture.proof.restoreVerified
            || fixture.proof.header.deviceId != fixture.oldDevice) {
            *error = fixture.proof.error.isEmpty() ? u"the V8 archive proof is incomplete"_s
                                                   : fixture.proof.error;
            return std::nullopt;
        }
        fixture.archivePath = fixture.proof.archivePath;
        db.close();
        fixture.sourceBytes = contents(fixture.source);
        fixture.archiveBytes = contents(fixture.archivePath);
        return fixture;
    }

    bool makeV8WorkCopy(const QString &source, const QString &work, QString *error)
    {
        Database db;
        if (!db.open(source)) {
            *error = u"could not reopen the V8 baseline source"_s;
            return false;
        }
        if (!db.backupTo(work, error))
            return false;
        db.close();
        return true;
    }

    static QStringList changeHistory(Database &db)
    {
        Store store(&db);
        QList<Change> changes = store.changesSince({}, 1000000);
        std::sort(changes.begin(), changes.end(), [](const Change &a, const Change &b) {
            return a.origin != b.origin ? a.origin < b.origin : a.seq < b.seq;
        });
        QStringList out;
        for (const Change &c : std::as_const(changes))
            out << c.origin + u'|' + QString::number(c.seq) + u'|' + QString::number(c.time) + u'|'
                       + c.entity + u'|' + c.rowId + u'|' + QString::number(c.schema) + u'|'
                       + Store::encodeFields(c.fields);
        return out;
    }

    static QStringList changeLogSchemasAt(const QString &path)
    {
        const QString connection = u"qupil-schemas-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
        QStringList out;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
            db.setDatabaseName(path);
            db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
            if (db.open()) {
                out = changeLogSchemaSnapshot(db);
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connection);
        return out;
    }

    static QString walWriterPath()
    {
        QString path = QCoreApplication::applicationDirPath() + u"/tst_v8_wal_writer"_s;
#ifdef Q_OS_WIN
        path += u".exe"_s;
#endif
        return path;
    }

    static bool waitForProcessLine(QProcess &process, const QByteArray &line, int timeoutMs = 10000)
    {
        QElapsedTimer timer;
        timer.start();
        QByteArray output;
        while (timer.elapsed() < timeoutMs) {
            const int remaining = timeoutMs - int(timer.elapsed());
            if (process.waitForReadyRead(std::max(1, remaining)))
                output += process.readAllStandardOutput();
            else if (process.state() == QProcess::NotRunning)
                break;
            if (output.contains(line))
                return true;
        }
        output += process.readAllStandardOutput();
        return output.contains(line);
    }

    static void stopHelper(QProcess &process)
    {
        if (process.state() == QProcess::NotRunning)
            return;
        process.write("QUIT\n");
        process.waitForBytesWritten(1000);
        if (!process.waitForFinished(3000)) {
            process.kill();
            process.waitForFinished(3000);
        }
    }

    static QByteArray helperTail(QProcess &process)
    {
        return process.readAllStandardOutput() + process.readAllStandardError();
    }

    struct RecoveryHooksReset
    {
        ~RecoveryHooksReset()
        {
            V9Migration::setDigestHookForTest({});
            V9Migration::setComparisonHookForTest({});
        }
    };

    struct DatabaseAccessHooksReset
    {
        ~DatabaseAccessHooksReset() { DatabaseTestAccess::setAccessHook({}); }
    };

    static qint64 fakeWall()
    {
        static qint64 now = 1'800'000'000'000;
        return now += 7;
    }

    /*!
        Makes the next commit fail with a deferred foreign-key violation. The trigger
        runs inside the transaction; SQLite checks the violation when committing.
        Test-only tables and trigger, no change to the Qupil schema.
    */
    static bool installCommitFailure(Database &db, const QString &table, const QString &event)
    {
        QSqlQuery q(db.connection());
        return q.exec(u"PRAGMA foreign_keys = ON"_s)
               && q.exec(u"CREATE TABLE commit_parent (id INTEGER PRIMARY KEY)"_s)
               && q.exec(u"CREATE TABLE commit_guard (parent_id INTEGER, "
                         u"FOREIGN KEY(parent_id) REFERENCES commit_parent(id) DEFERRABLE INITIALLY DEFERRED)"_s)
               && q.exec(u"CREATE TRIGGER fail_commit %1 ON %2 BEGIN "
                         u"INSERT INTO commit_guard(parent_id) VALUES (999); END"_s.arg(event, table));
    }

    static Change v9GateChange(const QString &origin, qint64 seq, int schema = 9,
                               const QString &row = u"gate-student"_s)
    {
        Change c;
        c.origin = origin;
        c.seq = seq;
        c.time = HybridClock::make(1'900'000'000'000 + seq, 0);
        c.entity = u"student"_s;
        c.rowId = row;
        c.fields = { { u"surname"_s, u"Muster"_s } };
        c.schema = schema;
        return c;
    }

    static V9HistoryGate::Context v9GateContext()
    {
        V9HistoryGate::Context c;
        c.formatVersion = V9HistoryGate::FormatVersion;
        c.schemaVersion = V9HistoryGate::SchemaVersion;
        c.groupId = u"group-e1"_s;
        c.historyId = u"history-1"_s;
        c.baselineId = u"baseline-1"_s;
        c.state = V9HistoryGate::State::V9Active;
        c.activeOrigins = { u"active-a"_s, u"active-b"_s };
        c.closedV8Origins = { u"v8-old"_s };
        return c;
    }

    static V9HistoryGate::Packet v9GatePacket(const QList<Change> &changes)
    {
        V9HistoryGate::Packet p;
        p.formatVersion = V9HistoryGate::FormatVersion;
        p.schemaVersion = V9HistoryGate::SchemaVersion;
        p.groupId = u"group-e1"_s;
        p.historyId = u"history-1"_s;
        p.baselineId = u"baseline-1"_s;
        p.changes = changes;
        return p;
    }

    static void requireGateRejection(const V9HistoryGate::Context &context,
                                     const V9HistoryGate::Packet &packet,
                                     V9HistoryGate::Reason reason)
    {
        const V9HistoryGate::Result result = V9HistoryGate::check(context, packet);
        QVERIFY2(!result.accepted, "gate accepted an invalid packet");
        QVERIFY2(result.reason == reason, qPrintable(result.error));
        QVERIFY2(!result.error.isEmpty(), "gate rejected without a diagnostic");
    }

    static void writeV9HistoryContext(Database &db, const QString &state = u"v9_active"_s)
    {
        QVERIFY(db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"3"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"9"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::GroupIdKey, u"group-e1"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::HistoryIdKey, u"history-1"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::BaselineIdKey, u"baseline-1"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, state));
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey,
                           QStringList { db.deviceId(), u"active-b"_s }.join(u'\n')));
        QVERIFY(db.setMeta(V9HistoryContextProvider::ClosedV8OriginsKey, u"v8-old"_s));
    }

    static void writeV9GroupContext(Database &db, const QStringList &activeOrigins,
                                    const QString &group = u"group-e1"_s)
    {
        QVERIFY(db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"3"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"9"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::GroupIdKey, group));
        QVERIFY(db.setMeta(V9HistoryContextProvider::HistoryIdKey, u"history-1"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::BaselineIdKey, u"baseline-1"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, u"v9_active"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, activeOrigins.join(u'\n')));
        QVERIFY(db.setMeta(V9HistoryContextProvider::ClosedV8OriginsKey, u"v8-old"_s));
    }

    static void requireContextRejection(const V9HistoryContextProvider::Result &result,
                                        V9HistoryContextProvider::Reason reason)
    {
        QVERIFY2(!result.loaded, "context provider loaded an invalid context");
        QVERIFY2(result.reason == reason, qPrintable(result.error));
        QVERIFY2(!result.error.isEmpty(), "context provider rejected without a diagnostic");
    }

    static V9BatchTransportPayload::ExpectedContext v9PayloadContext()
    {
        return { u"group-e1"_s, u"history-1"_s, u"baseline-1"_s };
    }

    static quint32 v9PayloadHeaderLength(const QByteArray &payload)
    {
        QDataStream stream(payload);
        stream.setVersion(QDataStream::Qt_6_0);
        stream.setByteOrder(QDataStream::BigEndian);
        quint32 length = 0;
        stream >> length;
        return stream.status() == QDataStream::Ok ? length : 0;
    }

public:
    TestCore() { QStandardPaths::setTestModeEnabled(true); }

private slots:
    void ids()
    {
        const QString a = newId();
        const QString b = newId();
        QCOMPARE(a.size(), 36);
        QCOMPARE(a.at(14), u'7');            // version 7
        QVERIFY(a != b);
        QVERIFY(a.left(13) <= b.left(13));   // time ordered
    }

    void hybridClock()
    {
        static qint64 wall = 1000;
        HybridClock c;
        c.setWallClock([] { return wall; });
        const qint64 t1 = c.now();
        const qint64 t2 = c.now();          // same ms: counter goes up
        QVERIFY(t1 < t2);
        QCOMPARE(t1 >> 16, 1000);
        c.observe(HybridClock::make(5000, 3));   // other device is ahead
        const qint64 t3 = c.now();
        QVERIFY(t3 > HybridClock::make(5000, 3));
        wall = 9000;
        QVERIFY(c.now() > t3);
        QCOMPARE(c.lastMs(), 9000);

        // Text form of sync format 1
        const QString text = HybridClock::format(HybridClock::make(1'800'000'000'123, 0x2a), u"dev-a"_s);
        QCOMPARE(text, u"1800000000123.002a.dev-a"_s);
        qint64 time = 0;
        QString device;
        QVERIFY(HybridClock::parse(text, &time, &device));
        QCOMPARE(time, HybridClock::make(1'800'000'000'123, 0x2a));
        QCOMPARE(device, u"dev-a"_s);
        QVERIFY(!HybridClock::parse(u"no clock"_s, &time));

        // A remote change from the very same millisecond as our wall clock: what we
        // write next must still be later
        static qint64 still = 20000;
        HybridClock early;
        early.setWallClock([] { return still; });
        early.observe(HybridClock::make(20000, 2));
        QVERIFY(early.now() > HybridClock::make(20000, 2));
    }

    void storeWritesAndLogs()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(file(u"store.db"_s), &error), qPrintable(error));
        QVERIFY(!db.deviceId().isEmpty());
        QVERIFY(db.isEmpty());

        Store store(&db);
        QSignalSpy spy(&store, &Store::dataChanged);
        const QString id = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        QVERIFY(!id.isEmpty());
        QCOMPARE(spy.count(), 1);
        QCOMPARE(store.get(u"student"_s, id).value(u"forename"_s).toString(), u"Lena"_s);
        QCOMPARE(store.get(u"student"_s, id).value(u"recital_interval"_s).toInt(), 5);   // default
        QVERIFY(!db.isEmpty());

        // A new record is one change with all fields, and one clock for the record
        QSqlQuery q(db.connection());
        const auto count = [&q, &id](const QString &table) {
            q.exec(u"SELECT COUNT(*) FROM %1 WHERE row_id = '%2'"_s.arg(table, id));
            return q.next() ? q.value(0).toInt() : -1;
        };
        QCOMPARE(count(u"change_log"_s), 1);
        QCOMPARE(count(u"field_clock"_s), 1);
        const QList<Change> created = store.changesOf(db.deviceId(), 0);
        QCOMPARE(created.size(), 1);
        QCOMPARE(created.first().fields.value(u"recital_interval"_s).toInt(), 5);
        QCOMPARE(created.first().fields.value(u"deleted"_s).toInt(), 0);
        QCOMPARE(created.first().fields.size(), Schema::entity(u"student"_s)->fields.size() + 1);

        QVERIFY(store.update(u"student"_s, id, { { u"forename"_s, u"Lea"_s }, { u"surname"_s, u"Muster"_s } }));
        QCOMPARE(count(u"change_log"_s), 2);
        QCOMPARE(count(u"field_clock"_s), 2);   // the record and the forename
        const QList<Change> updated = store.changesOf(db.deviceId(), created.first().seq);
        QCOMPARE(updated.size(), 1);
        QCOMPARE(updated.first().fields, (QVariantMap { { u"forename"_s, u"Lea"_s } }));   // unchanged surname not logged
        QVERIFY(store.update(u"student"_s, id, { { u"forename"_s, u"Lea"_s } }));   // nothing changed: nothing logged
        QCOMPARE(count(u"change_log"_s), 2);

        QTest::ignoreMessage(QtWarningMsg, "Store: unknown field student.no_such_field");
        QVERIFY(!store.update(u"student"_s, id, { { u"no_such_field"_s, 1 } }));
        QVERIFY(store.remove(u"student"_s, id));
        QVERIFY(store.select(u"student"_s).isEmpty());
        QCOMPARE(store.get(u"student"_s, id).value(u"deleted"_s).toInt(), 1);
    }

    void batchCommitAndRollback()
    {
        Database db;
        QVERIFY(db.open(file(u"batch.db"_s)));
        Store store(&db);
        QSignalSpy spy(&store, &Store::dataChanged);

        // A normal batch commits once and notifies once
        store.beginBatch();
        const QString kept = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                         { u"forename"_s, u"Lena"_s } });
        QVERIFY(!kept.isEmpty());
        QVERIFY(store.endBatch(true));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(store.get(u"student"_s, kept).value(u"forename"_s).toString(), u"Lena"_s);

        // A rolled-back batch leaves no record and sends no notification
        store.beginBatch();
        const QString discarded = store.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s },
                                                               { u"forename"_s, u"Tom"_s } });
        QVERIFY(!discarded.isEmpty());
        QVERIFY(!store.endBatch(false));
        QVERIFY(store.get(u"student"_s, discarded).isEmpty());
        QCOMPARE(spy.count(), 1);
    }

    void failedTransactionBeginIsNotSuccess()
    {
        Database db;
        QVERIFY(db.open(file(u"begin-fail.db"_s)));
        Store store(&db);

        // A transaction already open on the connection makes our begin fail
        QVERIFY(db.connection().transaction());
        QSignalSpy spy(&store, &Store::dataChanged);
        store.beginBatch();
        store.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        QVERIFY(!store.endBatch(true));
        QCOMPARE(spy.count(), 0);
        QVERIFY(store.select(u"student"_s).isEmpty());
        QVERIFY(db.connection().rollback());   // the outer transaction is still open
    }

    void failedBatchCommitRollsBack()
    {
        Database db;
        QVERIFY(db.open(file(u"commit-fail.db"_s)));
        Store store(&db);
        const QString id = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                        { u"forename"_s, u"Lena"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(installCommitFailure(db, u"student"_s, u"AFTER UPDATE"_s));

        const QString clockBefore = db.meta(u"hlc_ms"_s) + u':' + db.meta(u"hlc_counter"_s);
        QSignalSpy spy(&store, &Store::dataChanged);
        store.beginBatch();
        QVERIFY(store.update(u"student"_s, id, { { u"forename"_s, u"Lea"_s } }));
        QVERIFY(!store.endBatch(true));

        QCOMPARE(spy.count(), 0);
        QCOMPARE(store.get(u"student"_s, id).value(u"forename"_s).toString(), u"Lena"_s);
        QCOMPARE(db.meta(u"hlc_ms"_s) + u':' + db.meta(u"hlc_counter"_s), clockBefore);

        // The failed transaction left no lock or pending state behind
        QVERIFY(!store.create(u"lesson"_s, { { u"name"_s, u"Nachfolger"_s } }).isEmpty());
        QCOMPARE(spy.count(), 1);
    }

    void applyRemoteFailedCommitReportsFailure()
    {
        Database db;
        QVERIFY(db.open(file(u"apply-commit-fail.db"_s)));
        Store store(&db);
        const QString id = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                        { u"forename"_s, u"Lena"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(installCommitFailure(db, u"change_log"_s, u"AFTER INSERT"_s));

        const Change change { u"0190a0b0-0000-7000-8000-000000000099"_s, 1,
                              HybridClock::make(1'900'000'000'000, 0), u"student"_s, id,
                              { { u"forename"_s, u"Lea"_s } } };
        QSignalSpy spy(&store, &Store::dataChanged);
        QCOMPARE(store.applyRemote({ change }), -1);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(store.get(u"student"_s, id).value(u"forename"_s).toString(), u"Lena"_s);
    }

    void catchUpFailedCommitReportsFailure()
    {
        Database db;
        QVERIFY(db.open(file(u"catchup-commit-fail.db"_s)));
        Store store(&db);
        const QString id = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                        { u"forename"_s, u"Lena"_s } });
        QVERIFY(!id.isEmpty());

        // A newer change that catchUp() has to apply to the student
        const QString other = u"0190a0b0-0000-7000-8000-000000000098"_s;
        const int origin = db.originNumber(other);
        QSqlQuery q(db.connection());
        q.prepare(u"INSERT INTO change_log (origin, seq, time, entity, row_id, data) "
                  u"VALUES (?, 1, ?, 'student', ?, ?)"_s);
        q.addBindValue(origin);
        q.addBindValue(HybridClock::make(1'900'000'000'000, 0));
        q.addBindValue(id);
        q.addBindValue(Store::encodeFields({ { u"forename"_s, u"Lea"_s } }));
        QVERIFY(q.exec());
        QVERIFY(db.setMeta(u"catch_up"_s, u"student.forename"_s));
        QVERIFY(installCommitFailure(db, u"student"_s, u"AFTER UPDATE"_s));

        QSignalSpy spy(&store, &Store::dataChanged);
        QCOMPARE(store.catchUp(), -1);
        QCOMPARE(spy.count(), 0);
        QCOMPARE(store.get(u"student"_s, id).value(u"forename"_s).toString(), u"Lena"_s);
    }

    void syncMergesFieldByField()
    {
        Database a, b;
        QVERIFY(a.open(file(u"a.db"_s)));
        QVERIFY(b.open(file(u"b.db"_s)));
        QVERIFY(a.deviceId() != b.deviceId());
        // One shared, steadily advancing clock: "later" must not depend on the timer
        // resolution of the system (about 16 ms on Windows)
        a.clock().setWallClock(&TestCore::fakeWall);
        b.clock().setWallClock(&TestCore::fakeWall);
        Store sa(&a), sb(&b);

        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        QVERIFY(sb.applyRemote(sa.changesSince(sb.versionVector())) > 0);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);

        // Both devices change different fields offline …
        QVERIFY(sa.update(u"student"_s, id, { { u"email"_s, u"a@example.org"_s } }));
        QVERIFY(sb.update(u"student"_s, id, { { u"phone"_s, u"0123"_s } }));
        // … and the same field: the later change wins on both sides
        QVERIFY(sa.update(u"student"_s, id, { { u"forename"_s, u"Lea"_s } }));
        QVERIFY(sb.update(u"student"_s, id, { { u"forename"_s, u"Lene"_s } }));

        sb.applyRemote(sa.changesSince(sb.versionVector()));
        sa.applyRemote(sb.changesSince(sa.versionVector()));

        for (Store *s : { &sa, &sb }) {
            const QVariantMap r = s->get(u"student"_s, id);
            QCOMPARE(r.value(u"email"_s).toString(), u"a@example.org"_s);
            QCOMPARE(r.value(u"phone"_s).toString(), u"0123"_s);
            QCOMPARE(r.value(u"forename"_s).toString(), u"Lene"_s);
        }
        QCOMPARE(sa.versionVector(), sb.versionVector());
        // Nothing new after a full exchange; applying twice changes nothing
        QVERIFY(sa.changesSince(sb.versionVector()).isEmpty());
        QCOMPARE(sb.applyRemote(sa.changesSince({})), 0);
    }

    void rewriteInPlace()
    {
        // A derived form of the same content (e.g. an archive entry in the compact
        // layout) replaces the old one in the table and in the log, without a new change
        Database a, b;
        QVERIFY(a.open(file(u"rewrite-a.db"_s)));
        QVERIFY(b.open(file(u"rewrite-b.db"_s)));
        a.clock().setWallClock(&TestCore::fakeWall);
        b.clock().setWallClock(&TestCore::fakeWall);
        Store sa(&a), sb(&b);
        const QString id = sa.create(u"student_archive"_s, { { u"surname"_s, u"Muster"_s }, { u"content"_s, u"old"_s } });
        QVERIFY(sa.update(u"student_archive"_s, id, { { u"forename"_s, u"Lena"_s } }));
        QVERIFY(sb.applyRemote(sa.changesSince(sb.versionVector())) > 0);
        const auto vector = sa.versionVector();

        QSignalSpy spy(&sa, &Store::dataChanged);
        QVERIFY(sa.rewrite(u"student_archive"_s, id, u"content"_s, u"old"_s, u"new"_s));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(sa.get(u"student_archive"_s, id).value(u"content"_s).toString(), u"new"_s);
        QCOMPARE(sa.versionVector(), vector);   // nothing to send
        const QList<Change> log = sa.changesOf(a.deviceId(), 0);
        QCOMPARE(log.size(), 2);
        QCOMPARE(log.first().fields.value(u"content"_s).toString(), u"new"_s);
        QCOMPARE(log.first().fields.value(u"surname"_s).toString(), u"Muster"_s);
        QVERIFY(!log.last().fields.contains(u"content"_s));
        // Only where the content is still the old form
        QVERIFY(sa.rewrite(u"student_archive"_s, id, u"content"_s, u"old"_s, u"other"_s));
        QCOMPARE(sa.get(u"student_archive"_s, id).value(u"content"_s).toString(), u"new"_s);
        QCOMPARE(spy.count(), 1);

        // The other device rewrites its own copy of the same entries the same way
        QVERIFY(sb.rewrite(u"student_archive"_s, id, u"content"_s, u"old"_s, u"new"_s));
        QCOMPARE(sb.changesOf(a.deviceId(), 0).first().fields.value(u"content"_s).toString(), u"new"_s);
        // A later real change still wins on both sides
        QVERIFY(sb.update(u"student_archive"_s, id, { { u"content"_s, u"edited"_s } }));
        QVERIFY(sa.applyRemote(sb.changesSince(sa.versionVector())) > 0);
        QCOMPARE(sa.get(u"student_archive"_s, id).value(u"content"_s).toString(), u"edited"_s);
        QCOMPARE(sa.versionVector(), sb.versionVector());
    }

    void relayThroughThirdDevice()
    {
        Database a, b, c;
        QVERIFY(a.open(file(u"r-a.db"_s)) && b.open(file(u"r-b.db"_s)) && c.open(file(u"r-c.db"_s)));
        Store sa(&a), sb(&b), sc(&c);
        const QString id = sa.create(u"lesson"_s, { { u"name"_s, u"Gruppe"_s } });
        sb.applyRemote(sa.changesSince(sb.versionVector()));   // A → B (e.g. Nextcloud)
        sc.applyRemote(sb.changesSince(sc.versionVector()));   // B → C (e.g. Wi-Fi)
        QCOMPARE(sc.get(u"lesson"_s, id).value(u"name"_s).toString(), u"Gruppe"_s);
        sc.remove(u"lesson"_s, id);
        sa.applyRemote(sc.changesSince(sa.versionVector()));
        QCOMPARE(sa.get(u"lesson"_s, id).value(u"deleted"_s).toInt(), 1);
    }

    void updateArrivesBeforeCreate()
    {
        // C hears of B's change before it gets A's new record (e.g. B by Wi-Fi, A only later)
        Database a, b, c;
        QVERIFY(a.open(file(u"o-a.db"_s)) && b.open(file(u"o-b.db"_s)) && c.open(file(u"o-c.db"_s)));
        for (Database *d : { &a, &b, &c })
            d->clock().setWallClock(&TestCore::fakeWall);
        Store sa(&a), sb(&b), sc(&c);
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        sb.applyRemote(sa.changesSince(sb.versionVector()));
        QVERIFY(sb.update(u"student"_s, id, { { u"phone"_s, u"0123"_s } }));

        QCOMPARE(sc.applyRemote(sb.changesOf(b.deviceId(), 0)), 1);
        QCOMPARE(sc.applyRemote(sa.changesOf(a.deviceId(), 0)), 1);
        QVariantMap r = sc.get(u"student"_s, id);
        QCOMPARE(r.value(u"surname"_s).toString(), u"Muster"_s);
        QCOMPARE(r.value(u"forename"_s).toString(), u"Lena"_s);
        QCOMPARE(r.value(u"phone"_s).toString(), u"0123"_s);
        QSqlQuery q(c.connection());
        QVERIFY(q.exec(u"SELECT field FROM field_clock WHERE row_id = '%1' ORDER BY field"_s.arg(id)));
        QStringList fields;
        while (q.next())
            fields << q.value(0).toString();
        QCOMPARE(fields, (QStringList { QString(), u"phone"_s }));   // the record and the phone

        // Later changes still decide by time
        QVERIFY(sa.update(u"student"_s, id, { { u"phone"_s, u"0456"_s } }));
        QCOMPARE(sc.applyRemote(sa.changesOf(a.deviceId(), 0)), 1);
        QCOMPARE(sc.get(u"student"_s, id).value(u"phone"_s).toString(), u"0456"_s);
        QCOMPARE(sb.applyRemote(sc.changesSince(sb.versionVector())), 1);
        QCOMPARE(sb.get(u"student"_s, id), sc.get(u"student"_s, id));
    }

    void sameTimeDeviceDecides()
    {
        // Two devices write the same field at exactly the same time: the larger device id wins everywhere
        Database a, b;
        QVERIFY(a.open(file(u"t-a.db"_s)) && b.open(file(u"t-b.db"_s)));
        Store sa(&a), sb(&b);
        const QString id = sa.create(u"event"_s, { { u"title"_s, u"Vorspiel"_s } });
        sb.applyRemote(sa.changesSince({}));
        const qint64 later = a.clock().now() + 1000;
        const Change low { u"00000000-0000-7000-8000-000000000001"_s, 1, later, u"event"_s, id, { { u"title"_s, u"Klein"_s } } };
        const Change high { u"ffffffff-0000-7000-8000-000000000001"_s, 1, later, u"event"_s, id, { { u"title"_s, u"Groß"_s } } };
        QCOMPARE(sa.applyRemote({ low }), 1);
        QCOMPARE(sa.applyRemote({ high }), 1);
        QCOMPARE(sb.applyRemote({ high }), 1);
        QCOMPARE(sb.applyRemote({ low }), 0);
        QCOMPARE(sa.get(u"event"_s, id).value(u"title"_s).toString(), u"Groß"_s);
        QCOMPARE(sb.get(u"event"_s, id).value(u"title"_s).toString(), u"Groß"_s);
    }

    void reopenKeepsSequenceAndClock()
    {
        QString path = file(u"reopen.db"_s);
        QString device;
        {
            Database db;
            QVERIFY(db.open(path));
            Store s(&db);
            s.create(u"event"_s, { { u"title"_s, u"Vorspiel"_s } });
            device = db.deviceId();
        }
        Database db;
        QVERIFY(db.open(path));
        QCOMPARE(db.deviceId(), device);
        Store s(&db);
        QVERIFY(!s.create(u"event"_s, { { u"title"_s, u"Zweites"_s } }).isEmpty());   // no seq collision
        QCOMPARE(s.select(u"event"_s).size(), 2);
    }

    void legacyImport()
    {
        const QString legacy = file(u"legacy/db/qupil.db"_s);
        QDir().mkpath(file(u"legacy/db"_s));
        QCOMPARE(LegacyFixture::create(legacy), QString());
        LegacyFixture::writeConfig(file(u"legacy/config.xml"_s));

        QCOMPARE(Database::detectFormat(legacy), 1);
        QCOMPARE(LegacyImporter::findDatabase(file(u"legacy"_s)), QFileInfo(legacy).absoluteFilePath());
        QCOMPARE(LegacyImporter::findConfig(file(u"legacy"_s)), file(u"legacy/config.xml"_s));

        Database db;
        QVERIFY(db.open(file(u"imported.db"_s)));
        Store store(&db);
        LegacyImporter importer;
        QSignalSpy progress(&importer, &LegacyImporter::progress);
        const LegacyImporter::Result r = importer.run(legacy, &store, LegacyImporter::findConfig(file(u"legacy"_s)));
        QVERIFY2(r.ok, qPrintable(r.error));
        QVERIFY(progress.count() > 5);

        QCOMPARE(r.students, 4);
        QCOMPARE(r.archivedStudents, 1);
        QCOMPARE(r.lessons, 4);
        QCOMPARE(r.memberships, 5);
        QCOMPARE(r.pieces, 4);
        QCOMPARE(r.notes, 5);
        QCOMPARE(r.activities, 3);
        QCOMPARE(r.events, 1);
        QCOMPARE(r.archivedEvents, 1);
        QCOMPARE(r.libraryItems, 2);
        QCOMPARE(r.reminders, 2);
        QCOMPARE(r.instruments, 3);
        QVERIFY(r.warnings.isEmpty());

        // Students and dates
        const auto lena = store.select(u"student"_s, u"forename = ?"_s, { u"Lena"_s });
        QCOMPARE(lena.size(), 1);
        QCOMPARE(lena.first().value(u"birthday"_s).toString(), u"2014-03-02"_s);
        QCOMPARE(lena.first().value(u"rental"_s).toInt(), 1);
        const auto tom = store.select(u"student"_s, u"forename = ?"_s, { u"Tom"_s });
        QCOMPARE(tom.first().value(u"birthday"_s).toString(), u"2013-06-15"_s);   // dd.MM.yyyy converted
        const QString lenaId = lena.first().value(u"id"_s).toString();

        // Memberships: open end becomes empty, old lesson name is kept
        const auto tomMembership = store.select(u"membership"_s, u"student_id = ?"_s, { tom.first().value(u"id"_s) });
        QCOMPARE(tomMembership.first().value(u"end_date"_s).toString(), u"2023-07-15"_s);
        QCOMPARE(tomMembership.first().value(u"previous_name"_s).toString(), u"EU - 30 Min. - TomPro"_s);
        const auto lenaMemberships = store.select(u"membership"_s, u"student_id = ?"_s, { lenaId });
        QCOMPARE(lenaMemberships.size(), 2);
        QCOMPARE(lenaMemberships.first().value(u"end_date"_s).toString(), QString());

        // Group note and group piece share their key
        const auto groupNotes = store.select(u"note"_s, u"content LIKE ?"_s, { u"%Bogenwechsel%"_s });
        QCOMPARE(groupNotes.size(), 2);
        QCOMPARE(groupNotes.at(0).value(u"group_key"_s), groupNotes.at(1).value(u"group_key"_s));
        const auto groupPieces = store.select(u"piece"_s, u"title = ?"_s, { u"Cripple Creek"_s });
        QCOMPARE(groupPieces.size(), 2);
        QCOMPARE(groupPieces.at(0).value(u"group_key"_s), groupPieces.at(1).value(u"group_key"_s));
        const auto bourree = store.select(u"piece"_s, u"title = ?"_s, { u"Bourrée"_s });
        QCOMPARE(bourree.first().value(u"composer"_s).toString(), u"J. S. Bach"_s);
        QCOMPARE(bourree.first().value(u"end_date"_s).toString(), QString());
        QVERIFY(store.select(u"note"_s, u"content LIKE ?"_s, { u"%color:#ff0000%"_s }).size() == 1);   // rich text kept

        // Recital programme: order and external contribution
        const auto items = store.select(u"event_item"_s, {}, {}, u"position"_s);
        QCOMPARE(items.size(), 3);
        QVERIFY(!items.at(0).value(u"external_id"_s).toString().isEmpty());
        QCOMPARE(items.at(1).value(u"piece_id"_s), bourree.first().value(u"id"_s));

        // Library loan points to the new student id
        const auto lent = store.select(u"library_item"_s, u"lent_to <> ''"_s);
        QCOMPARE(lent.size(), 1);
        QCOMPARE(lent.first().value(u"lent_to"_s).toString(), lenaId);
        QCOMPARE(lent.first().value(u"number"_s).toInt(), 1);   // index on the music (1.x smlid)

        // Settings from config.xml
        QCOMPARE(store.get(u"setting"_s, u"locations"_s).value(u"value"_s).toString(), u"[\"Raum 20\",\"Aula\"]"_s);
        QCOMPARE(store.get(u"setting"_s, u"event_moderation_minutes"_s).value(u"value"_s).toString(), u"4"_s);
        QCOMPARE(db.meta(u"imported_revision"_s), u"3"_s);

        // The old database is untouched
        QCOMPARE(Database::detectFormat(legacy), 1);
    }

    void legacyRevision1()
    {
        // The oldest 1.x databases: no dbinfos table, no composers, recitals or reminders
        Database db;
        const LegacyImporter::Result r = importLegacy(u"rev1"_s, LegacyFixture::schemaUpTo(1) + LegacyFixture::sampleDataRev1(), db);
        QVERIFY2(r.ok, qPrintable(r.error));
        QVERIFY(r.warnings.isEmpty());
        QCOMPARE(r.students, 2);
        QCOMPARE(r.archivedStudents, 1);
        QCOMPARE(r.lessons, 2);
        QCOMPARE(r.memberships, 3);
        QCOMPARE(r.pieces, 3);
        QCOMPARE(r.notes, 3);
        QCOMPARE(r.activities, 2);
        QCOMPARE(r.libraryItems, 1);
        QCOMPARE(r.events, 0);
        QCOMPARE(r.reminders, 0);
        QCOMPARE(db.meta(u"imported_revision"_s), u"1"_s);

        Store store(&db);
        const auto clara = store.select(u"student"_s, u"forename = ?"_s, { u"Clara"_s });
        QCOMPARE(clara.size(), 1);
        QCOMPARE(clara.first().value(u"father_name"_s).toString(), u"Peter Alt"_s);
        QCOMPARE(clara.first().value(u"father_note"_s).toString(), u"Bäcker"_s);   // the old "occupation"
        QCOMPARE(clara.first().value(u"mother_phone"_s).toString(), u"01234 2222"_s);
        QCOMPARE(clara.first().value(u"recital_interval"_s).toInt(), 5);   // came with revision 2: default
        QCOMPARE(clara.first().value(u"ensemble_expected"_s).toInt(), 1);  // came with revision 3: default
        const auto ole = store.select(u"student"_s, u"forename = ?"_s, { u"Ole"_s });
        QCOMPARE(ole.first().value(u"birthday"_s).toString(), u"2011-07-04"_s);

        const auto sonatine = store.select(u"piece"_s, u"title = ?"_s, { u"Sonatine"_s });
        QCOMPARE(sonatine.first().value(u"composer"_s).toString(), QString());
        QCOMPARE(sonatine.first().value(u"end_date"_s).toString(), u"2018-06-30"_s);
        const auto kanon = store.select(u"piece"_s, u"title = ?"_s, { u"Kanon"_s });
        QCOMPARE(kanon.size(), 2);
        QCOMPARE(kanon.at(0).value(u"group_key"_s), kanon.at(1).value(u"group_key"_s));

        const auto single = store.select(u"activity"_s, u"description = ?"_s, { u"Vorspiel"_s });
        QCOMPARE(single.first().value(u"single_kind"_s).toInt(), 0);
        QCOMPARE(single.first().value(u"end_date"_s).toString(), QString());   // NULL before revision 3
        const auto lent = store.select(u"library_item"_s);
        QCOMPARE(lent.first().value(u"lent_to"_s).toString(), ole.first().value(u"id"_s).toString());
    }

    void legacyRevision2()
    {
        // Recitals and composers, but no reminders and no kinds of regular activities yet
        Database db;
        const LegacyImporter::Result r = importLegacy(u"rev2"_s, LegacyFixture::schemaUpTo(2) + LegacyFixture::sampleDataRev2(), db);
        QVERIFY2(r.ok, qPrintable(r.error));
        QVERIFY(r.warnings.isEmpty());
        QCOMPARE(r.students, 2);
        QCOMPARE(r.pieces, 2);
        QCOMPARE(r.notes, 1);
        QCOMPARE(r.activities, 2);
        QCOMPARE(r.events, 1);
        QCOMPARE(r.archivedEvents, 1);
        QCOMPARE(r.reminders, 0);
        QCOMPARE(db.meta(u"imported_revision"_s), u"2"_s);

        Store store(&db);
        const auto ida = store.select(u"student"_s, u"forename = ?"_s, { u"Ida"_s });
        QCOMPARE(ida.first().value(u"recital_interval"_s).toInt(), 3);
        QCOMPARE(ida.first().value(u"ensemble_expected"_s).toInt(), 1);
        const auto karl = store.select(u"student"_s, u"forename = ?"_s, { u"Karl"_s });
        QCOMPARE(karl.first().value(u"recital_interval"_s).toInt(), 5);
        QCOMPARE(karl.first().value(u"rental"_s).toInt(), 1);

        const auto sarabande = store.select(u"piece"_s, u"title = ?"_s, { u"Sarabande"_s });
        QCOMPARE(sarabande.first().value(u"composer"_s).toString(), u"G. F. Händel"_s);
        const auto menuett = store.select(u"piece"_s, u"title = ?"_s, { u"Menuett"_s });
        QCOMPARE(menuett.first().value(u"composer"_s).toString(), QString());

        const auto competition = store.select(u"activity"_s, u"description = ?"_s, { u"Wettbewerb"_s });
        QCOMPARE(competition.first().value(u"single_kind"_s).toInt(), 2);
        const auto regular = store.select(u"activity"_s, u"description = ?"_s, { u"Kammermusik"_s });
        QCOMPARE(regular.first().value(u"continuous_kind"_s).toInt(), 0);
        QCOMPARE(regular.first().value(u"end_date"_s).toString(), QString());   // NULL: still running

        // Programme in the order of 1.x
        const auto items = store.select(u"event_item"_s, {}, {}, u"position"_s);
        QCOMPARE(items.size(), 2);
        QCOMPARE(items.at(0).value(u"piece_id"_s), sarabande.first().value(u"id"_s));
        QCOMPARE(items.at(1).value(u"piece_id"_s), menuett.first().value(u"id"_s));
    }

    void legacyMessyData()
    {
        // What years of use leave behind: the import goes through and keeps what it can
        Database db;
        const LegacyImporter::Result r = importLegacy(u"messy"_s, LegacyFixture::schemaRev3() + LegacyFixture::messyData(), db);
        QVERIFY2(r.ok, qPrintable(r.error));
        QCOMPARE(r.students, 3);
        QCOMPARE(r.lessons, 2);
        QCOMPARE(r.memberships, 2);
        QCOMPARE(r.pieces, 2);
        QCOMPARE(r.notes, 2);
        QCOMPARE(r.activities, 1);
        QCOMPARE(r.libraryItems, 1);
        QCOMPARE(r.events, 1);
        QCOMPARE(r.reminders, 1);
        QCOMPARE(r.skipped, 8);
        QCOMPARE(r.skippedMemberships, 2);   // lesson or student gone
        QCOMPARE(r.skippedPieces, 1);
        QCOMPARE(r.skippedNotes, 1);
        QCOMPARE(r.skippedActivities, 1);
        QCOMPARE(r.skippedProgramme, 3);
        QCOMPARE(r.unparsedDates, 5);
        QCOMPARE(r.warnings.size(), 2);

        Store store(&db);
        QCOMPARE(store.select(u"student"_s).size(), 3);
        const auto nameless = store.select(u"student"_s, u"surname = '' AND forename = ''"_s);
        QCOMPARE(nameless.size(), 1);
        QCOMPARE(nameless.first().value(u"birthday"_s).toString(), u"31.02.2010"_s);   // kept as typed
        QCOMPARE(nameless.first().value(u"first_lesson"_s).toString(), u"Sept. 2019"_s);
        QCOMPARE(nameless.first().value(u"rental"_s).toInt(), 0);              // 'ja'
        QCOMPARE(nameless.first().value(u"recital_interval"_s).toInt(), 5);    // 'oft'

        const auto zoe = store.select(u"student"_s, u"forename = ?"_s, { u"Zoë 🎻"_s });
        QCOMPARE(zoe.size(), 1);
        QCOMPARE(zoe.first().value(u"surname"_s).toString(), u"O'Neill; DROP TABLE pupil;--"_s);
        QCOMPARE(zoe.first().value(u"notes"_s).toString(), u"<p><b>nicht geschlossen <i>kursiv</p"_s);
        const auto blanks = store.select(u"student"_s, u"forename = ?"_s, { u"Zeichen"_s });
        QCOMPARE(blanks.first().value(u"surname"_s).toString(), u"Leer"_s);
        QCOMPARE(blanks.first().value(u"birthday"_s).toString(), u"2012-02-01"_s);

        const auto odd = store.select(u"lesson"_s, u"name = ''"_s);
        QCOMPARE(odd.size(), 1);
        QCOMPARE(odd.first().value(u"start_time"_s).toString(), QString());
        QCOMPARE(odd.first().value(u"end_time"_s).toString(), QString());
        QCOMPARE(odd.first().value(u"active"_s).toInt(), 1);
        QCOMPARE(odd.first().value(u"auto_name"_s).toInt(), 1);   // empty own name: automatic name

        const auto noComposer = store.select(u"piece"_s, u"title = ?"_s, { u"Ohne Komponist"_s });
        QCOMPARE(noComposer.first().value(u"composer"_s).toString(), QString());
        QCOMPARE(noComposer.first().value(u"duration"_s).toInt(), 0);
        QCOMPARE(store.select(u"note"_s, u"content = ?"_s, { u"<div><p>Kaputt <b>fett</div>"_s }).size(), 1);
        QCOMPARE(store.select(u"note"_s, u"date = ?"_s, { u"2026-13-45"_s }).size(), 1);

        // References to students that are gone point nowhere, not to someone else
        QCOMPARE(store.select(u"library_item"_s).first().value(u"lent_to"_s).toString(), QString());
        QCOMPARE(store.select(u"reminder"_s).first().value(u"student_id"_s).toString(), QString());
        QCOMPARE(store.select(u"event_item"_s).size(), 1);
        QCOMPARE(store.select(u"event"_s).first().value(u"date"_s).toString(), u"Herbst"_s);
    }

    void takeOverLeavesOriginal()
    {
        // A 1.x data folder whose newest changes are still in the WAL file, as when it
        // was copied while Qupil 1.x ran or Qupil 1.x did not end normally
        const QString folder = file(u"takeover/qupil"_s);
        const QString legacy = folder + u"/db/qupil.db"_s;
        QDir().mkpath(folder + u"/db"_s);
        {
            const QString running = file(u"takeover/running.db"_s);
            QCOMPARE(LegacyFixture::create(running), QString());
            const QString name = u"qupil1-running"_s;
            {
                QSqlDatabase qupil1 = QSqlDatabase::addDatabase(u"QSQLITE"_s, name);
                qupil1.setDatabaseName(running);
                QVERIFY(qupil1.open());
                QSqlQuery q(qupil1);
                QVERIFY(q.exec(u"PRAGMA journal_mode = WAL"_s) && q.next());
                QCOMPARE(q.value(0).toString(), u"wal"_s);
                QVERIFY(q.exec(u"PRAGMA wal_autocheckpoint = 0"_s));
                QVERIFY(q.exec(u"INSERT INTO pupil (pupilid, surname, forename, ifinstrumentnextsize, ifrentinstrument) "
                               u"VALUES (5, 'Spät', 'Nora', 0, 0)"_s));
                QVERIFY(QFileInfo(running + u"-wal"_s).size() > 0);
                QVERIFY(QFile::copy(running, legacy));
                QVERIFY(QFile::copy(running + u"-wal"_s, legacy + u"-wal"_s));
                qupil1.close();
            }
            QSqlDatabase::removeDatabase(name);
        }
        LegacyFixture::writeConfig(folder + u"/config.xml"_s);
        const QByteArray before = contents(legacy);
        const QByteArray walBefore = contents(legacy + u"-wal"_s);
        QVERIFY(!walBefore.isEmpty());
        const QDateTime modified = QFileInfo(legacy).lastModified();

        const QString work = file(u"takeover/work"_s);
        const QString backups = file(u"takeover/backups"_s);
        int progressCalls = 0;
        const TakeOver::Outcome o = TakeOver::run(folder, work, backups, [&](int, const QString &) { ++progressCalls; });
        QVERIFY2(o.ok, qPrintable(o.error));
        QCOMPARE(o.kind, u"legacy"_s);
        QCOMPARE(o.source, QDir::toNativeSeparators(folder));
        QCOMPARE(o.summary.value(u"students"_s).toInt(), 5);   // with the one only in the WAL file
        QVERIFY(o.summary.value(u"settingsFound"_s).toBool());
        QVERIFY(progressCalls > 5);

        // The original is exactly as it was, WAL file included
        QCOMPARE(contents(legacy), before);
        QCOMPARE(contents(legacy + u"-wal"_s), walBefore);
        QCOMPARE(QFileInfo(legacy).lastModified(), modified);

        // Only the result is left in the work folder
        QCOMPARE(o.newDatabase, QDir(work).filePath(u"import.db"_s));
        QCOMPARE(QDir(work).entryList(QDir::Files), QStringList { u"import.db"_s });

        // A copy of the 1.x data as taken over, in one file, next to the backups
        QVERIFY(!o.legacyCopy.isEmpty());
        QCOMPARE(QFileInfo(o.legacyCopy).absolutePath(), QFileInfo(backups).absoluteFilePath());
        QVERIFY(QFileInfo(o.legacyCopy).fileName().startsWith(u"qupil1-"_s));
        QVERIFY(!QFileInfo::exists(o.legacyCopy + u"-wal"_s));
        QString pupils;
        QCOMPARE(Database::detectFormat(o.legacyCopy, &pupils), 1);
        QCOMPARE(pupils, u"5"_s);

        Database db;
        QVERIFY(db.open(o.newDatabase));
        QCOMPARE(db.meta(u"imported_copy"_s), QFileInfo(o.legacyCopy).fileName());
        QCOMPARE(db.meta(u"imported_revision"_s), u"3"_s);
        Store store(&db);
        QCOMPARE(store.select(u"student"_s, u"forename = ?"_s, { u"Nora"_s }).size(), 1);
        db.close();

        // Without a backup folder (demo data): no copy
        const TakeOver::Outcome demo = TakeOver::run(legacy, work, QString());
        QVERIFY2(demo.ok, qPrintable(demo.error));
        QVERIFY(demo.legacyCopy.isEmpty());
        QCOMPARE(QDir(backups).entryList(QDir::Files).size(), 1);
        QCOMPARE(contents(legacy), before);
    }

    void takeOverBackupOrForeignFile()
    {
        // A Qupil 2 backup: taken over with a new device id, the backup itself unchanged
        const QString backup = file(u"takeover2/Qupil-Backup.db"_s);
        QDir().mkpath(file(u"takeover2"_s));
        QString device;
        {
            Database db;
            QVERIFY(db.open(file(u"takeover2/live.db"_s)));
            Store(&db).create(u"student"_s, { { u"surname"_s, u"Gesichert"_s } });
            QVERIFY(db.backupTo(backup));
            device = db.deviceId();
        }
        const QByteArray before = contents(backup);
        const QString work = file(u"takeover2/work"_s);
        const QString backups = file(u"takeover2/backups"_s);
        const TakeOver::Outcome o = TakeOver::run(backup, work, backups);
        QVERIFY2(o.ok, qPrintable(o.error));
        QCOMPARE(o.kind, u"backup"_s);
        QCOMPARE(o.summary.value(u"students"_s).toInt(), 1);
        QVERIFY(o.legacyCopy.isEmpty());
        QVERIFY(!QFileInfo::exists(backups));
        QCOMPARE(contents(backup), before);
        Database db;
        QVERIFY(db.open(o.newDatabase));
        QVERIFY(db.deviceId() != device);
        QCOMPARE(db.meta(u"ask_before_joining"_s), u"1"_s);
        db.close();

        // A temporary copy (iOS picker): shown and noted by its file name
        const TakeOver::Outcome named = TakeOver::run(backup, work, backups, {}, u"Qupil-Backup.db"_s);
        QVERIFY2(named.ok, qPrintable(named.error));
        QCOMPARE(named.source, u"Qupil-Backup.db"_s);
        {
            Database restored;
            QVERIFY(restored.open(named.newDatabase));
            QCOMPARE(restored.meta(u"restored_from"_s), u"Qupil-Backup.db"_s);
        }

        // Anything else is refused, and nothing is left behind
        const QString foreign = file(u"takeover2/notes.txt"_s);
        QFile f(foreign);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not a database");
        f.close();
        const TakeOver::Outcome refused = TakeOver::run(foreign, work, backups);
        QVERIFY(!refused.ok);
        QVERIFY(!refused.error.isEmpty());
        QVERIFY(!QFileInfo::exists(backups));
        const TakeOver::Outcome empty = TakeOver::run(file(u"takeover2/nothing-here"_s), work, backups);
        QVERIFY(!empty.ok);
    }

    void backupAndRestore()
    {
        const QString live = file(u"live.db"_s);
        const QString backup = file(u"Qupil-Backup.db"_s);
        QString device;
        {
            Database db;
            QVERIFY(db.open(live));
            Store s(&db);
            s.create(u"student"_s, { { u"surname"_s, u"Sicher"_s } });
            QString error;
            QVERIFY2(db.backupTo(backup, &error), qPrintable(error));
            device = db.deviceId();
        }
        QString count;
        QCOMPARE(Database::detectFormat(backup, &count), 2);
        QCOMPARE(count, u"1"_s);

        // Restore on another device: same data, new device id
        const QString restored = file(u"restored.db"_s);
        QVERIFY(QFile::copy(backup, restored));
        Database db;
        QVERIFY(db.open(restored));
        QCOMPARE(db.deviceId(), device);
        QVERIFY(db.resetDeviceId());
        QVERIFY(db.deviceId() != device);
        Store s(&db);
        QCOMPARE(s.select(u"student"_s).size(), 1);
        QVERIFY(!s.create(u"student"_s, { { u"surname"_s, u"Neu"_s } }).isEmpty());
    }

    void v9BaselineInitializationKeepsV8History()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-baseline-keeps"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString work = QDir(fixture->dir).filePath(u"work.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, work, &error), qPrintable(error));
        const QByteArray sourceBefore = contents(fixture->source);
        const QByteArray archiveBefore = contents(fixture->archivePath);

        Database db;
        QVERIFY2(DatabaseTestAccess::openV9(db, work, true, &error), qPrintable(error));
        QCOMPARE(db.deviceId(), fixture->oldDevice);
        const QStringList businessBefore = businessSnapshot(db, &error);
        QVERIFY2(!businessBefore.isEmpty(), qPrintable(error));
        QCOMPARE(fieldClockSnapshot(db), fixture->oldClocks);
        QCOMPARE(v8OriginLogSnapshot(db), fixture->oldLog);

        V9BaselineInitializer::Options options;
        options.groupId = u"group-baseline"_s;
        options.historyId = u"history-baseline"_s;
        const V9BaselineInitializer::Result init = V9BaselineInitializer::initialize(
            db, fixture->proof, options);
        QVERIFY2(init.ok, qPrintable(init.error));
        QCOMPARE(init.archivedRows, qint64(fixture->oldLog.size()));
        QCOMPARE(init.newDeviceId, db.deviceId());
        QVERIFY(init.newDeviceId != fixture->oldDevice);
        QCOMPARE(init.activeOrigins, QStringList { init.newDeviceId });
        QVERIFY(init.closedV8Origins.contains(fixture->oldDevice));
        QCOMPARE(init.v8BaselineHash.size(), 64);
        QVERIFY(init.baselineId.startsWith(u"v8-"_s));

        QStringList expectedArchive;
        for (const QString &row : fixture->oldLog)
            expectedArchive << row + u"|-1"_s;
        QCOMPARE(archivedV8LogSnapshot(db), expectedArchive);
        QCOMPARE(changeLogSnapshot(db).size(), 0);
        QCOMPARE(fieldClockSnapshot(db), fixture->oldClocks);
        QCOMPARE(businessSnapshot(db, &error), businessBefore);
        const QStringList originsAfter = originIds(db);
        for (const QString &old : fixture->oldOrigins)
            QVERIFY2(originsAfter.contains(old), qPrintable(old));
        QVERIFY(originsAfter.contains(init.newDeviceId));

        const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
        QVERIFY2(context.loaded, qPrintable(context.error));
        QCOMPARE(context.context.state, V9HistoryGate::State::V9Active);
        QVERIFY(context.context.activeOrigins == QSet<QString> { init.newDeviceId });
        QVERIFY(context.context.closedV8Origins.contains(fixture->oldDevice));
        QCOMPARE(context.context.groupId, options.groupId);
        QCOMPARE(context.context.historyId, options.historyId);
        QCOMPARE(context.context.baselineId, init.baselineId);

        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Neu"_s } }).isEmpty());
        const QList<Change> fresh = store.changesOf(db.deviceId(), 0);
        QCOMPARE(fresh.size(), 1);
        QCOMPARE(fresh.first().seq, qint64(1));
        QCOMPARE(fresh.first().schema, 9);

        V9HistoryGate::Packet oldPacket;
        oldPacket.formatVersion = V9HistoryGate::FormatVersion;
        oldPacket.schemaVersion = V9HistoryGate::SchemaVersion;
        oldPacket.groupId = options.groupId;
        oldPacket.historyId = options.historyId;
        oldPacket.baselineId = init.baselineId;
        oldPacket.changes = { v9GateChange(fixture->oldDevice, 1) };
        const V9HistoryGate::Result oldGate = V9HistoryGate::check(context.context, oldPacket);
        QVERIFY(!oldGate.accepted);
        QCOMPARE(oldGate.reason, V9HistoryGate::Reason::ClosedV8Origin);

        const QString restored = QDir(fixture->dir).filePath(u"restored-from-baseline.qv8a.db"_s);
        const V8MigrationArchive::Result restoredProof = V8MigrationArchive::restore(
            fixture->archivePath, fixture->key, restored);
        QVERIFY2(restoredProof.ok, qPrintable(restoredProof.error));
        Database restoredDb;
        QVERIFY(restoredDb.open(restored));
        QCOMPARE(v8OriginLogSnapshot(restoredDb), fixture->oldLog);
        QCOMPARE(businessSnapshot(restoredDb, &error), fixture->oldBusiness);

        QCOMPARE(contents(fixture->source), sourceBefore);
        QCOMPARE(contents(fixture->archivePath), archiveBefore);
    }

    void v9MigrationAutomaticArchiveAndRollbackGuard()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-flow"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        QString oldDevice;
        QString archiveId;
        QString packedStandard = u"PACKED_STANDARD_M2"_s;
        QString packedInternal = u"PACKED_INTERNAL_M2"_s;
        const auto pair = StudentArchiveConsistency::make(1, packedStandard, packedInternal);
        QStringList oldLog;
        QStringList oldBusiness;
        {
            Database db;
            QVERIFY2(db.open(live, &error), qPrintable(error));
            oldDevice = db.deviceId();
            Store store(&db);
            archiveId = store.create(u"student_archive"_s, {
                { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s },
                { u"content"_s, u"<p>ALT_M2</p>"_s },
            });
            QVERIFY(!archiveId.isEmpty());
            Change v9;
            v9.origin = u"0190a0b0-0000-7000-8000-0000000000e1"_s;
            v9.seq = 1;
            v9.time = HybridClock::make(1'900'000'200'000, 0);
            v9.entity = u"student_archive"_s;
            v9.rowId = archiveId;
            v9.fields = {
                { u"surname"_s, u"Muster"_s }, { u"content"_s, packedStandard },
                { u"internal_content"_s, packedInternal }, { u"format_version"_s, 2 },
                { u"archive_revision"_s, pair.revision }, { u"archive_pair_id"_s, pair.pairId },
                { u"archive_content_hash"_s, pair.contentHash },
                { u"archive_internal_hash"_s, pair.internalHash },
            };
            v9.schema = Change::SchemaUnknown;
            QCOMPARE(store.applyRemote({ v9 }), 1);
            oldLog = v8OriginLogSnapshot(db);
            oldBusiness = businessSnapshot(db, &error);
        }

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-migration"_s);
        options.baseline.groupId = u"group-m2"_s;
        options.baseline.historyId = u"history-m2"_s;
        const V9Migration::Result migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        QCOMPARE(migrated.oldDeviceId, oldDevice);
        QVERIFY(migrated.newDeviceId != oldDevice);
        QCOMPARE(db.schemaVersion(), 9);
        QCOMPARE(db.deviceId(), migrated.newDeviceId);
        QCOMPARE(db.meta(V9BaselineInitializer::BaselineHashKey), migrated.baselineHash);
        QVERIFY(QFileInfo::exists(migrated.archivePath));
        QVERIFY(QFileInfo::exists(migrated.journalPath));
        QVERIFY(QFileInfo::exists(V9Migration::keyPath(options.dataDirectory)));

        const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
        QVERIFY2(context.loaded, qPrintable(context.error));
        QCOMPARE(context.context.state, V9HistoryGate::State::V9Active);
        QVERIFY(context.context.activeOrigins.contains(migrated.newDeviceId));
        QVERIFY(context.context.closedV8Origins.contains(oldDevice));
        QVERIFY(migrated.archivedRows > 0);
        {
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"SELECT COUNT(*) FROM v8_change_archive"_s) && q.next());
            QCOMPARE(q.value(0).toLongLong(), migrated.archivedRows);
            QVERIFY(q.exec(u"SELECT COUNT(*) FROM change_log"_s) && q.next());
            QCOMPARE(q.value(0).toLongLong(), qint64(0));
        }

        Store store(&db);
        const auto migratedBaseline = V9Baseline::capture(store, &error);
        QVERIFY2(migratedBaseline.has_value(), qPrintable(error));
        QCOMPARE(migratedBaseline->schemaVersion, 9);
        QCOMPARE(migratedBaseline->syncFormat, 3);
        const QVariantMap archive = store.get(u"student_archive"_s, archiveId);
        QCOMPARE(archive.value(u"internal_content"_s).toString(), packedInternal);
        QCOMPARE(StudentArchiveConsistency::check(archive).status, StudentArchiveConsistency::Status::Complete);
        const QString fresh = store.create(u"student"_s, { { u"surname"_s, u"Neu"_s } });
        QVERIFY(!fresh.isEmpty());
        const QList<Change> freshChanges = store.changesOf(db.deviceId(), 0);
        QCOMPARE(freshChanges.size(), 1);
        QCOMPARE(freshChanges.first().seq, qint64(1));
        QCOMPARE(freshChanges.first().schema, 9);

        // The V8 archive is a real, restorable copy of the pre-migration state.
        const QByteArray key = V9Migration::loadArchiveKey(options.dataDirectory);
        QCOMPARE(key.size(), V9Migration::KeySize);
        const QString restored = QDir(fixture->dir).filePath(u"restored-after-m2.qv8a.db"_s);
        const auto proof = V8MigrationArchive::restore(migrated.archivePath, key, restored);
        QVERIFY2(proof.ok && proof.restoreVerified, qPrintable(proof.error));
        Database restoredDb;
        QVERIFY2(restoredDb.open(restored, &error), qPrintable(error));
        QCOMPARE(restoredDb.schemaVersion(), 8);
        QCOMPARE(restoredDb.deviceId(), oldDevice);
        QCOMPARE(v8OriginLogSnapshot(restoredDb), oldLog);
        QCOMPARE(businessSnapshot(restoredDb, &error), oldBusiness);

        db.close();
        // New V9 data must prevent a rollback from overwriting it.
        const auto refused = V9Migration::rollback(live, options.dataDirectory, migrated.postFingerprint, &error);
        QCOMPARE(refused.reason, V9Migration::Reason::NewDataPresent);
        QCOMPARE(Database::schemaVersionOf(live), 9);
    }

    void v9MigrationSuccessfulRollbackBeforeNewData()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-rollback"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        QString oldDevice;
        QStringList oldBusiness;
        QStringList oldLog;
        {
            Database db;
            QVERIFY2(db.open(live, &error), qPrintable(error));
            oldDevice = db.deviceId();
            oldLog = v8OriginLogSnapshot(db);
            oldBusiness = businessSnapshot(db, &error);
        }
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-rollback"_s);
        options.baseline.groupId = u"group-m2-rollback"_s;
        options.baseline.historyId = u"history-m2-rollback"_s;
        const V9Migration::Result migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        db.close();
        const auto rolledBack = V9Migration::rollback(live, options.dataDirectory, migrated.postFingerprint, &error);
        QVERIFY2(rolledBack.ok, qPrintable(rolledBack.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        Database restored;
        QVERIFY2(restored.open(live, &error), qPrintable(error));
        QCOMPARE(restored.deviceId(), oldDevice);
        QCOMPARE(v8OriginLogSnapshot(restored), oldLog);
        QCOMPARE(businessSnapshot(restored, &error), oldBusiness);
    }

    void v9MigrationRefusesActiveSyncAndV9Input()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-guard"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        QVERIFY(db.setMeta(SyncCoordinator::StateKey,
                           SyncCoordinator::stateName(SyncCoordinator::State::SyncingNextcloud)));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-guard"_s);
        options.baseline.groupId = u"group-guard"_s;
        options.baseline.historyId = u"history-guard"_s;
        const auto blocked = V9Migration::migrate(db, options);
        QCOMPARE(blocked.reason, V9Migration::Reason::ProtectedState);
        QCOMPARE(db.schemaVersion(), 8);
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        QVERIFY(db.setMeta(SyncCoordinator::StateKey, QString()));

        Database v9;
        QVERIFY2(DatabaseTestAccess::openV9(v9, QDir(fixture->dir).filePath(u"already-v9.db"_s), true, &error),
                 qPrintable(error));
        const auto wrong = V9Migration::migrate(v9, options);
        QCOMPARE(wrong.reason, V9Migration::Reason::WrongSchema);
    }

    void v9MigrationKeepsWalChanges()
    {
        const QString dir = file(u"m2-migration-wal"_s);
        QVERIFY(QDir().mkpath(dir));
        const QString live = QDir(dir).filePath(u"live.db"_s);
        Database db;
        QVERIFY(db.open(live));
        QSqlQuery pragma(db.connection());
        QVERIFY(pragma.exec(u"PRAGMA wal_autocheckpoint = 0"_s));
        pragma.finish();
        Store store(&db);
        const QString text(200 * 1024, QChar(u'w'));
        const QString student = store.create(u"student"_s, {
            { u"surname"_s, u"WAL-M2"_s }, { u"forename"_s, u"Nur im WAL"_s }, { u"notes"_s, text },
        });
        QVERIFY(!student.isEmpty());
        QVERIFY(QFileInfo(live + u"-wal"_s).size() > 0);

        V9Migration::Options options;
        options.dataDirectory = QDir(dir).filePath(u"migration"_s);
        options.baseline.groupId = u"group-wal"_s;
        options.baseline.historyId = u"history-wal"_s;
        const auto migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        QCOMPARE(db.schemaVersion(), 9);
        Store v9Store(&db);
        const QList<QVariantMap> rows = v9Store.select(u"student"_s, u"surname = ?"_s, { u"WAL-M2"_s });
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().value(u"notes"_s).toString().size(), text.size());
        db.close();

        const auto rolledBack = V9Migration::rollback(live, options.dataDirectory, migrated.postFingerprint, nullptr);
        QVERIFY2(rolledBack.ok, qPrintable(rolledBack.error));
        Database restored;
        QVERIFY(restored.open(live));
        Store restoredStore(&restored);
        const QList<QVariantMap> restoredRows =
            restoredStore.select(u"student"_s, u"surname = ?"_s, { u"WAL-M2"_s });
        QCOMPARE(restoredRows.size(), 1);
        QCOMPARE(restoredRows.first().value(u"notes"_s).toString().size(), text.size());
    }

    void v9MigrationRecoveryAfterInjectedFailures()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-recovery"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));

        // Failure after the archive: the live V8 database is untouched.
        const QString live1 = QDir(fixture->dir).filePath(u"live1.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live1, &error), qPrintable(error));
        Database db1;
        QVERIFY2(db1.open(live1, &error), qPrintable(error));
        V9Migration::Options options1;
        options1.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover1"_s);
        options1.baseline.groupId = u"group-recover"_s;
        options1.baseline.historyId = u"history-recover"_s;
        options1.failPoint = V9Migration::FailPoint::AfterArchive;
        const auto failed1 = V9Migration::migrate(db1, options1);
        QCOMPARE(failed1.reason, V9Migration::Reason::InjectedFailure);
        QCOMPARE(db1.schemaVersion(), 8);
        db1.close();
        const auto recovered1 = V9Migration::recover(live1, options1.dataDirectory, &error);
        QVERIFY2(recovered1.ok, qPrintable(error));
        QCOMPARE(Database::schemaVersionOf(live1), 8);
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options1.dataDirectory)));

        // Failure after the V9 schema open: recovery restores the verified V8 archive.
        const QString live2 = QDir(fixture->dir).filePath(u"live2.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live2, &error), qPrintable(error));
        Database db2;
        QVERIFY2(db2.open(live2, &error), qPrintable(error));
        V9Migration::Options options2;
        options2.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover2"_s);
        options2.baseline.groupId = u"group-recover"_s;
        options2.baseline.historyId = u"history-recover"_s;
        options2.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed2 = V9Migration::migrate(db2, options2);
        QCOMPARE(failed2.reason, V9Migration::Reason::InjectedFailure);
        db2.close();
        const auto recovered2 = V9Migration::recover(live2, options2.dataDirectory, &error);
        QVERIFY2(recovered2.ok, qPrintable(error));
        QCOMPARE(Database::schemaVersionOf(live2), 8);

        // Failure after the initializer committed but before the active journal:
        // recovery recognizes the active V9 context and preserves the migration.
        const QString live3 = QDir(fixture->dir).filePath(u"live3.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live3, &error), qPrintable(error));
        Database db3;
        QVERIFY2(db3.open(live3, &error), qPrintable(error));
        V9Migration::Options options3;
        options3.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover3"_s);
        options3.baseline.groupId = u"group-recover"_s;
        options3.baseline.historyId = u"history-recover"_s;
        options3.failPoint = V9Migration::FailPoint::AfterInitializer;
        const auto failed3 = V9Migration::migrate(db3, options3);
        QCOMPARE(failed3.reason, V9Migration::Reason::InjectedFailure);
        db3.close();
        const auto recovered3 = V9Migration::recover(live3, options3.dataDirectory, &error);
        QVERIFY2(recovered3.ok, qPrintable(error));
        QCOMPARE(Database::schemaVersionOf(live3), 9);
        Database check3;
        QVERIFY2(DatabaseTestAccess::openV9(check3, live3, true, &error), qPrintable(error));
        const V9HistoryContextProvider::Result context3 = V9HistoryContextProvider::read(check3);
        QVERIFY2(context3.loaded, qPrintable(context3.error));
        QCOMPARE(context3.context.state, V9HistoryGate::State::V9Active);
    }

    void v9BaselineRejectsOldOriginsInActiveSync()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-baseline-old-origin"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString work = QDir(fixture->dir).filePath(u"work-old-origin.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, work, &error), qPrintable(error));

        Database db;
        QVERIFY2(DatabaseTestAccess::openV9(db, work, true, &error), qPrintable(error));
        V9BaselineInitializer::Options options;
        options.groupId = u"group-baseline"_s;
        options.historyId = u"history-baseline"_s;
        const auto init = V9BaselineInitializer::initialize(db, fixture->proof, options);
        QVERIFY2(init.ok, qPrintable(init.error));

        Store store(&db);
        Change old = v9GateChange(fixture->oldDevice, 1);
        old.schema = 9;
        QCOMPARE(store.applyRemote({ old }), 1);

        MemoryFolder remote;
        const QByteArray key(32, 'O');
        V9SyncWorker worker(&store, &remote, key,
                            { options.groupId, options.historyId, init.baselineId });
        const V9SyncWorker::Result result = worker.sync();
        QVERIFY(result.status == V9SyncWorker::Status::Rejected);
        QVERIFY(result.reason == V9SyncWorker::Reason::UnexpectedOrigin);
        QCOMPARE(result.uploadedBatches, 0);
        QVERIFY(remote.files.isEmpty());

        const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(db);
        QVERIFY2(context.loaded, qPrintable(context.error));
        QVERIFY(context.context.closedV8Origins.contains(fixture->oldDevice));
        V9HistoryGate::Packet packet;
        packet.formatVersion = V9HistoryGate::FormatVersion;
        packet.schemaVersion = V9HistoryGate::SchemaVersion;
        packet.groupId = options.groupId;
        packet.historyId = options.historyId;
        packet.baselineId = init.baselineId;
        packet.changes = { v9GateChange(fixture->oldDevice, 1) };
        const V9HistoryGate::Result gate = V9HistoryGate::check(context.context, packet);
        QVERIFY(!gate.accepted);
        QCOMPARE(gate.reason, V9HistoryGate::Reason::ClosedV8Origin);
    }

    void v9BaselineTwoDevicesConverge()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-baseline-two-devices"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString workA = QDir(fixture->dir).filePath(u"work-a.db"_s);
        const QString workB = QDir(fixture->dir).filePath(u"work-b.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, workA, &error), qPrintable(error));
        QVERIFY2(makeV8WorkCopy(fixture->source, workB, &error), qPrintable(error));

        Database a, b;
        QVERIFY2(DatabaseTestAccess::openV9(a, workA, true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, workB, true, &error), qPrintable(error));
        QCOMPARE(a.deviceId(), fixture->oldDevice);
        QCOMPARE(b.deviceId(), fixture->oldDevice);

        const QString newA = newId();
        const QString newB = newId();
        V9BaselineInitializer::Options common;
        common.groupId = u"group-baseline"_s;
        common.historyId = u"history-baseline"_s;
        common.activeOrigins = { newA, newB };
        V9BaselineInitializer::Options optionsA = common;
        optionsA.newDeviceId = newA;
        V9BaselineInitializer::Options optionsB = common;
        optionsB.newDeviceId = newB;
        const auto initA = V9BaselineInitializer::initialize(a, fixture->proof, optionsA);
        const auto initB = V9BaselineInitializer::initialize(b, fixture->proof, optionsB);
        QVERIFY2(initA.ok, qPrintable(initA.error));
        QVERIFY2(initB.ok, qPrintable(initB.error));
        QCOMPARE(initA.v8BaselineHash, initB.v8BaselineHash);
        QCOMPARE(initA.baselineId, initB.baselineId);
        QStringList expectedActive { newA, newB };
        std::sort(expectedActive.begin(), expectedActive.end());
        QCOMPARE(initA.activeOrigins, expectedActive);
        QCOMPARE(initB.activeOrigins, expectedActive);

        const V9HistoryContextProvider::Result contextA = V9HistoryContextProvider::read(a);
        const V9HistoryContextProvider::Result contextB = V9HistoryContextProvider::read(b);
        QVERIFY2(contextA.loaded, qPrintable(contextA.error));
        QVERIFY2(contextB.loaded, qPrintable(contextB.error));
        QVERIFY(contextA.context.activeOrigins.contains(newA));
        QVERIFY(contextA.context.activeOrigins.contains(newB));
        QVERIFY(contextB.context.activeOrigins.contains(newA));
        QVERIFY(contextB.context.activeOrigins.contains(newB));

        Store sa(&a), sb(&b);
        const QByteArray key(32, 'S');
        MemoryFolder remote;
        const V9BatchTransportPayload::ExpectedContext expected {
            common.groupId, common.historyId, initA.baselineId };
        V9SyncWorker wa(&sa, &remote, key, expected);
        V9SyncWorker wb(&sb, &remote, key, expected);

        const QString studentA = sa.create(u"student"_s, { { u"surname"_s, u"Gerät A"_s } });
        QVERIFY(!studentA.isEmpty());
        QCOMPARE(sa.changesOf(newA, 0).first().seq, qint64(1));
        QCOMPARE(sa.changesOf(newA, 0).first().schema, 9);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(sb.get(u"student"_s, studentA).value(u"surname"_s).toString(), u"Gerät A"_s);

        const QString studentB = sb.create(u"student"_s, { { u"surname"_s, u"Gerät B"_s } });
        QVERIFY(!studentB.isEmpty());
        QCOMPARE(sb.changesOf(newB, 0).first().seq, qint64(1));
        QCOMPARE(sb.changesOf(newB, 0).first().schema, 9);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(sa.get(u"student"_s, studentB).value(u"surname"_s).toString(), u"Gerät B"_s);

        QStringList expectedArchive;
        for (const QString &row : fixture->oldLog)
            expectedArchive << row + u"|-1"_s;
        QCOMPARE(archivedV8LogSnapshot(a), expectedArchive);
        QCOMPARE(archivedV8LogSnapshot(b), expectedArchive);
        QCOMPARE(businessSnapshot(a, &error), businessSnapshot(b, &error));
        for (const QString &old : fixture->oldOrigins) {
            QVERIFY(sa.changesOf(old, 0).isEmpty());
            QVERIFY(sb.changesOf(old, 0).isEmpty());
        }
    }

    void v8BaselineTwoIndependentDevicesConverge()
    {
        MemoryFolder cloud;
        Database a;
        Database b;
        QString error;
        QVERIFY2(a.open(file(u"v8-baseline-independent-a.db"_s), &error), qPrintable(error));
        QVERIFY2(b.open(file(u"v8-baseline-independent-b.db"_s), &error), qPrintable(error));
        QVERIFY(a.deviceId() != b.deviceId());
        a.clock().setWallClock(&TestCore::fakeWall);
        b.clock().setWallClock(&TestCore::fakeWall);
        Store sa(&a);
        Store sb(&b);

        const QString studentA = sa.create(u"student"_s, {
            { u"surname"_s, u"Unabhaengig A"_s }, { u"forename"_s, u"Anna"_s },
        });
        QVERIFY(!studentA.isEmpty());

        // Both databases are independent V8 applications; FolderSync is the
        // normal legacy transport they use to reach one shared state.
        FolderSync fa(&sa, &cloud);
        FolderSync fb(&sb, &cloud);
        FolderSync::Status status;
        const QByteArray key = fa.unlock(u"Kontrabass 3/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        QVERIFY(!key.isEmpty());
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fb.unlock(u"Kontrabass 3/4"_s, &status), key);
        QCOMPARE(status, FolderSync::Status::Ok);
        QCOMPARE(fb.run(key, u"Tablet"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(sb.get(u"student"_s, studentA).value(u"surname"_s).toString(),
                 u"Unabhaengig A"_s);

        const QString studentB = sb.create(u"student"_s, {
            { u"surname"_s, u"Unabhaengig B"_s }, { u"forename"_s, u"Bruno"_s },
        });
        QVERIFY(!studentB.isEmpty());
        QCOMPARE(fb.run(key, u"Tablet"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(sa.get(u"student"_s, studentB).value(u"surname"_s).toString(),
                 u"Unabhaengig B"_s);

        // Changes from both origins travel in both directions.
        QVERIFY(sa.update(u"student"_s, studentB, { { u"phone"_s, u"01234"_s } }));
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fb.run(key, u"Tablet"_s, nullptr), FolderSync::Status::Ok);
        QVERIFY(sb.update(u"student"_s, studentA, { { u"email"_s, u"anna@example.org"_s } }));
        QCOMPARE(fb.run(key, u"Tablet"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fb.run(key, u"Tablet"_s, nullptr), FolderSync::Status::Ok);

        QCOMPARE(sa.versionVector(), sb.versionVector());
        QVERIFY(sa.versionVector().contains(a.deviceId()));
        QVERIFY(sa.versionVector().contains(b.deviceId()));
        QCOMPARE(businessSnapshot(a, &error), businessSnapshot(b, &error));

        const auto baselineA = V9Baseline::capture(sa, &error);
        const auto baselineB = V9Baseline::capture(sb, &error);
        QVERIFY2(baselineA.has_value(), qPrintable(error));
        QVERIFY2(baselineB.has_value(), qPrintable(error));
        QCOMPARE(baselineA->schemaVersion, 8);
        QCOMPARE(baselineB->schemaVersion, 8);
        QCOMPARE(baselineA->syncFormat, 2);
        QCOMPARE(baselineB->syncFormat, 2);
        QCOMPARE(baselineA->dataDigest, baselineB->dataDigest);
        QCOMPARE(baselineA->value.dataHash, baselineB->value.dataHash);
        QCOMPARE(baselineA->value.versionVectorHash, baselineB->value.versionVectorHash);
    }

    void v9BaselineRejectsInvalidProofAndStates()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-baseline-invalid-states"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        V9BaselineInitializer::Options options;
        options.groupId = u"group-baseline"_s;
        options.historyId = u"history-baseline"_s;

        const QString work = QDir(fixture->dir).filePath(u"work-invalid.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, work, &error), qPrintable(error));
        Database db;
        QVERIFY2(DatabaseTestAccess::openV9(db, work, true, &error), qPrintable(error));

        V8MigrationArchive::Result unproven = fixture->proof;
        unproven.restoreVerified = false;
        const auto missingProof = V9BaselineInitializer::initialize(db, unproven, options);
        QVERIFY(!missingProof.ok);
        QCOMPARE(missingProof.reason, V9BaselineInitializer::Reason::ArchiveProofMissing);

        V9BaselineInitializer::Options oldActive = options;
        oldActive.activeOrigins = { fixture->oldDevice };
        const auto conflict = V9BaselineInitializer::initialize(db, fixture->proof, oldActive);
        QVERIFY(!conflict.ok);
        QCOMPARE(conflict.reason, V9BaselineInitializer::Reason::ActiveOriginConflict);

        V9BaselineInitializer::Options emptyGroup = options;
        emptyGroup.groupId.clear();
        const auto invalid = V9BaselineInitializer::initialize(db, fixture->proof, emptyGroup);
        QVERIFY(!invalid.ok);
        QCOMPARE(invalid.reason, V9BaselineInitializer::Reason::InvalidOptions);

        const auto initialized = V9BaselineInitializer::initialize(db, fixture->proof, options);
        QVERIFY2(initialized.ok, qPrintable(initialized.error));
        const auto twice = V9BaselineInitializer::initialize(db, fixture->proof, options);
        QVERIFY(!twice.ok);
        QCOMPARE(twice.reason, V9BaselineInitializer::Reason::AlreadyInitialized);

        // A missing origin identity must stop the baseline before any write.
        const QString brokenWork = QDir(fixture->dir).filePath(u"work-broken-origin.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, brokenWork, &error), qPrintable(error));
        Database broken;
        QVERIFY2(DatabaseTestAccess::openV9(broken, brokenWork, true, &error), qPrintable(error));
        QString remoteOrigin;
        for (const QString &origin : fixture->oldOrigins) {
            if (origin != fixture->oldDevice) {
                remoteOrigin = origin;
                break;
            }
        }
        QVERIFY(!remoteOrigin.isEmpty());
        {
            QSqlQuery q(broken.connection());
            q.prepare(u"DELETE FROM origin WHERE id = ?"_s);
            q.addBindValue(remoteOrigin);
            QVERIFY(q.exec());
        }
        const auto brokenResult = V9BaselineInitializer::initialize(broken, fixture->proof, options);
        QVERIFY(!brokenResult.ok);
        QCOMPARE(brokenResult.reason, V9BaselineInitializer::Reason::HistoryReadFailed);
    }

    void v9BaselineFailureLeavesV8AndArchive()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-baseline-failure"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString work = QDir(fixture->dir).filePath(u"work-failure.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, work, &error), qPrintable(error));
        const QByteArray sourceBefore = contents(fixture->source);
        const QByteArray archiveBefore = contents(fixture->archivePath);

        Database db;
        QVERIFY2(DatabaseTestAccess::openV9(db, work, true, &error), qPrintable(error));
        QVERIFY(installCommitFailure(db, u"change_log"_s, u"AFTER DELETE"_s));

        V9BaselineInitializer::Options options;
        options.groupId = u"group-baseline"_s;
        options.historyId = u"history-baseline"_s;
        const auto failed = V9BaselineInitializer::initialize(db, fixture->proof, options);
        QVERIFY(!failed.ok);
        QCOMPARE(failed.reason, V9BaselineInitializer::Reason::CommitFailed);

        {
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"DROP TRIGGER fail_commit"_s));
            QVERIFY(q.exec(u"DROP TABLE commit_guard"_s));
            QVERIFY(q.exec(u"DROP TABLE commit_parent"_s));
        }
        db.close();
        QCOMPARE(contents(fixture->source), sourceBefore);
        QCOMPARE(contents(fixture->archivePath), archiveBefore);

        Database reopened;
        QVERIFY2(DatabaseTestAccess::openV9(reopened, work, true, &error), qPrintable(error));
        QCOMPARE(v8OriginLogSnapshot(reopened), fixture->oldLog);
        QVERIFY(!reopened.connection().tables().contains(u"v8_change_archive"_s));
        QCOMPARE(reopened.meta(u"v9_state"_s), QString());
    }

    void legacySyncGuardBlocksV9AndTransitionStates()
    {
        QString error;

        const auto expectWifiClientBlocked = [&](Store &store, Database &db, const QStringList &before) {
            auto toServer = std::make_shared<PipeQueue>();
            auto toClient = std::make_shared<PipeQueue>();
            PipeEnd clientEnd(toServer, toClient);
            const Crypto::KeyPair keys = Crypto::x25519KeyPair();
            const WifiSync::Identity me { u"blocked-client"_s, u"Laptop"_s, keys.secretKey, keys.publicKey,
                                          u"2.0.0 (blocked)"_s };
            const WifiSync::Peer peer { u"v8-peer"_s, u"iPad"_s, Crypto::x25519KeyPair().publicKey, true,
                                        { u"old-origin"_s } };
            WifiSync::Stats stats;
            QString wifiError;
            QCOMPARE(WifiSync::sync(&clientEnd, &store, me, peer, &stats, &wifiError),
                     WifiSync::Status::V9Protected);
            QVERIFY(!wifiError.isEmpty());
            QVERIFY(toServer->frames.isEmpty());
            QCOMPARE(databaseSnapshot(db, &error), before);
        };

        const auto expectLegacyConfigBlocked = [&](FolderSync &folder, MemoryFolder &cloud, Database &db,
                                                   const QStringList &before) {
            FolderSync::Status status = FolderSync::Status::Failed;
            QVERIFY(folder.unlock(u"Neu 1/2"_s, &status).isEmpty());
            QCOMPARE(status, FolderSync::Status::V9Protected);
            QVERIFY(!folder.error().isEmpty());
            QVERIFY(cloud.files.isEmpty());
            QVERIFY(cloud.folders.isEmpty());

            status = FolderSync::Status::Failed;
            QVERIFY(folder.startOver(u"Neu 1/2"_s, &status).isEmpty());
            QCOMPARE(status, FolderSync::Status::V9Protected);
            QVERIFY(!folder.error().isEmpty());
            QVERIFY(cloud.files.isEmpty());
            QVERIFY(cloud.folders.isEmpty());
            QCOMPARE(databaseSnapshot(db, &error), before);
        };

        // An unchanged V8 database stays allowed (the normal transports are
        // covered by folderSync() and wifiPairAndSync()).
        {
            Database v8;
            QVERIFY(v8.open(file(u"guard-v8.db"_s)));
            const LegacySyncGuard::Result result = LegacySyncGuard::check(v8);
            QVERIFY2(result.allowed(), qPrintable(result.error));
            QCOMPARE(result.reason, LegacySyncGuard::Reason::None);
        }

        // A protected, initialized V9 copy is refused before any transport action.
        const auto fixture = makeBaselineFixture(u"legacy-guard-v9"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString work = QDir(fixture->dir).filePath(u"work.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, work, &error), qPrintable(error));
        {
            Database db;
            QVERIFY2(DatabaseTestAccess::openV9(db, work, true, &error), qPrintable(error));
            V9BaselineInitializer::Options options;
            options.groupId = u"group-guard"_s;
            options.historyId = u"history-guard"_s;
            const auto initialized = V9BaselineInitializer::initialize(db, fixture->proof, options);
            QVERIFY2(initialized.ok, qPrintable(initialized.error));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, {
                { u"surname"_s, u"Geschützt"_s }, { u"forename"_s, u"V9"_s },
            }).isEmpty());

            const LegacySyncGuard::Result guard = LegacySyncGuard::check(db);
            QVERIFY(!guard.allowed());
            QCOMPARE(guard.reason, LegacySyncGuard::Reason::SchemaNotV8);
            QVERIFY(!guard.error.isEmpty());

            const QStringList before = databaseSnapshot(db, &error);
            QVERIFY2(!before.isEmpty(), qPrintable(error));

            // Folder sync: no remote folder or file is created, local state stays.
            MemoryFolder cloud;
            FolderSync folder(&store, &cloud);
            QCOMPARE(folder.run(QByteArray(32, 'K'), u"Laptop"_s, nullptr), FolderSync::Status::V9Protected);
            QVERIFY(!folder.error().isEmpty());
            QVERIFY(cloud.files.isEmpty());
            QVERIFY(cloud.folders.isEmpty());
            expectLegacyConfigBlocked(folder, cloud, db, before);

            // Wi-Fi client: no frame is sent, local state stays.
            expectWifiClientBlocked(store, db, before);

            // Wi-Fi server: only a clear refusal goes out, no changes are applied.
            auto toServer2 = std::make_shared<PipeQueue>();
            auto toClient2 = std::make_shared<PipeQueue>();
            PipeEnd serverEnd(toServer2, toClient2);
            toServer2->frames.enqueue(
                QByteArray(1, '\0')
                + QJsonDocument(QJsonObject {
                      { u"v"_s, WifiSync::ProtocolVersion }, { u"kind"_s, u"sync"_s },
                      { u"id"_s, u"v8-peer"_s },
                      { u"eph"_s, QString::fromLatin1(Crypto::randomBytes(32).toBase64()) },
                  }).toJson(QJsonDocument::Compact));
            const Crypto::KeyPair serverKeys = Crypto::x25519KeyPair();
            const WifiSync::Identity serverIdentity { u"v9-server"_s, u"iPad"_s, serverKeys.secretKey,
                                                      serverKeys.publicKey, u"2.0.0 (v9)"_s };
            const WifiSync::ServeResult served =
                WifiSync::serve(&serverEnd, &store, serverIdentity, WifiSync::ServerState());
            QCOMPARE(served.status, WifiSync::Status::V9Protected);
            QCOMPARE(served.kind, WifiSync::ServeResult::Synced);
            QVERIFY(!served.error.isEmpty());
            QCOMPARE(toClient2->frames.size(), 1);
            const QByteArray refusal = toClient2->frames.dequeue();
            QVERIFY(!refusal.isEmpty());
            QCOMPARE(refusal.at(0), char(0));
            const QJsonObject refusalJson = QJsonDocument::fromJson(refusal.mid(1)).object();
            QCOMPARE(refusalJson.value(u"error"_s).toString(), u"protected"_s);
            QCOMPARE(databaseSnapshot(db, &error), before);
        }

        // Partial or conflicting transition states on a V8 database are refused too.
        auto expectBlocked = [&](const QString &name, const std::function<void(Database &)> &mark,
                                 LegacySyncGuard::Reason reason) {
            Database db;
            QVERIFY2(db.open(file(name + u".db"_s)), qPrintable(name));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, { { u"surname"_s, name } }).isEmpty());
            mark(db);

            const LegacySyncGuard::Result guard = LegacySyncGuard::check(db);
            QVERIFY2(!guard.allowed(), qPrintable(name));
            QCOMPARE(guard.reason, reason);
            const QStringList before = databaseSnapshot(db, &error);
            QVERIFY2(!before.isEmpty(), qPrintable(error));

            MemoryFolder cloud;
            FolderSync folder(&store, &cloud);
            QCOMPARE(folder.run(QByteArray(32, 'K'), u"Laptop"_s, nullptr), FolderSync::Status::V9Protected);
            QVERIFY(!folder.error().isEmpty());
            QVERIFY(cloud.files.isEmpty());
            QVERIFY(cloud.folders.isEmpty());
            expectLegacyConfigBlocked(folder, cloud, db, before);
            expectWifiClientBlocked(store, db, before);
        };

        expectBlocked(u"guard-partial-meta"_s, [](Database &db) {
            QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, u"migrating"_s));
        }, LegacySyncGuard::Reason::V9Metadata);
        expectBlocked(u"guard-archive-table"_s, [](Database &db) {
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"CREATE TABLE v8_change_archive (origin_id TEXT, seq INTEGER)"_s));
        }, LegacySyncGuard::Reason::V8ArchiveTable);
        expectBlocked(u"guard-v9-column"_s, [](Database &db) {
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"ALTER TABLE student_archive ADD COLUMN format_version INTEGER NOT NULL DEFAULT 0"_s));
        }, LegacySyncGuard::Reason::V9Column);
        expectBlocked(u"guard-missing-schema"_s, [](Database &db) {
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"DELETE FROM meta WHERE key = 'schema_version'"_s));
        }, LegacySyncGuard::Reason::MissingSchemaVersion);
    }

    void v9OldDeviceBoundaryRequiresLocalEvidence()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-boundary-local"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString oldDevice = fixture->oldDevice;
        const QString newDevice = u"0190a0b0-0000-7000-8000-0000000000e1"_s;

        const auto makeDevice = [&] {
            V9OldDeviceBoundary::Device device;
            device.deviceId = oldDevice;
            device.archive = fixture->proof;
            device.archiveAvailableOutsideDevice = true;
            device.explicitlyAccountedFor = true;
            return device;
        };
        const auto makeInput = [&] {
            V9OldDeviceBoundary::Input input;
            input.oldDevices = { makeDevice() };
            input.activeV9Origins = { newDevice };
            input.legacySyncRoot = u"Qupil"_s;
            input.v9SyncRoot = u"Qupil-Sync2"_s;
            input.v9UsesSeparateKey = true;
            input.legacyAccessEvidence = V9OldDeviceBoundary::LegacyAccessEvidence::OperatorClaim;
            return input;
        };

        const auto base = V9OldDeviceBoundary::evaluate(makeInput());
        QVERIFY(base.localEvidenceComplete);
        QVERIFY(!base.releaseAllowed);
        QVERIFY(!base.legacyAccessRevocationVerified);
        QVERIFY(base.has(V9OldDeviceBoundary::Blocker::LegacyAccessRevocationUnverified));

        const auto expectLocalBlocker =
            [&](const QString &name, const std::function<void(V9OldDeviceBoundary::Input &)> &change,
                V9OldDeviceBoundary::Blocker blocker) {
                auto input = makeInput();
                change(input);
                const auto result = V9OldDeviceBoundary::evaluate(input);
                QVERIFY2(!result.localEvidenceComplete, qPrintable(name));
                QVERIFY2(!result.releaseAllowed, qPrintable(name));
                QVERIFY2(result.has(blocker), qPrintable(name + u": "_s + result.error));
            };

        expectLocalBlocker(u"missing archive"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].archive = {};
        }, V9OldDeviceBoundary::Blocker::MissingArchive);
        expectLocalBlocker(u"not verified"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].archive.archiveVerified = false;
        }, V9OldDeviceBoundary::Blocker::ArchiveNotVerified);
        expectLocalBlocker(u"not restored"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].archive.restoreVerified = false;
        }, V9OldDeviceBoundary::Blocker::ArchiveNotRestored);
        expectLocalBlocker(u"wrong device"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].archive.header.deviceId = u"other-device"_s;
        }, V9OldDeviceBoundary::Blocker::ArchiveDeviceMismatch);
        expectLocalBlocker(u"not V8"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].archive.header.schemaVersion = 9;
        }, V9OldDeviceBoundary::Blocker::ArchiveNotV8);
        expectLocalBlocker(u"not outside"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].archiveAvailableOutsideDevice = false;
        }, V9OldDeviceBoundary::Blocker::ArchiveNotOutsideDevice);
        expectLocalBlocker(u"offline unresolved"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].offline = true;
            input.oldDevices[0].explicitlyAccountedFor = false;
        }, V9OldDeviceBoundary::Blocker::UnresolvedOfflineDevice);
        expectLocalBlocker(u"active old origin"_s, [](V9OldDeviceBoundary::Input &input) {
            input.activeV9Origins << input.oldDevices[0].deviceId;
        }, V9OldDeviceBoundary::Blocker::ActiveOldOrigin);
        expectLocalBlocker(u"same root"_s, [](V9OldDeviceBoundary::Input &input) {
            input.v9SyncRoot = input.legacySyncRoot;
        }, V9OldDeviceBoundary::Blocker::LegacyAndV9NotSeparated);
        expectLocalBlocker(u"no separate key"_s, [](V9OldDeviceBoundary::Input &input) {
            input.v9UsesSeparateKey = false;
        }, V9OldDeviceBoundary::Blocker::V9KeyNotSeparated);
        expectLocalBlocker(u"no devices"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices.clear();
        }, V9OldDeviceBoundary::Blocker::NoOldDevices);
        expectLocalBlocker(u"duplicate device"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices << input.oldDevices[0];
        }, V9OldDeviceBoundary::Blocker::DuplicateDevice);
        expectLocalBlocker(u"invalid device"_s, [](V9OldDeviceBoundary::Input &input) {
            input.oldDevices[0].deviceId = u" "_s;
        }, V9OldDeviceBoundary::Blocker::InvalidDeviceId);

        // An explicitly accounted offline device is locally ready, but the
        // external revocation still blocks the release.
        auto offline = makeInput();
        offline.oldDevices[0].offline = true;
        offline.oldDevices[0].explicitlyAccountedFor = true;
        const auto offlineResult = V9OldDeviceBoundary::evaluate(offline);
        QVERIFY(offlineResult.localEvidenceComplete);
        QVERIFY(!offlineResult.releaseAllowed);
        QVERIFY(offlineResult.has(V9OldDeviceBoundary::Blocker::LegacyAccessRevocationUnverified));
    }

    void v9OldDeviceBoundaryNeverAcceptsClaimedRevocation()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"v9-boundary-revocation"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));

        const auto makeInput = [&](V9OldDeviceBoundary::LegacyAccessEvidence evidence) {
            V9OldDeviceBoundary::Device device;
            device.deviceId = fixture->oldDevice;
            device.archive = fixture->proof;
            device.archiveAvailableOutsideDevice = true;
            device.explicitlyAccountedFor = true;
            V9OldDeviceBoundary::Input input;
            input.oldDevices = { device };
            input.activeV9Origins = { u"0190a0b0-0000-7000-8000-0000000000e2"_s };
            input.legacySyncRoot = u"Qupil"_s;
            input.v9SyncRoot = u"Qupil-Sync2"_s;
            input.v9UsesSeparateKey = true;
            input.legacyAccessEvidence = evidence;
            return input;
        };

        for (const auto evidence : { V9OldDeviceBoundary::LegacyAccessEvidence::Missing,
                                     V9OldDeviceBoundary::LegacyAccessEvidence::OperatorClaim,
                                     V9OldDeviceBoundary::LegacyAccessEvidence::SyntheticTest }) {
            const auto result = V9OldDeviceBoundary::evaluate(makeInput(evidence));
            QVERIFY(result.localEvidenceComplete);
            QVERIFY(!result.legacyAccessRevocationVerified);
            QVERIFY(!result.releaseAllowed);
            QVERIFY(result.has(V9OldDeviceBoundary::Blocker::LegacyAccessRevocationUnverified));
            QVERIFY(!result.error.isEmpty());
        }

        const auto synthetic = V9OldDeviceBoundary::evaluate(
            makeInput(V9OldDeviceBoundary::LegacyAccessEvidence::SyntheticTest));
        QVERIFY(synthetic.error.contains(u"synthetic"_s, Qt::CaseInsensitive));
    }

    void v8ArchiveRoundTripKeepsCompleteDatabase()
    {
        const QString dir = file(u"v8-archive-complete"_s);
        QVERIFY(QDir().mkpath(dir));
        const QString live = QDir(dir).filePath(u"live.db"_s);
        const QByteArray key = archiveKey('A');
        Database db;
        QVERIFY(db.open(live));
        Store store(&db);
        addCompleteV8Data(db, store, u"A"_s);

        QString snapshotError;
        const QStringList before = databaseSnapshot(db, &snapshotError);
        QVERIFY2(!before.isEmpty(), qPrintable(snapshotError));
        const QByteArray databaseBefore = contents(live);
        const QByteArray walBefore = contents(live + u"-wal"_s);
        const QString device = db.deviceId();
        const int changeCount = readOnlyValue(live, u"SELECT COUNT(*) FROM change_log"_s, &snapshotError).toInt();
        QVERIFY(changeCount > 20);

        const V8MigrationArchive::Result created = V8MigrationArchive::create(db, dir, key);
        QVERIFY2(created.ok, qPrintable(created.error));
        QVERIFY(!created.archivePath.isEmpty());
        QCOMPARE(QFileInfo(created.archivePath).absolutePath(), QFileInfo(dir).absoluteFilePath());
        QVERIFY(created.archiveLength > 0);
        QCOMPARE(created.header.deviceId, device);
        QCOMPARE(created.header.schemaVersion, 8);
        QCOMPARE(created.header.syncFormat, 2);
        QCOMPARE(created.header.blockSize, quint32(V8MigrationArchive::BlockSize));
        QCOMPARE(created.header.blockCount,
                 quint32((created.header.originalLength + V8MigrationArchive::BlockSize - 1)
                         / V8MigrationArchive::BlockSize));
        QVERIFY(created.header.blockCount >= 3);
        QVERIFY(created.header.createdUtc.isValid());
        QCOMPARE(created.header.archiveId.size(), V8MigrationArchive::ArchiveIdSize);
        QVERIFY(created.archiveVerified);
        QVERIFY(created.restoreVerified);
        QVERIFY(!QFileInfo(created.archivePath).fileName().contains(device));

        const QRegularExpression namePattern(
            u"^v8m-\\d{8}T\\d{6}Z-[0-9a-f]{32}\\.qv8a$"_s);
        QVERIFY(namePattern.match(QFileInfo(created.archivePath).fileName()).hasMatch());
        // The device id stays inside the encrypted header, not in the file name or bytes.
        QCOMPARE(contents(created.archivePath).indexOf(device.toUtf8()), qsizetype(-1));
        QCOMPARE(V8MigrationArchive::fileName(created.header.createdUtc, created.header.archiveId),
                 QFileInfo(created.archivePath).fileName());
        QVERIFY(V8MigrationArchive::fileName({}, created.header.archiveId).isEmpty());
        QVERIFY(V8MigrationArchive::fileName(created.header.createdUtc, QByteArray(15, 'x')).isEmpty());

        const V8MigrationArchive::Result checked = V8MigrationArchive::verify(created.archivePath, key);
        QVERIFY2(checked.ok, qPrintable(checked.error));
        QCOMPARE(checked.header.archiveId, created.header.archiveId);
        QCOMPARE(checked.header.deviceId, created.header.deviceId);
        QCOMPARE(checked.header.originalLength, created.header.originalLength);
        QCOMPARE(checked.header.sha256, created.header.sha256);
        QCOMPARE(checked.archiveLength, QFileInfo(created.archivePath).size());
        QVERIFY(checked.archiveVerified);
        QVERIFY(!checked.restoreVerified);

        const QString restored = QDir(dir).filePath(u"restored.db"_s);
        const V8MigrationArchive::Result restoredResult = V8MigrationArchive::restore(created.archivePath, key, restored);
        QVERIFY2(restoredResult.ok, qPrintable(restoredResult.error));
        QVERIFY(restoredResult.archiveVerified);
        QVERIFY(restoredResult.restoreVerified);
        QCOMPARE(restoredResult.restoredPath, restored);
        QCOMPARE(QFileInfo(restored).size(), qint64(created.header.originalLength));
        QCOMPARE(QCryptographicHash::hash(contents(restored), QCryptographicHash::Sha256),
                 created.header.sha256);
        QCOMPARE(Database::schemaVersionOf(restored), 8);
        QVERIFY(!QFileInfo::exists(restored + u"-wal"_s));
        QVERIFY(!QFileInfo::exists(restored + u"-shm"_s));
        QVERIFY(!QFileInfo::exists(restored + u"-journal"_s));

        QString restoredError;
        QCOMPARE(databaseSnapshotAt(restored, &restoredError), before);
        QVERIFY(!QFileInfo::exists(restored + u"-wal"_s));
        QVERIFY(!QFileInfo::exists(restored + u"-shm"_s));
        QVERIFY(!QFileInfo::exists(restored + u"-journal"_s));
        QCOMPARE(readOnlyValue(restored, u"SELECT value FROM meta WHERE key = 'device_id'"_s, &restoredError),
                 device);
        QCOMPARE(readOnlyValue(restored, u"SELECT value FROM meta WHERE key = 'schema_version'"_s,
                               &restoredError),
                 u"8"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM meta WHERE key LIKE 'v9_%'"_s,
                               &restoredError),
                 u"0"_s);
        QCOMPARE(readOnlyValue(restored,
                               u"SELECT COUNT(*) FROM meta WHERE key IN "
                               "('ask_before_joining', 'restored_from', 'restored_at')"_s,
                               &restoredError),
                 u"0"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM student WHERE deleted = 1"_s,
                               &restoredError),
                 u"1"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM change_log WHERE entity = 'future_entity'"_s,
                               &restoredError),
                 u"1"_s);
        QCOMPARE(readOnlyValue(restored,
                               u"SELECT COUNT(*) FROM change_log WHERE entity = 'student' "
                               "AND data LIKE '%future_field%'"_s,
                               &restoredError),
                 u"1"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM empty_but_valid"_s, &restoredError),
                 u"0"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM extra_unknown"_s, &restoredError),
                 u"1"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT length(payload) FROM extra_unknown"_s, &restoredError),
                 QString::number(2 * 1024 * 1024 + 123));
        QCOMPARE(readOnlyValue(restored,
                               u"SELECT COUNT(*) FROM sqlite_master WHERE type = 'index' "
                               "AND name = 'idx_extra_unknown_name'"_s,
                               &restoredError),
                 u"1"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM origin WHERE id = "
                                         "'0190a0b0-0000-7000-8000-0000000000a1'"_s,
                               &restoredError),
                 u"1"_s);
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM field_clock"_s, &restoredError),
                 readOnlyValue(live, u"SELECT COUNT(*) FROM field_clock"_s, &restoredError));
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM change_log"_s, &restoredError),
                 QString::number(changeCount));

        // The source database, including the WAL file, was not changed by archiving.
        QCOMPARE(contents(live), databaseBefore);
        QCOMPARE(contents(live + u"-wal"_s), walBefore);
        QCOMPARE(databaseSnapshot(db, &snapshotError), before);
    }

    void v8ArchiveKeepsWalChanges()
    {
        const QString dir = file(u"v8-archive-wal"_s);
        QVERIFY(QDir().mkpath(dir));
        const QString live = QDir(dir).filePath(u"live.db"_s);
        const QByteArray key = archiveKey('W');
        Database db;
        QVERIFY(db.open(live));
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"PRAGMA wal_autocheckpoint = 0"_s));
        q.finish();
        Store store(&db);
        const QString text(200 * 1024, QChar(u'x'));
        const QString student = store.create(u"student"_s, {
            { u"surname"_s, u"WAL"_s }, { u"forename"_s, u"Nur im Log"_s }, { u"notes"_s, text },
        });
        QVERIFY(!student.isEmpty());
        QVERIFY(QFileInfo(live + u"-wal"_s).size() > 0);

        QString error;
        const QStringList before = databaseSnapshot(db, &error);
        QVERIFY2(!before.isEmpty(), qPrintable(error));
        const QByteArray databaseBefore = contents(live);
        const QByteArray walBefore = contents(live + u"-wal"_s);

        const V8MigrationArchive::Result created = V8MigrationArchive::create(db, dir, key);
        QVERIFY2(created.ok, qPrintable(created.error));
        QCOMPARE(contents(live), databaseBefore);
        QCOMPARE(contents(live + u"-wal"_s), walBefore);
        QCOMPARE(databaseSnapshot(db, &error), before);

        const QString restored = QDir(dir).filePath(u"restored.db"_s);
        const V8MigrationArchive::Result restoredResult = V8MigrationArchive::restore(created.archivePath, key, restored);
        QVERIFY2(restoredResult.ok, qPrintable(restoredResult.error));
        QCOMPARE(databaseSnapshotAt(restored, &error), before);
        QCOMPARE(readOnlyValue(restored, u"SELECT length(notes) FROM student WHERE surname = 'WAL'"_s,
                               &error),
                 QString::number(text.size()));
        QCOMPARE(readOnlyValue(restored, u"SELECT COUNT(*) FROM change_log"_s, &error),
                 readOnlyValue(live, u"SELECT COUNT(*) FROM change_log"_s, &error));
    }

    void v8ArchiveCreatesIndependentArchives()
    {
        const QString dir = file(u"v8-archive-independent"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('I');
        const QDateTime at = QDateTime(QDate(2026, 12, 10), QTime(10, 0, 0), QTimeZone::UTC);

        Database a;
        QVERIFY(a.open(QDir(dir).filePath(u"a.db"_s)));
        Store sa(&a);
        QVERIFY(!sa.create(u"student"_s, { { u"surname"_s, u"Gerät A"_s } }).isEmpty());
        QString error;
        const QStringList beforeA = databaseSnapshot(a, &error);
        QVERIFY2(!beforeA.isEmpty(), qPrintable(error));

        const V8MigrationArchive::Result first = V8MigrationArchive::create(
            a, dir, key, archiveOptions(QByteArray::fromHex("00112233445566778899aabbccddeeff"), at));
        QVERIFY2(first.ok, qPrintable(first.error));
        const QByteArray firstBytes = contents(first.archivePath);
        const V8MigrationArchive::Result second = V8MigrationArchive::create(
            a, dir, key, archiveOptions(QByteArray::fromHex("ffeeddccbbaa99887766554433221100"),
                                        at.addSecs(1)));
        QVERIFY2(second.ok, qPrintable(second.error));
        QVERIFY(first.archivePath != second.archivePath);
        QCOMPARE(contents(first.archivePath), firstBytes);
        QCOMPARE(V8MigrationArchive::verify(second.archivePath, key).header.deviceId, a.deviceId());

        const V8MigrationArchive::Result randomId = V8MigrationArchive::create(a, dir, key);
        QVERIFY2(randomId.ok, qPrintable(randomId.error));
        QCOMPARE(randomId.header.archiveId.size(), V8MigrationArchive::ArchiveIdSize);
        QVERIFY(randomId.header.archiveId != first.header.archiveId);
        QVERIFY(randomId.header.archiveId != second.header.archiveId);
        QCOMPARE(contents(first.archivePath), firstBytes);

        const QString restoredA = QDir(dir).filePath(u"restored-a.db"_s);
        QVERIFY2(V8MigrationArchive::restore(second.archivePath, key, restoredA).ok, "restore A");
        QCOMPARE(databaseSnapshotAt(restoredA, &error), beforeA);

        Database b;
        QVERIFY(b.open(QDir(dir).filePath(u"b.db"_s)));
        Store sb(&b);
        QVERIFY(!sb.create(u"student"_s, { { u"surname"_s, u"Gerät B"_s } }).isEmpty());
        const QStringList beforeB = databaseSnapshot(b, &error);
        const V8MigrationArchive::Result archiveB = V8MigrationArchive::create(
            b, dir, key, archiveOptions(QByteArray::fromHex("102030405060708090a0b0c0d0e0f001"),
                                        at.addSecs(2)));
        QVERIFY2(archiveB.ok, qPrintable(archiveB.error));
        QVERIFY(archiveB.header.deviceId != first.header.deviceId);
        QCOMPARE(contents(first.archivePath), firstBytes);
        const QString restoredB = QDir(dir).filePath(u"restored-b.db"_s);
        QVERIFY2(V8MigrationArchive::restore(archiveB.archivePath, key, restoredB).ok, "restore B");
        QCOMPARE(databaseSnapshotAt(restoredB, &error), beforeB);
        QCOMPARE(readOnlyValue(restoredB, u"SELECT value FROM meta WHERE key = 'device_id'"_s, &error),
                 b.deviceId());
    }

    void v8ArchiveNeverOverwritesExistingFiles()
    {
        const QString dir = file(u"v8-archive-no-overwrite"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('N');
        const QDateTime at = QDateTime(QDate(2026, 12, 10), QTime(11, 0, 0), QTimeZone::UTC);
        const QByteArray id = QByteArray::fromHex("0123456789abcdef0123456789abcdef");

        Database db;
        QVERIFY(db.open(QDir(dir).filePath(u"live.db"_s)));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Bleibt"_s } }).isEmpty());

        const V8MigrationArchive::Result first = V8MigrationArchive::create(
            db, dir, key, archiveOptions(id, at));
        QVERIFY2(first.ok, qPrintable(first.error));
        const QByteArray before = contents(first.archivePath);
        const V8MigrationArchive::Result collision = V8MigrationArchive::create(
            db, dir, key, archiveOptions(id, at));
        QVERIFY(!collision.ok);
        QCOMPARE(collision.reason, V8MigrationArchive::Reason::ArchiveExists);
        QVERIFY(!collision.error.isEmpty());
        QCOMPARE(contents(first.archivePath), before);

        const QString target = QDir(dir).filePath(u"existing-restore.db"_s);
        QVERIFY(writeNewFile(target, QByteArrayLiteral("keep me")));
        const QByteArray targetBefore = contents(target);
        const V8MigrationArchive::Result refused = V8MigrationArchive::restore(first.archivePath, key, target);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V8MigrationArchive::Reason::TargetExists);
        QCOMPARE(contents(target), targetBefore);
        QVERIFY(!QFileInfo::exists(target + u"-wal"_s));

        const QString sidecarTarget = QDir(dir).filePath(u"sidecar-target.db"_s);
        QVERIFY(writeNewFile(sidecarTarget + u"-wal"_s, QByteArrayLiteral("foreign wal")));
        const V8MigrationArchive::Result sidecar = V8MigrationArchive::restore(first.archivePath, key, sidecarTarget);
        QVERIFY(!sidecar.ok);
        QCOMPARE(sidecar.reason, V8MigrationArchive::Reason::TargetExists);
        QVERIFY(!QFileInfo::exists(sidecarTarget));
        QCOMPARE(contents(sidecarTarget + u"-wal"_s), QByteArrayLiteral("foreign wal"));
    }

    void v8ArchiveRejectsWrongKey()
    {
        const QString dir = file(u"v8-archive-wrong-key"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('G');
        Database db;
        QVERIFY(db.open(QDir(dir).filePath(u"live.db"_s)));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Geheim"_s } }).isEmpty());
        const V8MigrationArchive::Result created = V8MigrationArchive::create(db, dir, key);
        QVERIFY2(created.ok, qPrintable(created.error));

        const QByteArray wrong = archiveKey('F');
        const V8MigrationArchive::Result checked = V8MigrationArchive::verify(created.archivePath, wrong);
        QVERIFY(!checked.ok);
        QCOMPARE(checked.reason, V8MigrationArchive::Reason::AuthenticationFailed);
        QVERIFY(checked.error.isEmpty() || !checked.error.contains(db.deviceId()));

        const QString target = QDir(dir).filePath(u"wrong-key-restore.db"_s);
        const V8MigrationArchive::Result restored = V8MigrationArchive::restore(created.archivePath, wrong, target);
        QVERIFY(!restored.ok);
        QCOMPARE(restored.reason, V8MigrationArchive::Reason::AuthenticationFailed);
        QVERIFY(!QFileInfo::exists(target));

        const QString otherDir = file(u"v8-archive-wrong-key-create"_s);
        QVERIFY(QDir().mkpath(otherDir));
        const V8MigrationArchive::Result badKey = V8MigrationArchive::create(db, otherDir, QByteArray(31, 'x'));
        QVERIFY(!badKey.ok);
        QCOMPARE(badKey.reason, V8MigrationArchive::Reason::InvalidKey);
        QCOMPARE(QDir(otherDir).entryList({ u"*.qv8a"_s }, QDir::Files).size(), 0);
        QCOMPARE(V8MigrationArchive::verify(created.archivePath, QByteArray(31, 'x')).reason,
                 V8MigrationArchive::Reason::InvalidKey);
    }

    void v8ArchiveRejectsTamperedArchives()
    {
        const QString dir = file(u"v8-archive-tampered"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('T');
        Database db;
        QVERIFY(db.open(QDir(dir).filePath(u"live.db"_s)));
        Store store(&db);
        addCompleteV8Data(db, store, u"T"_s);
        const V8MigrationArchive::Result created = V8MigrationArchive::create(db, dir, key);
        QVERIFY2(created.ok, qPrintable(created.error));
        const QByteArray original = contents(created.archivePath);
        const int dataOffset = V8MigrationArchiveTestAccess::dataOffset(original);
        QVERIFY(dataOffset > 12);
        const int record = int(V8MigrationArchive::BlockSize) + 24 + 16;
        QVERIFY(original.size() >= dataOffset + 2 * record);

        auto expectRejected = [&](const QString &name, const QByteArray &bytes,
                                  V8MigrationArchive::Reason expected) {
            const QString path = QDir(dir).filePath(name + u".qv8a"_s);
            QFile::remove(path);
            if (!writeNewFile(path, bytes)) {
                QFAIL(qPrintable(u"could not write "_s + path));
                return;
            }
            const V8MigrationArchive::Result result = V8MigrationArchive::verify(path, key);
            if (result.ok || result.reason != expected) {
                QFAIL(qPrintable(name + u": "_s + V8MigrationArchive::reasonText(result.reason)
                                 + u" ("_s + result.error + u')'));
                return;
            }
            const QString target = QDir(dir).filePath(name + u"-restore.db"_s);
            const V8MigrationArchive::Result restored = V8MigrationArchive::restore(path, key, target);
            if (restored.ok || QFileInfo::exists(target))
                QFAIL(qPrintable(name + u": incomplete restore was released"_s));
        };

        QByteArray headerTamper = original;
        headerTamper[dataOffset - 1] = char(headerTamper.at(dataOffset - 1) ^ 0x01);
        expectRejected(u"header"_s, headerTamper, V8MigrationArchive::Reason::AuthenticationFailed);

        QByteArray blockTamper = original;
        blockTamper[dataOffset + 5] = char(blockTamper.at(dataOffset + 5) ^ 0x01);
        expectRejected(u"block"_s, blockTamper, V8MigrationArchive::Reason::BlockAuthenticationFailed);

        QByteArray lastByte = original;
        lastByte[lastByte.size() - 1] = char(lastByte.at(lastByte.size() - 1) ^ 0x01);
        expectRejected(u"last-block"_s, lastByte, V8MigrationArchive::Reason::BlockAuthenticationFailed);

        expectRejected(u"truncated"_s, original.left(original.size() - 1),
                       V8MigrationArchive::Reason::Truncated);
        expectRejected(u"empty"_s, QByteArray(), V8MigrationArchive::Reason::Truncated);
        expectRejected(u"trailing"_s, original + QByteArrayLiteral("x"),
                       V8MigrationArchive::Reason::TrailingData);

        QByteArray swapped = original;
        const QByteArray firstBlock = swapped.mid(dataOffset, record);
        const QByteArray secondBlock = swapped.mid(dataOffset + record, record);
        for (int i = 0; i < record; ++i) {
            swapped[dataOffset + i] = secondBlock.at(i);
            swapped[dataOffset + record + i] = firstBlock.at(i);
        }
        expectRejected(u"swapped"_s, swapped, V8MigrationArchive::Reason::BlockAuthenticationFailed);

        QByteArray missing = original.left(dataOffset + record);
        missing += original.mid(dataOffset + 2 * record);
        expectRejected(u"missing"_s, missing, V8MigrationArchive::Reason::Truncated);

        expectRejected(u"extra-block"_s, original + QByteArray(record, '\0'),
                       V8MigrationArchive::Reason::TrailingData);

        QByteArray zeroBlock = original;
        for (int i = 0; i < record; ++i)
            zeroBlock[dataOffset + record + i] = '\0';
        expectRejected(u"zero-block"_s, zeroBlock,
                       V8MigrationArchive::Reason::BlockAuthenticationFailed);

        QByteArray magic = original;
        magic[0] = 'X';
        expectRejected(u"magic"_s, magic, V8MigrationArchive::Reason::HeaderInvalid);

        // A correctly sealed archive with a deliberately wrong total checksum.
        V8MigrationArchive::Header badHash;
        badHash.archiveId = QByteArray(V8MigrationArchive::ArchiveIdSize, '\x42');
        badHash.deviceId = db.deviceId();
        badHash.schemaVersion = 8;
        badHash.syncFormat = 2;
        badHash.createdUtc = QDateTime(QDate(2026, 12, 10), QTime(12, 0, 0), QTimeZone::UTC);
        badHash.blockSize = quint32(V8MigrationArchive::BlockSize);
        badHash.originalLength = 4096;
        badHash.blockCount = 1;
        badHash.sha256 = QByteArray(32, '\x55');
        QByteArray sqliteLike(4096, '\0');
        sqliteLike.replace(0, 16, QByteArrayLiteral("SQLite format 3\0"));
        QString buildError;
        const QByteArray wrongChecksum = V8MigrationArchiveTestAccess::build(
            badHash, sqliteLike, key, &buildError);
        QVERIFY2(!wrongChecksum.isEmpty(), qPrintable(buildError));
        expectRejected(u"checksum"_s, wrongChecksum, V8MigrationArchive::Reason::ChecksumMismatch);
    }

    void v8ArchiveRejectsInvalidHeaderBounds()
    {
        const QString dir = file(u"v8-archive-header-bounds"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('H');

        auto header = [&] {
            V8MigrationArchive::Header h;
            h.archiveId = QByteArray(V8MigrationArchive::ArchiveIdSize, '\x21');
            h.deviceId = u"0190a0b0-0000-7000-8000-0000000000b0"_s;
            h.schemaVersion = 8;
            h.syncFormat = 2;
            h.createdUtc = QDateTime(QDate(2026, 12, 10), QTime(12, 30, 0), QTimeZone::UTC);
            h.blockSize = quint32(V8MigrationArchive::BlockSize);
            h.blockCount = 1;
            h.originalLength = 1;
            h.sha256 = QByteArray(32, '\x33');
            return h;
        };
        auto expectRejected = [&](const QString &name, const QByteArray &bytes) {
            const QString path = QDir(dir).filePath(name + u".qv8a"_s);
            QFile::remove(path);
            if (!writeNewFile(path, bytes)) {
                QFAIL(qPrintable(u"could not write "_s + path));
                return;
            }
            const V8MigrationArchive::Result result = V8MigrationArchive::verify(path, key);
            if (result.ok) {
                QFAIL(qPrintable(name + u" was accepted"_s));
                return;
            }
            const QString target = QDir(dir).filePath(name + u"-restore.db"_s);
            const V8MigrationArchive::Result restored = V8MigrationArchive::restore(path, key, target);
            if (restored.ok || QFileInfo::exists(target))
                QFAIL(qPrintable(name + u": incomplete restore was released"_s));
        };
        auto rejectHeader = [&](const QString &name, const V8MigrationArchive::Header &h,
                                const QByteArray &data = {}) {
            QString error;
            const QByteArray bytes = V8MigrationArchiveTestAccess::build(h, data, key, &error);
            if (bytes.isEmpty()) {
                QFAIL(qPrintable(u"could not build header: "_s + error));
                return;
            }
            expectRejected(name, bytes);
        };

        V8MigrationArchive::Header tooLarge = header();
        tooLarge.originalLength = quint64(V8MigrationArchive::MaxArchiveBytes) + 1;
        tooLarge.blockCount = quint32((tooLarge.originalLength + V8MigrationArchive::BlockSize - 1)
                                      / V8MigrationArchive::BlockSize);
        rejectHeader(u"too-large"_s, tooLarge);

        V8MigrationArchive::Header empty = header();
        empty.originalLength = 0;
        empty.blockCount = 0;
        rejectHeader(u"empty-length"_s, empty);

        V8MigrationArchive::Header smallBlock = header();
        smallBlock.blockSize = 4096;
        rejectHeader(u"block-size"_s, smallBlock);

        V8MigrationArchive::Header wrongCount = header();
        wrongCount.blockCount = 2;
        rejectHeader(u"block-count"_s, wrongCount);

        V8MigrationArchive::Header wrongSchema = header();
        wrongSchema.schemaVersion = 9;
        rejectHeader(u"schema"_s, wrongSchema);

        V8MigrationArchive::Header wrongFormat = header();
        wrongFormat.syncFormat = 3;
        rejectHeader(u"sync-format"_s, wrongFormat);

        QString encodeError;
        const QByteArray plain = V8MigrationArchiveTestAccess::encodePlain(header(), &encodeError);
        QVERIFY2(!plain.isEmpty(), qPrintable(encodeError));
        QVERIFY(plain.size() > 82);
        expectRejected(u"trailing-header"_s,
                       V8MigrationArchiveTestAccess::wrapPlainHeader(plain + QByteArrayLiteral("x"), key));

        QByteArray badLength = plain;
        badLength[80] = char(0xff);
        badLength[81] = char(0xff);
        expectRejected(u"device-length"_s,
                       V8MigrationArchiveTestAccess::wrapPlainHeader(badLength, key));

        QByteArray longHeader(12, '\0');
        longHeader.replace(0, 4, QByteArrayLiteral("QV8A"));
        longHeader[4] = char(V8MigrationArchive::FormatVersion);
        longHeader[5] = 1;
        QDataStream longStream(&longHeader, QIODevice::ReadWrite);
        longStream.setVersion(QDataStream::Qt_6_0);
        longStream.setByteOrder(QDataStream::BigEndian);
        longStream.skipRawData(8);
        longStream << quint32(V8MigrationArchive::MaxHeaderBytes + 24 + 16 + 1);
        expectRejected(u"header-too-large"_s, longHeader);

        QByteArray shortHeader = originalPrefix(quint32(10));
        shortHeader += QByteArray(10, '\0');
        expectRejected(u"header-too-short"_s, shortHeader);

        QString validError;
        const QByteArray valid = V8MigrationArchiveTestAccess::build(header(), {}, key, &validError);
        QVERIFY2(!valid.isEmpty(), qPrintable(validError));
        QByteArray wrongOuter = valid;
        wrongOuter[4] = 2;
        expectRejected(u"outer-version"_s, wrongOuter);
    }

    void v8ArchiveRejectsWriteFailuresAndCleansUp()
    {
        const QString dir = file(u"v8-archive-write-failure"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('E');
        Database db;
        QVERIFY(db.open(QDir(dir).filePath(u"live.db"_s)));
        Store store(&db);
        addCompleteV8Data(db, store, u"E"_s);
        QString error;
        const QStringList before = databaseSnapshot(db, &error);
        const QString archiveDir = QDir(dir).filePath(u"archives"_s);
        QVERIFY(QDir().mkpath(archiveDir));

        const qint64 oldLimit = V8MigrationArchiveTestAccess::writeLimit();
        struct LimitGuard
        {
            qint64 old;
            ~LimitGuard() { V8MigrationArchiveTestAccess::setWriteLimit(old); }
        } limitGuard { oldLimit };
        V8MigrationArchiveTestAccess::setWriteLimit(300 * 1024);
        const V8MigrationArchive::Result failed = V8MigrationArchive::create(db, archiveDir, key);
        QVERIFY(!failed.ok);
        QCOMPARE(failed.reason, V8MigrationArchive::Reason::WriteFailed);
        QVERIFY(failed.archivePath.isEmpty() || !QFileInfo::exists(failed.archivePath));
        QCOMPARE(QDir(archiveDir).entryList({ u"*.qv8a"_s, u"*.tmp"_s }, QDir::Files).size(), 0);
        V8MigrationArchiveTestAccess::setWriteLimit(oldLimit);
        QCOMPARE(databaseSnapshot(db, &error), before);

        // A directory that cannot be written is refused without leaving a file.
        const QString blocked = QDir(dir).filePath(u"blocked"_s);
        QVERIFY(QDir().mkpath(blocked));
        const QFile::Permissions oldPermissions = QFile::permissions(blocked);
        QVERIFY(QFile::setPermissions(blocked, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        const bool permissionTest = !QFileInfo(blocked).isWritable();
        if (permissionTest) {
            const V8MigrationArchive::Result refused = V8MigrationArchive::create(db, blocked, key);
            QVERIFY(!refused.ok);
            QVERIFY(refused.reason == V8MigrationArchive::Reason::TempDirectoryFailed
                    || refused.reason == V8MigrationArchive::Reason::WriteFailed
                    || refused.reason == V8MigrationArchive::Reason::BackupFailed);
            QCOMPARE(QDir(blocked).entryList({ u"*.qv8a"_s }, QDir::Files).size(), 0);
        }
        QFile::setPermissions(blocked, oldPermissions);

        const V8MigrationArchive::Result missing = V8MigrationArchive::create(
            db, QDir(dir).filePath(u"does-not-exist"_s), key);
        QVERIFY(!missing.ok);
        QCOMPARE(missing.reason, V8MigrationArchive::Reason::InvalidArgument);

        Database closed;
        QVERIFY(!V8MigrationArchive::create(closed, archiveDir, key).ok);
        QCOMPARE(V8MigrationArchive::create(closed, archiveDir, key).reason,
                 V8MigrationArchive::Reason::DatabaseNotOpen);

        Database v8WithV9Meta;
        QVERIFY(v8WithV9Meta.open(QDir(dir).filePath(u"v8-v9-meta.db"_s)));
        QVERIFY(v8WithV9Meta.setMeta(u"v9_state"_s, u"blocked"_s));
        const V8MigrationArchive::Result v9MetaRefused = V8MigrationArchive::create(
            v8WithV9Meta, archiveDir, key);
        QVERIFY(!v9MetaRefused.ok);
        QCOMPARE(v9MetaRefused.reason, V8MigrationArchive::Reason::WrongSchemaVersion);
        QCOMPARE(QDir(archiveDir).entryList({ u"*.qv8a"_s }, QDir::Files).size(), 0);

        const QString v9Path = QDir(dir).filePath(u"v9-test.db"_s);
        Database v9;
        QString v9Error;
        QVERIFY2(DatabaseTestAccess::openV9(v9, v9Path, true, &v9Error), qPrintable(v9Error));
        QCOMPARE(v9.schemaVersion(), 9);
        const V8MigrationArchive::Result v9Refused = V8MigrationArchive::create(v9, archiveDir, key);
        QVERIFY(!v9Refused.ok);
        QCOMPARE(v9Refused.reason, V8MigrationArchive::Reason::WrongSchemaVersion);
        QCOMPARE(QDir(archiveDir).entryList({ u"*.qv8a"_s }, QDir::Files).size(), 0);

        // A fully readable but not an SQLite database is rejected after the restore write.
        V8MigrationArchive::Header garbageHeader;
        garbageHeader.archiveId = QByteArray(V8MigrationArchive::ArchiveIdSize, '\x61');
        garbageHeader.deviceId = db.deviceId();
        garbageHeader.schemaVersion = 8;
        garbageHeader.syncFormat = 2;
        garbageHeader.createdUtc = QDateTime(QDate(2026, 12, 10), QTime(13, 0, 0), QTimeZone::UTC);
        garbageHeader.blockSize = quint32(V8MigrationArchive::BlockSize);
        garbageHeader.originalLength = 4096;
        garbageHeader.blockCount = 1;
        QByteArray garbage(4096, '\0');
        garbage.replace(0, 16, QByteArrayLiteral("SQLite format 3\0"));
        garbageHeader.sha256 = QCryptographicHash::hash(garbage, QCryptographicHash::Sha256);
        QString buildError;
        const QByteArray archive = V8MigrationArchiveTestAccess::build(
            garbageHeader, garbage, key, &buildError);
        QVERIFY2(!archive.isEmpty(), qPrintable(buildError));
        const QString garbagePath = QDir(archiveDir).filePath(u"garbage.qv8a"_s);
        QVERIFY(writeNewFile(garbagePath, archive));
        const QString target = QDir(dir).filePath(u"garbage-restore.db"_s);
        const V8MigrationArchive::Result failedRestore = V8MigrationArchive::restore(garbagePath, key, target);
        QVERIFY(!failedRestore.ok);
        QVERIFY(failedRestore.reason == V8MigrationArchive::Reason::IntegrityCheckFailed
                || failedRestore.reason == V8MigrationArchive::Reason::SchemaMismatch
                || failedRestore.reason == V8MigrationArchive::Reason::NotSqlite);
        QVERIFY(!QFileInfo::exists(target));
        QVERIFY(!QFileInfo::exists(target + u"-wal"_s));
        QVERIFY(!QFileInfo::exists(target + u"-shm"_s));
        QVERIFY(!QFileInfo::exists(target + u"-journal"_s));
    }

    void v8ArchiveRestoreTargetIsPrivateAndLeavesSidecars()
    {
        const QString dir = file(u"v8-archive-restore-protection"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('P');
        Database db;
        QVERIFY(db.open(QDir(dir).filePath(u"live.db"_s)));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Privat"_s } }).isEmpty());
        const V8MigrationArchive::Result created = V8MigrationArchive::create(db, dir, key);
        QVERIFY2(created.ok, qPrintable(created.error));

        const QString target = QDir(dir).filePath(u"private-target.db"_s);
        bool hookCalled = false;
        QFileDevice::Permissions openedPermissions;
        V8MigrationArchiveTestAccess::setRestoreOpenedHook([&](const QString &path) {
            hookCalled = true;
            openedPermissions = QFile::permissions(path);
        });
        const V8MigrationArchive::Result restored = V8MigrationArchive::restore(created.archivePath, key, target);
        V8MigrationArchiveTestAccess::setRestoreOpenedHook({});
        QVERIFY2(restored.ok, qPrintable(restored.error));
        QVERIFY2(hookCalled, "the restore target was opened before the test hook ran");
#ifndef Q_OS_WIN
        const auto privateMask = QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup
                                 | QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther;
        QVERIFY((openedPermissions & privateMask) == QFileDevice::Permissions());
#endif

        // A sidecar created after the target was opened belongs to someone else;
        // aborting the restore must not delete it.
        const QByteArray original = contents(created.archivePath);
        const int dataOffset = V8MigrationArchiveTestAccess::dataOffset(original);
        QVERIFY(dataOffset > 12);
        QByteArray tampered = original;
        tampered[dataOffset + 5] = char(tampered.at(dataOffset + 5) ^ 0x01);
        const QString tamperedPath = QDir(dir).filePath(u"tampered-sidecar.qv8a"_s);
        QVERIFY(writeNewFile(tamperedPath, tampered));

        const QString sidecarTarget = QDir(dir).filePath(u"sidecar-abort.db"_s);
        const QString sidecar = sidecarTarget + u"-wal"_s;
        hookCalled = false;
        V8MigrationArchiveTestAccess::setRestoreOpenedHook([&](const QString &path) {
            hookCalled = true;
            QVERIFY(writeNewFile(path + u"-wal"_s, QByteArrayLiteral("foreign wal")));
        });
        const V8MigrationArchive::Result aborted = V8MigrationArchive::restore(tamperedPath, key, sidecarTarget);
        V8MigrationArchiveTestAccess::setRestoreOpenedHook({});
        QVERIFY(!aborted.ok);
        QCOMPARE(aborted.reason, V8MigrationArchive::Reason::CleanupFailed);
        QVERIFY(hookCalled);
        QVERIFY(!QFileInfo::exists(sidecarTarget));
        QCOMPARE(contents(sidecar), QByteArrayLiteral("foreign wal"));
    }

    void v8ArchiveUsesPrivateWorkDirectory()
    {
        const QString dir = file(u"v8-archive-private-work"_s);
        QVERIFY(QDir().mkpath(dir));
        const QByteArray key = archiveKey('R');
        Database db;
        QVERIFY(db.open(QDir(dir).filePath(u"live.db"_s)));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Privatbereich"_s } }).isEmpty());

        const QString privateRoot = QDir(dir).filePath(u"private-root"_s);
        QVERIFY(QDir().mkpath(privateRoot));
        QVERIFY(writeNewFile(QDir(privateRoot).filePath(u"keep.txt"_s), QByteArrayLiteral("keep")));
        V8MigrationArchive::CreateOptions options;
        options.privateDirectory = privateRoot;
        const QString archiveDir = QDir(dir).filePath(u"archives-ok"_s);
        QVERIFY(QDir().mkpath(archiveDir));
        const V8MigrationArchive::Result created = V8MigrationArchive::create(db, archiveDir, key, options);
        QVERIFY2(created.ok, qPrintable(created.error));
        QCOMPARE(contents(QDir(privateRoot).filePath(u"keep.txt"_s)), QByteArrayLiteral("keep"));
        QCOMPARE(QDir(privateRoot).entryList(QDir::AllEntries | QDir::NoDotAndDotDot),
                 QStringList { u"keep.txt"_s });

        // If the private work directory cannot be used, creation fails instead of
        // silently falling back to the system temporary directory.
        const QString blocked = QDir(dir).filePath(u"private-blocked"_s);
        QVERIFY(QDir().mkpath(blocked));
        const QFile::Permissions oldPermissions = QFile::permissions(blocked);
        QVERIFY(QFile::setPermissions(blocked, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        if (!QFileInfo(blocked).isWritable()) {
            V8MigrationArchive::CreateOptions blockedOptions;
            blockedOptions.privateDirectory = blocked;
            const QString blockedArchives = QDir(dir).filePath(u"archives-blocked"_s);
            QVERIFY(QDir().mkpath(blockedArchives));
            const V8MigrationArchive::Result refused = V8MigrationArchive::create(
                db, blockedArchives, key, blockedOptions);
            QVERIFY(!refused.ok);
            QVERIFY(refused.reason == V8MigrationArchive::Reason::TempDirectoryFailed
                    || refused.reason == V8MigrationArchive::Reason::WriteFailed);
            QCOMPARE(QDir(blockedArchives).entryList({ u"*.qv8a"_s }, QDir::Files).size(), 0);
        }
        QFile::setPermissions(blocked, oldPermissions);
    }

    static QByteArray originalPrefix(quint32 sealedLength)
    {
        QByteArray prefix(12, '\0');
        prefix.replace(0, 4, QByteArrayLiteral("QV8A"));
        prefix[4] = char(V8MigrationArchive::FormatVersion);
        prefix[5] = 1;
        QDataStream stream(&prefix, QIODevice::ReadWrite);
        stream.setVersion(QDataStream::Qt_6_0);
        stream.setByteOrder(QDataStream::BigEndian);
        stream.skipRawData(8);
        stream << sealedLength;
        return prefix;
    }

    void demoDataImports()
    {
        // Made on a Saturday: still no lessons at the weekend
        const QDate saturday = Clock::lastWeekday(QDate::currentDate(), 6);
        Clock::pretend(saturday);
        const QString folder = file(u"demo"_s);
        QString error;
        const bool written = DemoData::writeLegacyFolder(folder, u"de"_s, &error);
        Clock::pretend({});
        QVERIFY2(written, qPrintable(error));
        const QString legacy = LegacyImporter::findDatabase(folder);
        QVERIFY(!legacy.isEmpty());
        QVERIFY(!LegacyImporter::findConfig(legacy).isEmpty());

        Database db;
        QVERIFY(db.open(file(u"demo-target.db"_s)));
        Store store(&db);
        LegacyImporter importer;
        const LegacyImporter::Result r = importer.run(legacy, &store, LegacyImporter::findConfig(legacy));
        QVERIFY2(r.ok, qPrintable(r.error));
        // The full week of a teacher (string classes, single lessons, groups, ensembles)
        QVERIFY(r.students > 60);
        QVERIFY(r.lessons > 40);
        QVERIFY(r.notes > 200);
        QVERIFY(r.pieces > 15);
        QCOMPARE(r.events, 2);
        QCOMPARE(r.libraryItems, 6);
        QCOMPARE(r.skipped, 0);
        QCOMPARE(r.unparsedDates, 0);
        QVERIFY2(r.warnings.isEmpty(), qPrintable(r.warnings.join(u'\n')));

        // Lessons, regular activities and lesson notes only Monday to Friday; Tuesday is the fullest day
        const auto lessons = store.select(u"lesson"_s, u"active = 1 AND irregular = 0"_s);
        QSet<int> days;
        for (const auto &l : lessons) {
            QVERIFY2(l.value(u"weekday"_s).toInt() <= 4, qPrintable(l.value(u"name"_s).toString()));
            days.insert(l.value(u"weekday"_s).toInt());
        }
        QVERIFY(days == (QSet<int> { 0, 1, 2, 3, 4 }));
        for (int day = 0; day < 5; ++day)
            QVERIFY(store.select(u"lesson"_s, u"active = 1 AND irregular = 0 AND weekday = ?"_s, { day }).size() >= 8);
        // Tuesday (the day of the screenshots) still has Lena's lesson at 14:00
        QCOMPARE(store.select(u"lesson"_s, u"active = 1 AND weekday = 1 AND start_time = '14:00'"_s).size(), 1);

        // Notes of every kind: one line, blocks, a long practice programme; reminders at
        // the start and at students; plans for coming lessons
        const auto notes = store.select(u"note"_s);
        QVERIFY(std::any_of(notes.cbegin(), notes.cend(), [](const QVariantMap &n) {
            return !n.value(u"content"_s).toString().contains(u'\n'); }));
        QVERIFY(std::any_of(notes.cbegin(), notes.cend(), [](const QVariantMap &n) {
            return n.value(u"content"_s).toString().contains(u"\n\n"_s); }));
        QVERIFY(std::any_of(notes.cbegin(), notes.cend(), [](const QVariantMap &n) {
            return n.value(u"content"_s).toString().count(u'\n') > 20; }));
        QVERIFY(store.select(u"reminder"_s, u"mode = 0"_s).size() >= 3);
        QVERIFY(store.select(u"reminder"_s, u"mode = 2"_s).size() >= 10);
        const int plans = DemoData::addPlans(folder, &store);
        QCOMPARE(plans, store.select(u"plan"_s).size());
        QVERIFY(plans >= 12);
        for (const auto &a : store.select(u"activity"_s, u"continuous = 1"_s))
            QVERIFY(a.value(u"weekday"_s).toInt() <= 4);
        for (const auto &n : store.select(u"note"_s)) {
            const QDate date = QDate::fromString(n.value(u"date"_s).toString(), Qt::ISODate);
            QVERIFY2(date.isValid() && date.dayOfWeek() <= 5, qPrintable(n.value(u"date"_s).toString()));
            QVERIFY(date < saturday);
        }
        for (const auto &m : store.select(u"membership"_s)) {
            const QDate start = QDate::fromString(m.value(u"start_date"_s).toString(), Qt::ISODate);
            QVERIFY(start.dayOfWeek() <= 5);
        }

        // The next event has a programme incl. the external piece
        const auto upcoming = store.select(u"event"_s, u"state = 0"_s);
        QCOMPARE(upcoming.size(), 1);
        const auto programme = store.select(u"event_item"_s, u"event_id = ?"_s, { upcoming.first().value(u"id"_s) });
        QVERIFY(programme.size() >= 3);
        QCOMPARE(std::count_if(programme.cbegin(), programme.cend(),
                               [](const QVariantMap &m) { return !m.value(u"external_id"_s).toString().isEmpty(); }), 1);

        // English variant has English names
        const QString en = file(u"demo-en"_s);
        QVERIFY(DemoData::writeLegacyFolder(en, u"en"_s));
        QString count;
        QCOMPARE(Database::detectFormat(LegacyImporter::findDatabase(en), &count), 1);
        QCOMPARE(count.toInt(), r.students);
    }

    void crypto()
    {
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QByteArray sealed = Crypto::seal(key, "Notiz", "ad");
        QCOMPARE(Crypto::open(key, sealed, "ad").value_or(QByteArray()), QByteArray("Notiz"));
        QVERIFY(!Crypto::open(key, sealed, "other ad"));                     // wrong context
        QVERIFY(!Crypto::open(Crypto::randomBytes(32), sealed, "ad"));        // wrong key
        QByteArray tampered = sealed;
        tampered[tampered.size() - 1] = char(tampered.at(tampered.size() - 1) ^ 1);
        QVERIFY(!Crypto::open(key, tampered, "ad"));
        QVERIFY(Crypto::seal(key, "x") != Crypto::seal(key, "x"));           // random nonces

        const Crypto::KdfParams fast { 64, 1 };
        const QByteArray salt = Crypto::randomBytes(Crypto::SaltSize);
        QCOMPARE(Crypto::deriveKey(u"Geige"_s, salt, fast), Crypto::deriveKey(u"Geige"_s, salt, fast));
        QVERIFY(Crypto::deriveKey(u"Geige"_s, salt, fast) != Crypto::deriveKey(u"geige"_s, salt, fast));

        const auto a = Crypto::x25519KeyPair();
        const auto b = Crypto::x25519KeyPair();
        QCOMPARE(Crypto::x25519Shared(a.secretKey, b.publicKey), Crypto::x25519Shared(b.secretKey, a.publicKey));
    }

    void folderSync()
    {
        MemoryFolder cloud;
        Database a, b, c;
        QVERIFY(a.open(file(u"fs-a.db"_s)) && b.open(file(u"fs-b.db"_s)) && c.open(file(u"fs-c.db"_s)));
        a.clock().setWallClock(&TestCore::fakeWall);
        b.clock().setWallClock(&TestCore::fakeWall);
        c.clock().setWallClock(&TestCore::fakeWall);
        Store sa(&a), sb(&b), sc(&c);
        const QString lena = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });

        // First device sets up the folder
        FolderSync fa(&sa, &cloud);
        fa.setAppVersion(u"2.0.0 (laptop1)"_s);
        QCOMPARE(fa.isSetUp().value_or(true), false);
        FolderSync::Status status;
        const QByteArray keyA = fa.unlock(u"Bratsche 4/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        QCOMPARE(fa.run(keyA, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QVERIFY(cloud.files.contains(u"Qupil/key.json"_s));
        // Nothing readable on the server
        for (auto it = cloud.files.cbegin(); it != cloud.files.cend(); ++it)
            QVERIFY(!it.value().contains("Muster"));

        // Second device: wrong password, then the right one
        FolderSync fb(&sb, &cloud);
        QCOMPARE(fb.isSetUp().value_or(false), true);
        QVERIFY(fb.unlock(u"falsch"_s, &status).isEmpty());
        QCOMPARE(status, FolderSync::Status::WrongPassword);
        const QByteArray keyB = fb.unlock(u"Bratsche 4/4"_s, &status);
        QCOMPARE(keyB, keyA);
        FolderSync::Stats stats;
        QCOMPARE(fb.run(keyB, u"iPad"_s, &stats), FolderSync::Status::Ok);
        QVERIFY(stats.applied > 0);
        // The other devices with their Qupil: a device that is behind can be told
        QCOMPARE(stats.devices.size(), 1);
        QCOMPARE(stats.devices.first().name, u"Laptop"_s);
        QCOMPARE(stats.devices.first().id, a.deviceId());
        QCOMPARE(stats.devices.first().app, u"2.0.0 (laptop1)"_s);
        QCOMPARE(stats.devices.first().schema, Schema::Version);
        // Which devices have changes in the folder (to recognise the same data)
        QCOMPARE(fb.origins().value_or(QStringList()), QStringList { a.deviceId() });
        QCOMPARE(sb.get(u"student"_s, lena).value(u"forename"_s).toString(), u"Lena"_s);

        // A device file that is no longer needed (an earlier id, removed by hand) goes;
        // the device's changes stay. A device still in use writes it again
        const QString laptopFile = u"Qupil/devices/"_s + a.deviceId() + u".bin"_s;
        const int filesBefore = cloud.files.size();
        fb.setDevicesToRemove({ a.deviceId(), b.deviceId(), u"0190a0b0-dead-7000-8000-000000000000"_s });
        FolderSync::Stats removed;
        QCOMPARE(fb.run(keyB, u"iPad"_s, &removed), FolderSync::Status::Ok);
        QVERIFY(!cloud.files.contains(laptopFile));
        QCOMPARE(cloud.files.size(), filesBefore - 1);   // only that file
        QVERIFY(removed.devices.isEmpty());
        // Its own id is never removed; one that is not there counts as removed
        QCOMPARE(removed.removedDevices,
                 (QStringList { a.deviceId(), u"0190a0b0-dead-7000-8000-000000000000"_s }));
        fb.setDevicesToRemove({});
        QCOMPARE(fa.run(keyA, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QVERIFY(cloud.files.contains(laptopFile));

        // Changes travel both ways
        QVERIFY(sb.update(u"student"_s, lena, { { u"phone"_s, u"0123"_s } }));
        QCOMPARE(fb.run(keyB, u"iPad"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fa.run(keyA, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(sa.get(u"student"_s, lena).value(u"phone"_s).toString(), u"0123"_s);

        // C only talks to B over Wi-Fi; B relays C's change into the folder for A
        sc.applyRemote(sb.changesSince(sc.versionVector()));
        QVERIFY(sc.update(u"student"_s, lena, { { u"email"_s, u"lena@example.org"_s } }));
        sb.applyRemote(sc.changesSince(sb.versionVector()));
        QCOMPARE(fb.run(keyB, u"iPad"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fa.run(keyA, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(sa.get(u"student"_s, lena).value(u"email"_s).toString(), u"lena@example.org"_s);
        QCOMPARE(sa.versionVector(), sb.versionVector());

        // Offline: a clear failure, nothing lost
        cloud.offline = true;
        QVERIFY(sa.update(u"student"_s, lena, { { u"notes"_s, u"offline"_s } }));
        QCOMPARE(fa.run(keyA, u"Laptop"_s, nullptr), FolderSync::Status::Failed);
        cloud.offline = false;
        QCOMPARE(fa.run(keyA, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fb.run(keyB, u"iPad"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(sb.get(u"student"_s, lena).value(u"notes"_s).toString(), u"offline"_s);

        // A starts over with a new password: the old folder is kept, B has to unlock again
        const QByteArray keyA2 = fa.startOver(u"Cello 7/8"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        QVERIFY(keyA2 != keyA);
        QVERIFY(std::any_of(cloud.files.keyBegin(), cloud.files.keyEnd(),
                            [](const QString &f) { return f.startsWith(u"Qupil-"_s) && f.endsWith(u"/key.json"_s); }));
        QCOMPARE(fa.run(keyA2, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        QCOMPARE(fb.run(keyB, u"iPad"_s, nullptr), FolderSync::Status::WrongPassword);
        const QByteArray keyB2 = fb.unlock(u"Cello 7/8"_s, &status);
        QCOMPARE(keyB2, keyA2);
        QCOMPARE(fb.run(keyB2, u"iPad"_s, nullptr), FolderSync::Status::Ok);

        // The folder was deleted on the server: the known store stays closed.
        // It must not silently become a new empty exchange area.
        for (const QString &f : cloud.files.keys())
            if (f.startsWith(u"Qupil/"_s))
                cloud.files.remove(f);
        QCOMPARE(fb.run(keyB2, u"iPad"_s, nullptr), FolderSync::Status::StoreMissing);
    }

    void mdnsMessages()
    {
        Mdns::Message m;
        m.response = true;
        Mdns::Record ptr;
        ptr.name = u"_qupil-sync._tcp.local"_s;
        ptr.type = Mdns::PTR;
        ptr.target = u"Qupil-1a2b3c4d._qupil-sync._tcp.local"_s;
        ptr.ttl = 4500;
        Mdns::Record srv;
        srv.name = ptr.target;
        srv.type = Mdns::SRV;
        srv.cacheFlush = true;
        srv.port = 47123;
        srv.target = u"qupil-1a2b3c4d.local"_s;
        Mdns::Record txt;
        txt.name = ptr.target;
        txt.type = Mdns::TXT;
        txt.txt = { "id=1a2b3c4d", "n=Geigen-iPad", "pair=1" };
        Mdns::Record a;
        a.name = srv.target;
        a.type = Mdns::A;
        a.address = QByteArray("\xC0\xA8\x01\x17", 4);
        m.answers << ptr;
        m.additional << srv << txt << a;

        const auto back = Mdns::decode(Mdns::encode(m));
        QVERIFY(back.has_value());
        QVERIFY(back->response);
        QCOMPARE(back->answers.size(), 1);
        QCOMPARE(back->additional.size(), 3);
        QCOMPARE(back->answers.at(0).target, ptr.target);
        QCOMPARE(back->additional.at(0).port, quint16(47123));
        QVERIFY(back->additional.at(0).cacheFlush);
        QCOMPARE(Mdns::txtValue(back->additional.at(1).txt, "n"), u"Geigen-iPad"_s);
        QCOMPARE(back->additional.at(2).address, a.address);
        QVERIFY(Mdns::sameName(u"_QUPIL-sync._tcp.local."_s, ptr.name));

        // A query with a compressed name, as other responders send them
        QByteArray q("\x00\x00\x00\x00\x00\x02\x00\x00\x00\x00\x00\x00", 12);
        q += QByteArray("\x0b_qupil-sync\x04_tcp\x05local\x00\x00\x0c\x80\x01", 28);
        q += QByteArray("\x05other\xc0\x0c\x00\x21\x00\x01", 12);   // other._qupil-sync._tcp.local SRV
        const auto query = Mdns::decode(q);
        QVERIFY(query.has_value());
        QCOMPARE(query->questions.size(), 2);
        QVERIFY(query->questions.at(0).unicastResponse);
        QCOMPARE(query->questions.at(1).name, u"other._qupil-sync._tcp.local"_s);
        QCOMPARE(query->questions.at(1).type, quint16(Mdns::SRV));

        // Garbage and loops are rejected, not crashed on
        QVERIFY(!Mdns::decode("abc").has_value());
        QByteArray loop("\x00\x00\x00\x00\x00\x01\x00\x00\x00\x00\x00\x00\xc0\x0c\x00\x0c\x00\x01", 18);
        QVERIFY(!Mdns::decode(loop).has_value());
    }

    void wifiPairAndSync()
    {
        using namespace WifiSync;
        auto identity = [](const QString &id, const QString &name) {
            const Crypto::KeyPair keys = Crypto::x25519KeyPair();
            return Identity { id, name, keys.secretKey, keys.publicKey, u"2.0.0 ("_s + id.left(4) + u")"_s };
        };
        const Identity laptop = identity(u"laptop-id"_s, u"Laptop"_s);
        const Identity ipad = identity(u"ipad-id"_s, u"iPad"_s);
        QCOMPARE(normalizeCode(u"482 913"_s), u"482913"_s);
        QCOMPARE(newCode().size(), 6);

        // Runs the server end in its own thread with its own connection to the file
        auto run = [this](const QString &serverDb, const Identity &server, const ServerState &state,
                          const std::function<void(FrameChannel *)> &client) {
            auto toServer = std::make_shared<PipeQueue>();
            auto toClient = std::make_shared<PipeQueue>();
            ServeResult result;
            QThread *thread = QThread::create([&, toServer, toClient] {
                PipeEnd end(toServer, toClient);
                Database db;
                db.open(file(serverDb));
                Store store(&db);
                result = serve(&end, &store, server, state);
            });
            thread->start();
            {
                PipeEnd end(toClient, toServer);
                client(&end);
            }
            thread->wait();
            delete thread;
            return result;
        };

        // The iPad shows a code, the laptop enters it
        ServerState pairing;
        pairing.pairingCode = u"482913"_s;
        pairing.hasData = true;
        pairing.history = { u"ipad-db"_s, u"cloud-device"_s };
        Peer seenByLaptop;
        Status clientStatus = Status::Failed;
        ServeResult served = run(u"w-ipad.db"_s, ipad, pairing, [&](FrameChannel *ch) {
            clientStatus = pair(ch, laptop, u"000 000"_s, false, {}, &seenByLaptop);
        });
        QCOMPARE(clientStatus, Status::WrongCode);
        QCOMPARE(served.status, Status::WrongCode);

        served = run(u"w-ipad.db"_s, ipad, pairing, [&](FrameChannel *ch) {
            clientStatus = pair(ch, laptop, u"482-913"_s, false, { u"laptop-db"_s, u"cloud-device"_s },
                                &seenByLaptop);
        });
        QCOMPARE(clientStatus, Status::Ok);
        QCOMPARE(served.status, Status::Ok);
        QCOMPARE(served.kind, ServeResult::Paired);
        QCOMPARE(seenByLaptop.id, ipad.id);
        QCOMPARE(seenByLaptop.publicKey, ipad.publicKey);
        QVERIFY(seenByLaptop.hasData);
        // Which devices are in each change log: the two have one in common (the same data)
        QCOMPARE(seenByLaptop.history, (QStringList { u"ipad-db"_s, u"cloud-device"_s }));
        QCOMPARE(served.peer.history, (QStringList { u"laptop-db"_s, u"cloud-device"_s }));
        QCOMPARE(served.peer.id, laptop.id);
        QCOMPARE(served.peer.publicKey, laptop.publicKey);
        QVERIFY(!served.peer.hasData);
        // Each tells its Qupil and database layout
        QCOMPARE(seenByLaptop.app, u"2.0.0 (ipad)"_s);
        QCOMPARE(seenByLaptop.schema, Schema::Version);
        QCOMPARE(served.peer.app, u"2.0.0 (lapt)"_s);
        QCOMPARE(served.peer.schema, Schema::Version);
        const Peer laptopOnIpad = served.peer;

        ServerState notPairing;
        served = run(u"w-ipad.db"_s, ipad, notPairing, [&](FrameChannel *ch) {
            clientStatus = pair(ch, laptop, u"482913"_s, false, {}, &seenByLaptop);
        });
        QCOMPARE(clientStatus, Status::NotPairing);

        // Data on both devices, then a sync in both directions
        QString laptopLena;
        {
            Database db;
            QVERIFY(db.open(file(u"w-laptop.db"_s)));
            Store s(&db);
            laptopLena = s.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        }
        {
            Database db;
            QVERIFY(db.open(file(u"w-ipad.db"_s)));
            Store s(&db);
            s.create(u"lesson"_s, { { u"name"_s, u"Streicherensemble"_s } });
        }
        ServerState paired;
        paired.peers << laptopOnIpad;
        Database laptopDb;
        QVERIFY(laptopDb.open(file(u"w-laptop.db"_s)));
        Store laptopStore(&laptopDb);
        Stats stats;
        served = run(u"w-ipad.db"_s, ipad, paired, [&](FrameChannel *ch) {
            clientStatus = sync(ch, &laptopStore, laptop, seenByLaptop, &stats);
        });
        QCOMPARE(clientStatus, Status::Ok);
        QCOMPARE(served.status, Status::Ok);
        QCOMPARE(served.kind, ServeResult::Synced);
        QVERIFY(stats.sent > 0 && stats.received > 0 && stats.applied > 0);
        QVERIFY(served.stats.applied > 0);
        QCOMPARE(stats.peerApp, u"2.0.0 (ipad)"_s);
        QCOMPARE(stats.peerSchema, Schema::Version);
        QCOMPARE(served.stats.peerApp, u"2.0.0 (lapt)"_s);
        QCOMPARE(served.stats.peerSchema, Schema::Version);
        QCOMPARE(laptopStore.select(u"lesson"_s).size(), 1);
        {
            Database db;
            QVERIFY(db.open(file(u"w-ipad.db"_s)));
            Store s(&db);
            QCOMPARE(s.get(u"student"_s, laptopLena).value(u"forename"_s).toString(), u"Lena"_s);
            QCOMPARE(s.versionVector(), laptopStore.versionVector());
        }

        // Nothing new: only the version vectors travel
        served = run(u"w-ipad.db"_s, ipad, paired, [&](FrameChannel *ch) {
            stats = {};
            clientStatus = sync(ch, &laptopStore, laptop, seenByLaptop, &stats);
        });
        QCOMPARE(clientStatus, Status::Ok);
        QCOMPARE(stats.sent + stats.received, 0);

        // Paused, unknown, or a key that does not fit
        ServerState paused = paired;
        paused.paused << laptop.id;
        run(u"w-ipad.db"_s, ipad, paused, [&](FrameChannel *ch) {
            clientStatus = sync(ch, &laptopStore, laptop, seenByLaptop, nullptr);
        });
        QCOMPARE(clientStatus, Status::Refused);
        run(u"w-ipad.db"_s, ipad, ServerState(), [&](FrameChannel *ch) {
            clientStatus = sync(ch, &laptopStore, laptop, seenByLaptop, nullptr);
        });
        QCOMPARE(clientStatus, Status::UnknownDevice);
        Peer impostor = seenByLaptop;
        impostor.publicKey = Crypto::x25519KeyPair().publicKey;
        served = run(u"w-ipad.db"_s, ipad, paired, [&](FrameChannel *ch) {
            clientStatus = sync(ch, &laptopStore, laptop, impostor, nullptr);
        });
        QCOMPARE(clientStatus, Status::AuthFailed);
        QCOMPARE(served.status, Status::AuthFailed);
    }

    void csvAddressBook()
    {
        // Outlook-like: commas, quotes with commas and line breaks inside, byte order mark
        const QByteArray outlook = "\xEF\xBB\xBF" "First Name,Last Name,Home Street,Birthday,Mobile Phone\r\n"
                                   "Lena,Muster,\"Musterweg 7, Hinterhaus\",12/31/2012,0170 1\r\n"
                                   "\"Tom \"\"T.\"\"\",Wagner,\"Zeile 1\nZeile 2\",31.01.2013,\r\n"
                                   ",,,,\r\n";
        Csv::Error error;
        const auto table = Csv::parse(outlook, true, &error);
        QVERIFY(table.has_value());
        QCOMPARE(table->separator, QChar(u','));
        QCOMPARE(table->headers.size(), 5);
        QCOMPARE(table->headers.first(), u"First Name"_s);
        QCOMPARE(table->rows.size(), 2);   // the empty line is left out
        QCOMPARE(table->rows.at(0).at(2), u"Musterweg 7, Hinterhaus"_s);
        QCOMPARE(table->rows.at(1).at(0), u"Tom \"T.\""_s);
        QCOMPARE(table->rows.at(1).at(2), u"Zeile 1\nZeile 2"_s);

        // German Excel: semicolons, Latin-1
        const auto german = Csv::parse("Vorname;Nachname;Stra\xDF" "e\nJ\xFC" "rgen;M\xFC" "ller;Hauptstr. 1\n", false);
        QVERIFY(german.has_value());
        QCOMPARE(german->separator, QChar(u';'));
        QCOMPARE(german->headers.at(2), u"Straße"_s);
        QCOMPARE(german->rows.at(0).at(1), u"Müller"_s);

        QVERIFY(!Csv::parse("just one column\nvalue\n", true, &error).has_value());
        QCOMPARE(error, Csv::Error::NoSeparator);

        QCOMPARE(Csv::isoDate(u"31.12.2012"_s), u"2012-12-31"_s);
        QCOMPARE(Csv::isoDate(u"2012-12-31"_s), u"2012-12-31"_s);
        QCOMPARE(Csv::isoDate(u"12/31/2012"_s), u"2012-12-31"_s);
        QCOMPARE(Csv::isoDate(u"31/12/2012"_s), u"2012-12-31"_s);
        QCOMPARE(Csv::isoDate(u"31.02.2012"_s), QString());
        QCOMPARE(Csv::isoDate(u"irgendwann"_s), QString());
    }

    void wavFiles()
    {
        Wav::Sound sound;
        sound.sampleRate = 8000;
        sound.channels = 2;
        sound.samples = { 0, 1000, -1000, 32767, -32768, 20000, 5, -5 };
        const QByteArray file = Wav::write(sound);
        QCOMPARE(file.size(), 44 + 16);
        const auto back = Wav::read(file);
        QVERIFY(back.has_value());
        QCOMPARE(back->sampleRate, 8000);
        QCOMPARE(back->channels, 2);
        QCOMPARE(back->samples, sound.samples);
        QCOMPARE(back->peak(), 32768);
        QCOMPARE(back->seconds(), 4.0 / 8000);

        // Volume: half and clipped
        const Wav::Sound half = Wav::scaled(sound, 0.5);
        QCOMPARE(half.samples.at(1), qint16(500));
        QCOMPARE(half.samples.at(4), qint16(-16384));
        QCOMPARE(Wav::scaled(sound, 2.0).samples.at(5), qint16(32767));

        // Cut after a second, fading out to silence
        Wav::Sound tone;
        tone.sampleRate = 1000;
        tone.channels = 1;
        tone.samples = QList<qint16>(3000, 10000);
        const Wav::Sound cut = Wav::trimmed(tone, 1.0);
        QCOMPARE(cut.samples.size(), 1000);
        QCOMPARE(cut.samples.first(), qint16(10000));
        QCOMPARE(cut.samples.last(), qint16(0));
        QCOMPARE(Wav::trimmed(tone, 5.0).samples.size(), 3000);

        // Mono to stereo, both channels the same; silence after it
        Wav::Sound single;
        single.sampleRate = 1000;
        single.channels = 1;
        single.samples = { 1, 2, 3 };
        const Wav::Sound both = Wav::stereo(single);
        QCOMPARE(both.channels, 2);
        QCOMPARE(both.samples, (QList<qint16> { 1, 1, 2, 2, 3, 3 }));
        QCOMPARE(Wav::stereo(both).samples, both.samples);
        const Wav::Sound tail = Wav::padded(both, 0.5);
        QCOMPARE(tail.samples.size(), 6 + 1000);
        QCOMPARE(tail.samples.last(), qint16(0));
        QCOMPARE(tail.seconds(), 0.003 + 0.5);

        // 24-bit mono with an extra chunk before the data, as audio editors write it
        QByteArray wav24 = "RIFF\0\0\0\0WAVEfmt "_ba;
        const auto le = [](QByteArray &b, quint32 v, int bytes) {
            for (int i = 0; i < bytes; ++i)
                b.append(char((v >> (8 * i)) & 0xff));
        };
        le(wav24, 16, 4);
        le(wav24, 1, 2);      // PCM
        le(wav24, 1, 2);      // mono
        le(wav24, 48000, 4);
        le(wav24, 48000 * 3, 4);
        le(wav24, 3, 2);
        le(wav24, 24, 2);
        wav24 += "LIST"_ba;
        le(wav24, 3, 4);
        wav24 += "abc\0"_ba;  // odd size + pad byte
        wav24 += "data"_ba;
        le(wav24, 6, 4);
        le(wav24, 0x123456, 3);
        le(wav24, 0xFFFF00, 3);   // -256 → top 16 bits -1
        const auto mono = Wav::read(wav24);
        QVERIFY(mono.has_value());
        QCOMPARE(mono->sampleRate, 48000);
        QCOMPARE(mono->samples, QList<qint16>({ 0x1234, -1 }));

        QVERIFY(!Wav::read("RIFF....WAVEjunk"_ba).has_value());
        QVERIFY(!Wav::read("OggS"_ba).has_value());
    }

    void lessonAlerts()
    {
        using namespace LessonAlerts;
        const QList<Lesson> lessons = {
            { 2, u"10:00"_s, u"Anna"_s },     // Wednesday
            { 2, u"10:00"_s, u"Ben"_s },      // same end: one alert
            { 0, u"9:45"_s, u"Clara"_s },     // Monday, without leading zero
            { 0, u"00:01"_s, u"Night"_s },    // alert on Sunday evening
            { 4, u"later"_s, u"Broken"_s },   // no time: ignored
        };
        const QList<Alert> alerts = weekly(lessons, 3);
        QCOMPARE(alerts.size(), 3);
        QCOMPARE(alerts.at(0).at, 9 * 60 + 42);                      // Monday 09:42
        QCOMPARE(alerts.at(1).at, 2 * kMinutesPerDay + 9 * 60 + 57); // Wednesday 09:57
        QCOMPARE(alerts.at(1).names, QStringList({ u"Anna"_s, u"Ben"_s }));
        QCOMPARE(alerts.at(2).at, kMinutesPerWeek - 2);              // Sunday 23:58
        QCOMPARE(alerts.at(2).weekday(), 6);
        QCOMPARE(alerts.at(2).minuteOfDay(), 23 * 60 + 58);

        // 2026-10-14 is a Wednesday
        const Alert wednesday = alerts.at(1);
        QCOMPARE(nextTime(wednesday, QDateTime(QDate(2026, 10, 14), QTime(8, 0))),
                 QDateTime(QDate(2026, 10, 14), QTime(9, 57)));
        QCOMPARE(nextTime(wednesday, QDateTime(QDate(2026, 10, 14), QTime(9, 57))),
                 QDateTime(QDate(2026, 10, 21), QTime(9, 57)));
        QCOMPARE(nextTime(alerts.at(2), QDateTime(QDate(2026, 10, 14), QTime(12, 0))),
                 QDateTime(QDate(2026, 10, 18), QTime(23, 58)));

        // Checked every 10 seconds: exactly one tick sees it
        const QDateTime tick(QDate(2026, 10, 14), QTime(9, 56, 55));
        QCOMPARE(due(alerts, tick, tick.addSecs(10)).size(), 1);
        QCOMPARE(due(alerts, tick.addSecs(10), tick.addSecs(20)).size(), 0);
        QCOMPARE(due(alerts, tick.addSecs(-10), tick).size(), 0);
        // Late (computer was asleep): still while the lesson runs, not after it ended
        QCOMPARE(due(alerts, tick, tick.addSecs(120)).size(), 1);
        QCOMPARE(due(alerts, tick, tick.addSecs(200)).size(), 0);

        // Order from Wednesday noon: Sunday night, Monday, next Wednesday
        const QList<Alert> next = upcoming(alerts, QDateTime(QDate(2026, 10, 14), QTime(12, 0)));
        QCOMPARE(next.at(0).at, kMinutesPerWeek - 2);
        QCOMPARE(next.at(1).at, 9 * 60 + 42);
        QCOMPARE(next.at(2).names.first(), u"Anna"_s);
    }

    void migratesSchema()
    {
        // A database of schema version 1 (before the library number) gets the new column
        const QString path = file(u"v1.db"_s);
        {
            Database db;
            QString error;
            QVERIFY2(db.open(path, &error), qPrintable(error));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"CREATE TABLE library_v1 AS SELECT id, author, title, publisher, lent_to, lent_since, deleted "
                           u"FROM library_item"_s));
            QVERIFY(q.exec(u"DROP TABLE library_item"_s));
            QVERIFY(q.exec(u"ALTER TABLE library_v1 RENAME TO library_item"_s));
            QVERIFY(q.exec(u"INSERT INTO library_item (id, author, title, publisher, lent_to, lent_since, deleted) "
                           u"VALUES ('x', 'Bach', 'Suiten', '', '', '', 0)"_s));
            QVERIFY(db.setMeta(u"schema_version"_s, u"1"_s));
            db.close();
        }
        Database db;
        QString error;
        QVERIFY2(db.open(path, &error), qPrintable(error));
        QCOMPARE(db.meta(u"schema_version"_s), QString::number(Schema::Version));
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"SELECT number, title FROM library_item WHERE id = 'x'"_s) && q.next());
        QCOMPARE(q.value(0).toInt(), 0);
        QCOMPARE(q.value(1).toString(), u"Suiten"_s);
    }

    void v8SchemaHasNoV9Columns()
    {
        const QString v8 = Schema::createStatements(8).join(u'\n');
        QCOMPARE(Schema::createStatements(), Schema::createStatements(8));
        QVERIFY(!v8.contains(u"internal_content"_s));
        QVERIFY(!v8.contains(u"format_version"_s));
        QVERIFY(!v8.contains(u"archive_revision"_s));
        QVERIFY(!v8.contains(u"archive_pair_id"_s));
        QVERIFY(!v8.contains(u"schema INTEGER NOT NULL DEFAULT -1"_s));

        const QString v9 = Schema::createStatements(9).join(u'\n');
        QVERIFY(v9.contains(u"internal_content TEXT NOT NULL DEFAULT ''"_s));
        QVERIFY(v9.contains(u"format_version INTEGER NOT NULL DEFAULT 0"_s));
        QVERIFY(v9.contains(u"archive_revision INTEGER NOT NULL DEFAULT 0"_s));
        QVERIFY(v9.contains(u"archive_pair_id TEXT NOT NULL DEFAULT ''"_s));
        QVERIFY(v9.contains(u"schema INTEGER NOT NULL DEFAULT -1"_s));
        QVERIFY(!Schema::entity(u"student_archive"_s)->hasField(u"internal_content"_s));
        QVERIFY(!Schema::entity(u"student_archive"_s)->hasField(u"format_version"_s));

        Database db;
        QVERIFY(db.open(file(u"v8-new.db"_s)));
        QCOMPARE(db.schemaVersion(), 8);
        QVERIFY(!hasColumn(db, u"student_archive"_s, u"internal_content"_s));
        QVERIFY(!hasColumn(db, u"student_archive"_s, u"format_version"_s));
        QVERIFY(!hasColumn(db, u"change_log"_s, u"schema"_s));
    }

    void refusedProtectedOpenCreatesNoDirectory()
    {
        const QString directory = file(u"refused-target"_s);
        const QString path = directory + u"/qupil.db"_s;
        Database db;
        QString error;

        QVERIFY(!DatabaseTestAccess::openV9(db, path, false, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QVERIFY(!QFileInfo::exists(directory));

        for (const int unsupported : { 7, 10 }) {
            error.clear();
            QVERIFY(!DatabaseTestAccess::openTarget(db, path, unsupported, true, &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(db.schemaVersion(), 0);
            QVERIFY(!QFileInfo::exists(directory));
        }
    }

    void v9TestSchemaHasAllColumns()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-new.db"_s), true, &error), qPrintable(error));
        QCOMPARE(db.schemaVersion(), 9);
        QCOMPARE(db.meta(u"schema_version"_s), u"9"_s);
        QVERIFY(hasColumn(db, u"student_archive"_s, u"internal_content"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"format_version"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"archive_revision"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"archive_pair_id"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"archive_content_hash"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"archive_internal_hash"_s));
        QVERIFY(hasColumn(db, u"change_log"_s, u"schema"_s));
        db.close();
        QCOMPARE(db.schemaVersion(), 0);
    }

    void v8ToV9MigrationKeepsChanges()
    {
        const QString path = file(u"v8-to-v9.db"_s);
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } })
                         .isEmpty());
            QVERIFY(!store.create(u"student_archive"_s, { { u"surname"_s, u"Muster"_s },
                                                          { u"content"_s, u"<p>alt</p>"_s } })
                         .isEmpty());
            QCOMPARE(db.schemaVersion(), 8);
        }
        Database beforeDb;
        QVERIFY(beforeDb.open(path));
        const QStringList changesBefore = changeLogSnapshot(beforeDb);
        QVERIFY(!changesBefore.isEmpty());
        beforeDb.close();

        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(error));
        QCOMPARE(db.schemaVersion(), 9);
        QCOMPARE(db.meta(u"schema_version"_s), u"9"_s);
        QCOMPARE(changeLogSnapshot(db), changesBefore);

        Store migrated(&db);
        const QList<Change> migratedChanges = migrated.changesOf(db.deviceId(), 0);
        QCOMPARE(migratedChanges.size(), changesBefore.size());
        for (const Change &change : migratedChanges)
            QCOMPARE(change.schema, Change::SchemaUnknown);

        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"SELECT schema FROM change_log"_s));
        int rows = 0;
        while (q.next()) {
            QCOMPARE(q.value(0).toInt(), -1);
            ++rows;
        }
        QCOMPARE(rows, changesBefore.size());

        QVERIFY(q.exec(u"SELECT content, internal_content, format_version FROM student_archive"_s) && q.next());
        QCOMPARE(q.value(0).toString(), u"<p>alt</p>"_s);
        QCOMPARE(q.value(1).toString(), QString());
        QCOMPARE(q.value(2).toInt(), 0);
        db.close();
        QCOMPARE(Database::schemaVersionOf(path), 9);
    }

    void v9ArchiveFieldsCatchUpFromV8Log()
    {
        const QString path = file(u"m2-v9-archive-fields.db"_s);
        QString archiveId;
        QString remoteOrigin = u"0190a0b0-0000-7000-8000-0000000000d1"_s;
        const QString packedStandard = u"PACKED_STANDARD_MARKER"_s;
        const QString packedInternal = u"PACKED_INTERNAL_MARKER"_s;
        const auto pair = StudentArchiveConsistency::make(1, packedStandard, packedInternal);
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            archiveId = store.create(u"student_archive"_s, {
                { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s },
                { u"content"_s, u"<p>ALT</p>"_s },
            });
            QVERIFY(!archiveId.isEmpty());

            Change v9;
            v9.origin = remoteOrigin;
            v9.seq = 1;
            v9.time = HybridClock::make(1'900'000'100'000, 0);
            v9.entity = u"student_archive"_s;
            v9.rowId = archiveId;
            v9.fields = {
                { u"surname"_s, u"Muster"_s }, { u"content"_s, packedStandard },
                { u"internal_content"_s, packedInternal }, { u"format_version"_s, 2 },
                { u"archive_revision"_s, pair.revision }, { u"archive_pair_id"_s, pair.pairId },
                { u"archive_content_hash"_s, pair.contentHash },
                { u"archive_internal_hash"_s, pair.internalHash },
            };
            v9.schema = Change::SchemaUnknown;
            // The existing format 2 wire format carries the unknown fields but
            // no schema origin. This is exactly what an older client receives.
            const auto wire = SyncFormat::decode(SyncFormat::encode({ v9 }));
            QVERIFY(wire.has_value());
            QCOMPARE(wire->size(), 1);
            QCOMPARE(wire->first().schema, Change::SchemaUnknown);
            QCOMPARE(wire->first().fields.value(u"internal_content"_s).toString(), packedInternal);
            QCOMPARE(store.applyRemote(*wire), 1);
            const QVariantMap v8Row = store.get(u"student_archive"_s, archiveId);
            QVERIFY(!v8Row.contains(u"internal_content"_s));
            // A V8 client keeps the unknown fields and relays them.
            const QList<Change> relay = store.changesOf(remoteOrigin, 0);
            QCOMPARE(relay.size(), 1);
            QCOMPARE(relay.first().fields.value(u"internal_content"_s).toString(), packedInternal);
            QCOMPARE(relay.first().fields.value(u"archive_pair_id"_s).toString(), pair.pairId);
        }

        Database v9;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(v9, path, true, &error), qPrintable(error));
        Store store(&v9);
        QVERIFY(store.catchUp() > 0);
        const QVariantMap row = store.get(u"student_archive"_s, archiveId);
        QCOMPARE(row.value(u"content"_s).toString(), packedStandard);
        QCOMPARE(row.value(u"internal_content"_s).toString(), packedInternal);
        QCOMPARE(row.value(u"format_version"_s).toInt(), 2);
        QCOMPARE(row.value(u"archive_pair_id"_s).toString(), pair.pairId);
        QCOMPARE(StudentArchiveConsistency::check(row).status, StudentArchiveConsistency::Status::Complete);
        QCOMPARE(store.catchUp(), 0);   // catch-up runs once
    }

    void studentArchivePairSurvivesV9Sync()
    {
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"m2-pair-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"m2-pair-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QString content = TextPack::pack(u"<p>STANDARD_PAIR</p>"_s);
        const QString internal = TextPack::pack(u"<p>INTERNAL_PAIR</p>"_s);
        const auto pair = StudentArchiveConsistency::make(1, content, internal);
        const QString id = sa.create(u"student_archive"_s, {
            { u"surname"_s, u"Paar"_s }, { u"forename"_s, u"Lena"_s },
            { u"content"_s, content }, { u"internal_content"_s, internal },
            { u"format_version"_s, 2 }, { u"archive_revision"_s, pair.revision },
            { u"archive_pair_id"_s, pair.pairId }, { u"archive_content_hash"_s, pair.contentHash },
            { u"archive_internal_hash"_s, pair.internalHash },
        });
        QVERIFY(!id.isEmpty());
        QVERIFY(sb.applyRemote(sa.changesSince(sb.versionVector())) > 0);
        const QVariantMap synced = sb.get(u"student_archive"_s, id);
        QCOMPARE(StudentArchiveConsistency::check(synced).status,
                 StudentArchiveConsistency::Status::Complete);
        QCOMPARE(synced.value(u"internal_content"_s).toString(), internal);

        // A delayed internal-only update is visibly incomplete, not a complete pair.
        QVERIFY(sa.update(u"student_archive"_s, id, { { u"internal_content"_s,
                                                       TextPack::pack(u"<p>LATE_ONLY</p>"_s) } }));
        QVERIFY(sb.applyRemote(sa.changesSince(sb.versionVector())) > 0);
        const QVariantMap mixed = sb.get(u"student_archive"_s, id);
        QCOMPARE(StudentArchiveConsistency::check(mixed).status,
                 StudentArchiveConsistency::Status::Inconsistent);
    }

    void v9BaselineStableAndDifferent()
    {
        const QString aPath = file(u"m2-baseline-a.db"_s);
        const QString bPath = file(u"m2-baseline-b.db"_s);
        const QString cPath = file(u"m2-baseline-c.db"_s);
        QString studentId;
        {
            Database db;
            QVERIFY(db.open(aPath));
            Store store(&db);
            studentId = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                       { u"forename"_s, u"Lena"_s } });
            QVERIFY(!studentId.isEmpty());
            const QString gone = store.create(u"student"_s, { { u"surname"_s, u"Weg"_s } });
            QVERIFY(!gone.isEmpty());
            QVERIFY(store.remove(u"student"_s, gone));
        }
        QVERIFY(QFile::copy(aPath, bPath));
        Database a, b;
        QString error;
        QVERIFY2(a.open(aPath, &error), qPrintable(error));
        QVERIFY2(b.open(bPath, &error), qPrintable(error));
        QVERIFY(b.resetDeviceId());
        Store sa(&a), sb(&b);
        const auto baselineA = V9Baseline::capture(sa, &error);
        const auto baselineB = V9Baseline::capture(sb, &error);
        QVERIFY2(baselineA.has_value(), qPrintable(error));
        QVERIFY2(baselineB.has_value(), qPrintable(error));
        QCOMPARE(baselineA->dataDigest, baselineB->dataDigest);
        QCOMPARE(baselineA->value.versionVectorHash, baselineB->value.versionVectorHash);

        // Device-local metadata and the local device id do not change the baseline.
        QVERIFY(b.setMeta(u"local-test-marker"_s, u"ignored"_s));
        const auto baselineB2 = V9Baseline::capture(sb, &error);
        QVERIFY(baselineB2.has_value());
        QCOMPARE(baselineA->dataDigest, baselineB2->dataDigest);

        QMap<QString, V9Baseline::Snapshot> peers;
        peers.insert(b.deviceId(), *baselineB2);
        const V9Baseline::Comparison equal = V9Baseline::preflight(
            a.deviceId(), *baselineA, peers, { a.deviceId(), b.deviceId() });
        QCOMPARE(equal.status, V9Baseline::Status::Equal);
        QVERIFY(equal.canPublishProposal());

        QSqlQuery change(b.connection());
        change.prepare(u"UPDATE student SET notes = 'changed' WHERE id = ?"_s);
        change.addBindValue(studentId);
        QVERIFY(change.exec());
        const auto changedB = V9Baseline::capture(sb, &error);
        QVERIFY(changedB.has_value());
        QVERIFY(changedB->dataDigest != baselineA->dataDigest);
        QMap<QString, V9Baseline::Snapshot> changedPeers;
        changedPeers.insert(b.deviceId(), *changedB);
        const auto different = V9Baseline::preflight(
            a.deviceId(), *baselineA, changedPeers, { a.deviceId(), b.deviceId() });
        QCOMPARE(different.status, V9Baseline::Status::Different);
        QVERIFY(!different.canPublishProposal());

        const auto missing = V9Baseline::preflight(
            a.deviceId(), *baselineA, {}, { a.deviceId(), b.deviceId() });
        QCOMPARE(missing.status, V9Baseline::Status::Missing);
        QCOMPARE(missing.missing, QStringList { b.deviceId() });

        // A non-binding attempt waits for ordinary synchronization, then retries.
        change.prepare(u"UPDATE student SET notes = '' WHERE id = ?"_s);
        change.addBindValue(studentId);
        QVERIFY(change.exec());
        const auto convergedB = V9Baseline::capture(sb, &error);
        QVERIFY(convergedB.has_value());
        QMap<QString, V9Baseline::Snapshot> convergedPeers;
        convergedPeers.insert(b.deviceId(), *convergedB);
        const auto converged = V9Baseline::preflight(
            a.deviceId(), *baselineA, convergedPeers, { a.deviceId(), b.deviceId() });
        QCOMPARE(converged.status, V9Baseline::Status::Equal);
        QVERIFY(converged.canPublishProposal());

        // Held-back changes of a newer schema are part of the synchronized state.
        QVERIFY(QFile::copy(aPath, cPath));
        Database c;
        QVERIFY2(c.open(cPath, &error), qPrintable(error));
        Store sc(&c);
        Change future;
        future.origin = u"0190a0b0-0000-7000-8000-0000000000f1"_s;
        future.seq = 1;
        future.time = HybridClock::make(1'900'000'300'000, 0);
        future.entity = u"future_entity"_s;
        future.rowId = newId();
        future.fields = { { u"payload"_s, u"future data"_s } };
        future.schema = Change::SchemaUnknown;
        QCOMPARE(sc.applyRemote({ future }), 0);
        const auto withHeldBack = V9Baseline::capture(sc, &error);
        QVERIFY(withHeldBack.has_value());
        QVERIFY(withHeldBack->dataDigest != baselineA->dataDigest);
    }

    void v9BaselineUsesRecordIds()
    {
        const QString aPath = file(u"m2-baseline-ids-a.db"_s);
        const QString bPath = file(u"m2-baseline-ids-b.db"_s);
        const QString aId = u"0190a0b0-7000-7000-8000-0000000000a1"_s;
        const QString bId = u"0190a0b0-7000-7000-8000-0000000000b1"_s;
        {
            Database a, b;
            QString error;
            QVERIFY2(a.open(aPath, &error), qPrintable(error));
            QVERIFY2(b.open(bPath, &error), qPrintable(error));
            Store sa(&a), sb(&b);
            QVariantMap fields { { u"id"_s, aId }, { u"surname"_s, u"Gleich"_s },
                                 { u"forename"_s, u"Felder"_s }, { u"notes"_s, u"gleicher Inhalt"_s } };
            QVERIFY(!sa.create(u"student"_s, fields).isEmpty());
            fields.insert(u"id"_s, bId);
            QVERIFY(!sb.create(u"student"_s, fields).isEmpty());
            const auto baselineA = V9Baseline::capture(sa, &error);
            const auto baselineB = V9Baseline::capture(sb, &error);
            QVERIFY2(baselineA.has_value(), qPrintable(error));
            QVERIFY2(baselineB.has_value(), qPrintable(error));
            QVERIFY(baselineA->dataDigest != baselineB->dataDigest);
        }
    }

    void v9BaselineSnapshotIsConsistent()
    {
        struct HookReset {
            ~HookReset() { V9Baseline::setCaptureHookForTest({}); }
        } reset;
        const QString path = file(u"m2-baseline-snapshot.db"_s);
        Database reader;
        Database writer;
        QString error;
        QVERIFY2(reader.open(path, &error), qPrintable(error));
        QVERIFY2(writer.open(path, &error), qPrintable(error));
        Store readerStore(&reader);
        Store writerStore(&writer);
        QVERIFY(!readerStore.create(u"student"_s, {
            { u"surname"_s, u"Vorher"_s }, { u"forename"_s, u"Basis"_s },
        }).isEmpty());

        const auto before = V9Baseline::capture(readerStore, &error);
        QVERIFY2(before.has_value(), qPrintable(error));

        bool hookRan = false;
        bool hookInserted = false;
        V9Baseline::setCaptureHookForTest([&] {
            hookRan = true;
            const QString id = writerStore.create(u"student"_s, {
                { u"surname"_s, u"Waehrend"_s }, { u"forename"_s, u"Aufnahme"_s },
            });
            hookInserted = !id.isEmpty();
        });
        const auto during = V9Baseline::capture(readerStore, &error);
        V9Baseline::setCaptureHookForTest({});
        QVERIFY(hookRan);
        QVERIFY(hookInserted);
        QVERIFY2(during.has_value(), qPrintable(error));

        // The capture must not mix rows from before and after the concurrent write.
        QCOMPARE(during->dataDigest, before->dataDigest);
        QCOMPARE(during->value.versionVectorHash, before->value.versionVectorHash);

        const auto after = V9Baseline::capture(readerStore, &error);
        QVERIFY2(after.has_value(), qPrintable(error));
        QVERIFY(after->dataDigest != before->dataDigest);
        QCOMPARE(writerStore.select(u"student"_s, u"surname = ?"_s, { u"Waehrend"_s }).size(), 1);
    }

    void v9MigrationHoldsCriticalLease()
    {
        struct HookReset {
            ~HookReset() { V9Migration::setTestHookForTest({}); }
        } reset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-lease"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));

        bool hookRan = false;
        bool selfGuardAllowed = false;
        bool plainGuardBlocked = false;
        bool secondCriticalBlocked = false;
        bool normalSyncBlocked = false;
        bool persistedMigrating = false;
        SyncCoordinator::Lease observed;
        V9Migration::setTestHookForTest([&](const SyncCoordinator::Lease &lease) {
            hookRan = true;
            observed = lease;
            selfGuardAllowed = LegacySyncGuard::check(db, &lease).allowed();
            plainGuardBlocked = !LegacySyncGuard::check(db).allowed();
            persistedMigrating =
                db.meta(SyncCoordinator::StateKey)
                == SyncCoordinator::stateName(SyncCoordinator::State::Migrating);
            SyncCoordinator::Lease other;
            QString hookError;
            secondCriticalBlocked =
                SyncCoordinator::instance().beginCritical(
                    SyncCoordinator::State::EpochSwitch, &other, 0, &hookError, &db)
                == SyncCoordinator::BeginResult::Blocked;
            normalSyncBlocked =
                SyncCoordinator::instance().tryBegin(
                    SyncCoordinator::Activity::Nextcloud, &other, &hookError, &db, 0)
                == SyncCoordinator::BeginResult::Blocked;
        });

        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-lease-data"_s);
        options.baseline.groupId = u"group-m2-lease"_s;
        options.baseline.historyId = u"history-m2-lease"_s;
        const V9Migration::Result migrated = V9Migration::migrate(db, options);
        V9Migration::setTestHookForTest({});
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        QVERIFY(hookRan);
        QVERIFY(observed.critical);
        QVERIFY(selfGuardAllowed);
        QVERIFY(plainGuardBlocked);
        QVERIFY(secondCriticalBlocked);
        QVERIFY(normalSyncBlocked);
        QVERIFY(persistedMigrating);
        QVERIFY(!SyncCoordinator::instance().holdsCriticalLease(
            observed, SyncCoordinator::State::Migrating));
        QCOMPARE(SyncCoordinator::instance().status().state, SyncCoordinator::State::Idle);
        QCOMPARE(db.meta(SyncCoordinator::StateKey),
                 SyncCoordinator::stateName(SyncCoordinator::State::Idle));

        // The migration did not leave a permanent critical gate behind.
        SyncCoordinator::Lease normal;
        QCOMPARE(SyncCoordinator::instance().tryBegin(
                     SyncCoordinator::Activity::Nextcloud, &normal, &error, &db, 0),
                 SyncCoordinator::BeginResult::Started);
        QVERIFY(SyncCoordinator::instance().end(normal, &db));
    }

    void v9MigrationFailureReleasesLease()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-lease-failure"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-lease-failure-data"_s);
        options.baseline.groupId = u"group-m2-lease-failure"_s;
        options.baseline.historyId = u"history-m2-lease-failure"_s;
        options.failPoint = V9Migration::FailPoint::AfterArchive;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        QCOMPARE(db.schemaVersion(), 8);
        QCOMPARE(SyncCoordinator::instance().status().state, SyncCoordinator::State::Idle);
        QCOMPARE(db.meta(SyncCoordinator::StateKey),
                 SyncCoordinator::stateName(SyncCoordinator::State::Idle));
        db.close();

        const QString live2 = QDir(fixture->dir).filePath(u"live2.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live2, &error), qPrintable(error));
        Database db2;
        QVERIFY2(db2.open(live2, &error), qPrintable(error));
        V9Migration::Options options2;
        options2.dataDirectory = QDir(fixture->dir).filePath(u"m2-lease-failure-data2"_s);
        options2.baseline.groupId = u"group-m2-lease-failure"_s;
        options2.baseline.historyId = u"history-m2-lease-failure"_s;
        options2.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed2 = V9Migration::migrate(db2, options2);
        QCOMPARE(failed2.reason, V9Migration::Reason::InjectedFailure);
        QCOMPARE(db2.schemaVersion(), 9);
        QCOMPARE(SyncCoordinator::instance().status().state, SyncCoordinator::State::Idle);
        QCOMPARE(db2.meta(SyncCoordinator::StateKey),
                 SyncCoordinator::stateName(SyncCoordinator::State::Idle));
        db2.close();
    }

    void v9MigrationAutomaticRollbackPreservesV8()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migration-auto-rollback"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-auto-rollback-data"_s);
        options.baseline.groupId = u"group-auto-rollback"_s;
        options.baseline.historyId = u"history-auto-rollback"_s;
        options.failPoint = V9Migration::FailPoint::RollbackAfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        QVERIFY2(failed.error.contains(u"rolled back"_s), qPrintable(failed.error));
        QCOMPARE(SyncCoordinator::instance().status().state, SyncCoordinator::State::Idle);
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        QVERIFY(QFileInfo::exists(failed.archivePath));
        QCOMPARE(Database::schemaVersionOf(live), 8);

        Database restored;
        QVERIFY2(restored.open(live, &error), qPrintable(error));
        QCOMPARE(restored.deviceId(), fixture->oldDevice);
        QCOMPARE(restored.meta(SyncCoordinator::StateKey),
                 SyncCoordinator::stateName(SyncCoordinator::State::Idle));
        QCOMPARE(v8OriginLogSnapshot(restored), fixture->oldLog);
        QCOMPARE(businessSnapshot(restored, &error), fixture->oldBusiness);
    }

    void v9RecoveryV9SchemaWithoutFingerprint()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-no-fingerprint"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-no-fingerprint-data"_s);
        options.baseline.groupId = u"group-recover-no-fingerprint"_s;
        options.baseline.historyId = u"history-recover-no-fingerprint"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9SchemaBeforeFingerprint;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        QVERIFY(!failed.archivePath.isEmpty());
        db.close();

        // The regular crash without new V9 data is recovered automatically
        // after a semantic comparison with the authenticated archive.
        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        Database restored;
        QVERIFY2(restored.open(live, &error), qPrintable(error));
        QCOMPARE(businessSnapshot(restored, &error), fixture->oldBusiness);
        restored.close();

        // The same window with a changed V9 database must not be overwritten.
        const QString changedLive = QDir(fixture->dir).filePath(u"live-changed.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, changedLive, &error), qPrintable(error));
        Database changed;
        QVERIFY2(changed.open(changedLive, &error), qPrintable(error));
        V9Migration::Options changedOptions = options;
        changedOptions.dataDirectory =
            QDir(fixture->dir).filePath(u"m2-recover-no-fingerprint-changed-data"_s);
        changedOptions.baseline.groupId = u"group-recover-no-fingerprint-changed"_s;
        const auto changedFailure = V9Migration::migrate(changed, changedOptions);
        QCOMPARE(changedFailure.reason, V9Migration::Reason::InjectedFailure);
        changed.close();

        Database v9;
        QVERIFY2(DatabaseTestAccess::openV9(v9, changedLive, true, &error), qPrintable(error));
        Store store(&v9);
        QVERIFY(!store.create(u"student"_s, {
            { u"surname"_s, u"NEU_VOR_SCHEMA_FINGERPRINT"_s },
            { u"forename"_s, u"Neu"_s },
        }).isEmpty());
        v9.close();

        const auto refused = V9Migration::recover(changedLive, changedOptions.dataDirectory, &error);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::RecoveryUnsafe);
        QCOMPARE(Database::schemaVersionOf(changedLive), 9);
        QVERIFY(QFileInfo::exists(V9Migration::journalPath(changedOptions.dataDirectory)));
        QVERIFY(QFileInfo::exists(changedFailure.archivePath));
        Database preserved;
        QVERIFY2(DatabaseTestAccess::openV9(preserved, changedLive, true, &error), qPrintable(error));
        Store preservedStore(&preserved);
        QCOMPARE(preservedStore.select(u"student"_s, u"surname = ?"_s,
                                       { u"NEU_VOR_SCHEMA_FINGERPRINT"_s }).size(), 1);
        preserved.close();

        // A change in a V9-only field is not visible in the V8 projection but
        // still prevents the automatic replacement.
        const QString privateLive = QDir(fixture->dir).filePath(u"live-private.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, privateLive, &error), qPrintable(error));
        Database privateDb;
        QVERIFY2(privateDb.open(privateLive, &error), qPrintable(error));
        V9Migration::Options privateOptions = options;
        privateOptions.dataDirectory =
            QDir(fixture->dir).filePath(u"m2-recover-no-fingerprint-private-data"_s);
        privateOptions.baseline.groupId = u"group-recover-no-fingerprint-private"_s;
        const auto privateFailure = V9Migration::migrate(privateDb, privateOptions);
        QCOMPARE(privateFailure.reason, V9Migration::Reason::InjectedFailure);
        privateDb.close();

        Database privateV9;
        QVERIFY2(DatabaseTestAccess::openV9(privateV9, privateLive, true, &error), qPrintable(error));
        QSqlQuery privatePick(privateV9.connection());
        QVERIFY(privatePick.exec(u"SELECT origin, seq FROM change_log LIMIT 1"_s));
        QVERIFY(privatePick.next());
        QSqlQuery privateUpdate(privateV9.connection());
        privateUpdate.prepare(u"UPDATE change_log SET schema = 9 WHERE origin = ? AND seq = ?"_s);
        privateUpdate.addBindValue(privatePick.value(0));
        privateUpdate.addBindValue(privatePick.value(1));
        QVERIFY(privateUpdate.exec());
        QSqlQuery privateVerify(privateV9.connection());
        QVERIFY(privateVerify.exec(
            u"SELECT COUNT(*) FROM change_log WHERE schema = 9"_s));
        QVERIFY(privateVerify.next());
        QCOMPARE(privateVerify.value(0).toLongLong(), qint64(1));
        privateV9.close();

        const auto privateRefused = V9Migration::recover(privateLive, privateOptions.dataDirectory, &error);
        QVERIFY(!privateRefused.ok);
        QCOMPARE(privateRefused.reason, V9Migration::Reason::RecoveryUnsafe);
        QCOMPARE(Database::schemaVersionOf(privateLive), 9);
        Database privatePreserved;
        QVERIFY2(DatabaseTestAccess::openV9(privatePreserved, privateLive, true, &error), qPrintable(error));
        QSqlQuery privateCheck(privatePreserved.connection());
        QVERIFY(privateCheck.exec(u"SELECT COUNT(*) FROM change_log WHERE schema = 9"_s));
        QVERIFY(privateCheck.next());
        QCOMPARE(privateCheck.value(0).toLongLong(), qint64(1));
    }

    void v9RecoveryWithoutFingerprintIsRepeatable()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-repeatable"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-repeatable-data"_s);
        options.baseline.groupId = u"group-recover-repeatable"_s;
        options.baseline.historyId = u"history-recover-repeatable"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9SchemaBeforeFingerprint;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        const QString hiddenArchive = failed.archivePath + u".hidden"_s;
        QVERIFY(QFile::rename(failed.archivePath, hiddenArchive));
        const auto interrupted = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!interrupted.ok);
        QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        QCOMPARE(Database::schemaVersionOf(live), 9);

        // After fixing the temporary archive problem, the same recovery must
        // still be able to perform the semantic comparison and finish.
        QVERIFY(QFile::rename(hiddenArchive, failed.archivePath));
        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        Database restored;
        QVERIFY2(restored.open(live, &error), qPrintable(error));
        QCOMPARE(businessSnapshot(restored, &error), fixture->oldBusiness);
    }

    void v9RecoveryRefusesOpenLocalConnection()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-open-connection"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-open-connection-data"_s);
        options.baseline.groupId = u"group-recovery-open-connection"_s;
        options.baseline.historyId = u"history-recovery-open-connection"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        Database held;
        QVERIFY2(DatabaseTestAccess::openV9(held, live, true, &error), qPrintable(error));
        const auto refused = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::RecoveryUnsafe);
        QVERIFY(refused.error.contains(u"open"_s));
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        held.close();

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoveryBlocksSecondProcessAndStoreWrite()
    {
        RecoveryHooksReset hooksReset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-second-process"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-second-process-data"_s);
        options.baseline.groupId = u"group-recovery-second-process"_s;
        options.baseline.historyId = u"history-recovery-second-process"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QProcess helper;
        helper.start(walWriterPath(), { live, u"--hold"_s });
        QVERIFY(helper.waitForStarted());
        QVERIFY2(waitForProcessLine(helper, "QUPIL_HOLD_READY"), helperTail(helper));

        bool hookRan = false;
        bool storeWriteBlocked = false;
        bool secondOpenBlocked = false;
        V9Migration::setComparisonHookForTest([&] {
            hookRan = true;
            helper.write("STORE_WRITE\n");
            helper.waitForBytesWritten(1000);
            storeWriteBlocked = waitForProcessLine(helper, "QUPIL_STORE_WRITE_FAILED");

            QProcess second;
            second.start(walWriterPath(), { live, u"--hold"_s });
            secondOpenBlocked = second.waitForStarted() && second.waitForFinished(10000)
                                && second.exitStatus() == QProcess::NormalExit
                                && second.exitCode() == 3;
        });

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(hookRan);
        QVERIFY2(storeWriteBlocked, helperTail(helper));
        QVERIFY(secondOpenBlocked);
        if (!recovered.ok) {
            // Windows cannot rename a database file that another process still
            // has open. Recovery must fail closed and remain repeatable.
            QCOMPARE(recovered.reason, V9Migration::Reason::RollbackFailed);
            QCOMPARE(Database::schemaVersionOf(live), 9);
            QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
            stopHelper(helper);
            const auto retried = V9Migration::recover(live, options.dataDirectory, &error);
            QVERIFY2(retried.ok, qPrintable(retried.error));
        } else {
            stopHelper(helper);
        }
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoveryBlocksRawWriteDuringDigest()
    {
        RecoveryHooksReset hooksReset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-digest-writer"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-digest-writer-data"_s);
        options.baseline.groupId = u"group-recovery-digest-writer"_s;
        options.baseline.historyId = u"history-recovery-digest-writer"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9SchemaBeforeFingerprint;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QProcess helper;
        helper.start(walWriterPath(), { live, u"--hold"_s });
        QVERIFY(helper.waitForStarted());
        QVERIFY2(waitForProcessLine(helper, "QUPIL_HOLD_READY"), helperTail(helper));

        bool writeAttempted = false;
        bool rawWriteBlocked = false;
        V9Migration::setDigestHookForTest([&] {
            if (writeAttempted)
                return;
            writeAttempted = true;
            helper.write("RAW_WRITE\n");
            helper.waitForBytesWritten(1000);
            rawWriteBlocked = waitForProcessLine(helper, "QUPIL_RAW_WRITE_FAILED");
        });

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(writeAttempted);
        QVERIFY2(rawWriteBlocked, helperTail(helper));
        if (!recovered.ok) {
            // Windows cannot rename a database file that another process still
            // has open. Recovery must fail closed and remain repeatable.
            QCOMPARE(recovered.reason, V9Migration::Reason::RollbackFailed);
            QCOMPARE(Database::schemaVersionOf(live), 9);
            QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
            stopHelper(helper);
            const auto retried = V9Migration::recover(live, options.dataDirectory, &error);
            QVERIFY2(retried.ok, qPrintable(retried.error));
        } else {
            stopHelper(helper);
        }
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoveryRemovesStaleLockAfterCrash()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-stale-lock"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-stale-lock-data"_s);
        options.baseline.groupId = u"group-recovery-stale-lock"_s;
        options.baseline.historyId = u"history-recovery-stale-lock"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QProcess helper;
        helper.start(walWriterPath(), { live, u"--lock-only"_s });
        QVERIFY(helper.waitForStarted());
        QVERIFY2(waitForProcessLine(helper, "QUPIL_LOCK_READY"), helperTail(helper));
        helper.kill();
        QVERIFY(helper.waitForFinished(10000));
        QVERIFY(QFileInfo::exists(V9RecoveryLock::lockPathForDatabase(live)));

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoveryRejectsOpenThatStartedBeforeLock()
    {
        RecoveryHooksReset v9Reset;
        DatabaseAccessHooksReset dbReset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-open-race"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-open-race-data"_s);
        options.baseline.groupId = u"group-recovery-open-race"_s;
        options.baseline.historyId = u"history-recovery-open-race"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9SchemaBeforeFingerprint;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QSemaphore openPaused;
        QSemaphore allowOpen;
        QSemaphore recoveryPaused;
        QSemaphore allowRecovery;
        std::atomic_bool openPausedOnce { false };
        std::atomic_bool recoveryPausedOnce { false };
        bool opened = false;
        QString openError;
        V9Migration::Result recovered;
        QString recoveryError;

        Database::setAccessHookForTest([&](Database::AccessTestPoint point, const QString &path) {
            if (path == live && point == Database::AccessTestPoint::BeforeOpenRegistration
                && !openPausedOnce.exchange(true)) {
                openPaused.release();
                allowOpen.acquire();
            }
        });
        auto openThread = std::unique_ptr<QThread>(QThread::create([&] {
            Database openedDb;
            opened = openedDb.open(live, &openError);
            if (opened)
                openedDb.close();
        }));
        openThread->start();
        QVERIFY(openPaused.tryAcquire(1, 10000));

        V9Migration::setDigestHookForTest([&] {
            if (!recoveryPausedOnce.exchange(true)) {
                recoveryPaused.release();
                allowRecovery.acquire();
            }
        });
        auto recoveryThread = std::unique_ptr<QThread>(QThread::create([&] {
            recovered = V9Migration::recover(live, options.dataDirectory, &recoveryError);
        }));
        recoveryThread->start();
        QVERIFY(recoveryPaused.tryAcquire(1, 10000));

        // The opener continues while recovery owns the lock. Its registration
        // must observe the lock and abort before any SQLite write.
        allowOpen.release();
        QVERIFY(openThread->wait(10000));
        QVERIFY(!opened);
        QVERIFY2(openError.contains(u"recovery"_s, Qt::CaseInsensitive), qPrintable(openError));

        allowRecovery.release();
        QVERIFY(recoveryThread->wait(30000));
        QVERIFY2(recovered.ok, qPrintable(recoveryError));
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoverySeesRegisteredOpening()
    {
        DatabaseAccessHooksReset dbReset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-registered-open"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        QSemaphore registered;
        QSemaphore allowOpen;
        std::atomic_bool registeredOnce { false };
        bool opened = false;
        QString openError;
        Database::setAccessHookForTest([&](Database::AccessTestPoint point, const QString &path) {
            if (path == live && point == Database::AccessTestPoint::AfterOpenRegistration
                && !registeredOnce.exchange(true)) {
                registered.release();
                allowOpen.acquire();
            }
        });
        auto openThread = std::unique_ptr<QThread>(QThread::create([&] {
            Database openingDb;
            opened = openingDb.open(live, &openError);
            if (opened)
                openingDb.close();
        }));
        openThread->start();
        QVERIFY(registered.tryAcquire(1, 10000));
        QVERIFY(Database::hasOpenConnection(live));

        const auto refused = V9Migration::recover(
            live, QDir(fixture->dir).filePath(u"m2-recovery-registered-open-data"_s), &error);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::RecoveryUnsafe);
        QVERIFY(refused.error.contains(u"opening"_s));

        allowOpen.release();
        QVERIFY(openThread->wait(10000));
        QVERIFY2(opened, qPrintable(openError));
    }

    void v9OpenFailureClearsOpeningForNewerDatabase()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-open-newer-version"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString newer = QDir(fixture->dir).filePath(u"newer.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, newer, &error), qPrintable(error));
        Database v9;
        QVERIFY2(DatabaseTestAccess::openV9(v9, newer, true, &error), qPrintable(error));
        v9.close();

        Database db;
        QVERIFY(!db.open(newer, &error));
        QVERIFY(error.contains(u"newer version"_s));
        QVERIFY(!Database::hasOpenConnection(newer));
        QString gateError;
        QVERIFY2(DatabaseTestAccess::recoveryGate(newer, &gateError), qPrintable(gateError));

        QVERIFY2(db.open(fixture->source, &error), qPrintable(error));
        QVERIFY(db.isOpen());
        db.close();
    }

    void v9OpenFailureClearsOpeningForUnreadableVersion()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-open-unreadable-version"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString broken = QDir(fixture->dir).filePath(u"broken.db"_s);
        QVERIFY(writeNewFile(broken, QByteArrayLiteral("not a Qupil database")));

        Database db;
        QVERIFY(!db.open(broken, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!Database::hasOpenConnection(broken));
        QString gateError;
        QVERIFY2(DatabaseTestAccess::recoveryGate(broken, &gateError), qPrintable(gateError));

        QVERIFY2(db.open(fixture->source, &error), qPrintable(error));
        QVERIFY(db.isOpen());
        db.close();
    }

    void v9RecoveryRejectsOpenDuringActiveLock()
    {
        RecoveryHooksReset v9Reset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-open-active"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-open-active-data"_s);
        options.baseline.groupId = u"group-recovery-open-active"_s;
        options.baseline.historyId = u"history-recovery-open-active"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9SchemaBeforeFingerprint;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QSemaphore recoveryPaused;
        QSemaphore allowRecovery;
        std::atomic_bool recoveryPausedOnce { false };
        V9Migration::Result recovered;
        QString recoveryError;
        V9Migration::setDigestHookForTest([&] {
            if (!recoveryPausedOnce.exchange(true)) {
                recoveryPaused.release();
                allowRecovery.acquire();
            }
        });
        auto recoveryThread = std::unique_ptr<QThread>(QThread::create([&] {
            recovered = V9Migration::recover(live, options.dataDirectory, &recoveryError);
        }));
        recoveryThread->start();
        QVERIFY(recoveryPaused.tryAcquire(1, 10000));

        Database competing;
        QString openError;
        QVERIFY(!competing.open(live, &openError));
        QVERIFY2(openError.contains(u"recovery"_s, Qt::CaseInsensitive), qPrintable(openError));

        allowRecovery.release();
        QVERIFY(recoveryThread->wait(30000));
        QVERIFY2(recovered.ok, qPrintable(recoveryError));
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoveryTreatsClosingDatabaseAsOpen()
    {
        RecoveryHooksReset v9Reset;
        DatabaseAccessHooksReset dbReset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-close-race"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-close-race-data"_s);
        options.baseline.groupId = u"group-recovery-close-race"_s;
        options.baseline.historyId = u"history-recovery-close-race"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9SchemaBeforeFingerprint;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QSemaphore closeMarked;
        QSemaphore allowClose;
        std::atomic_bool closePausedOnce { false };
        bool closeDone = false;
        QString closeError;
        qint64 expectedClock = 0;
        Database::setAccessHookForTest([&](Database::AccessTestPoint point, const QString &path) {
            if (path == live && point == Database::AccessTestPoint::AfterCloseMarked
                && !closePausedOnce.exchange(true)) {
                closeMarked.release();
                allowClose.acquire();
            }
        });
        auto closer = std::unique_ptr<QThread>(QThread::create([&] {
            Database closingDb;
            if (!DatabaseTestAccess::openV9(closingDb, live, true, &closeError)) {
                closeDone = true;
                return;
            }
            closingDb.clock().now();
            closingDb.clock().now();
            expectedClock = closingDb.clock().lastMs();
            closingDb.close();
            closeDone = true;
        }));
        closer->start();
        QVERIFY(closeMarked.tryAcquire(1, 10000));
        QVERIFY(Database::hasOpenConnection(live));

        const auto refused = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::RecoveryUnsafe);
        QVERIFY(refused.error.contains(u"closing"_s));
        QCOMPARE(Database::schemaVersionOf(live), 9);

        allowClose.release();
        QVERIFY(closer->wait(10000));
        QVERIFY2(closeDone, qPrintable(closeError));
        QVERIFY(!Database::hasOpenConnection(live));

        Database check;
        QVERIFY2(DatabaseTestAccess::openV9(check, live, true, &error), qPrintable(error));
        QCOMPARE(check.meta(u"hlc_ms"_s).toLongLong(), expectedClock);
        check.close();

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9MigrationRefusesOwnActiveTransaction()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migrate-own-transaction"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        const QStringList before = businessSnapshot(db, &error);
        QVERIFY2(!before.isEmpty(), qPrintable(error));
        QVERIFY(db.transaction());

        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-migrate-own-transaction-data"_s);
        options.baseline.groupId = u"group-migrate-own-transaction"_s;
        options.baseline.historyId = u"history-migrate-own-transaction"_s;
        const auto result = V9Migration::migrate(db, options);
        QCOMPARE(result.reason, V9Migration::Reason::ProtectedState);
        QVERIFY(result.error.contains(u"active write transaction"_s));
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        QVERIFY(db.inTransaction());
        db.rollback();
        QCOMPARE(businessSnapshot(db, &error), before);
        db.close();
    }

    void v9MigrationRefusesForeignActiveTransaction()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-migrate-foreign-transaction"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        const QStringList before = businessSnapshot(db, &error);
        QVERIFY2(!before.isEmpty(), qPrintable(error));

        Database foreign;
        QVERIFY2(foreign.open(live, &error), qPrintable(error));
        QVERIFY(foreign.transaction());

        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-migrate-foreign-transaction-data"_s);
        options.baseline.groupId = u"group-migrate-foreign-transaction"_s;
        options.baseline.historyId = u"history-migrate-foreign-transaction"_s;
        const auto result = V9Migration::migrate(db, options);
        QCOMPARE(result.reason, V9Migration::Reason::ProtectedState);
        QVERIFY(result.error.contains(u"write transaction"_s));
        QVERIFY(!QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        foreign.rollback();
        foreign.close();
        QCOMPARE(businessSnapshot(db, &error), before);
        db.close();
    }

    void v9RecoveryLockDoesNotAgeOut()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-lock-age"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-lock-age-data"_s);
        options.baseline.groupId = u"group-recovery-lock-age"_s;
        options.baseline.historyId = u"history-recovery-lock-age"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QProcess helper;
        helper.start(walWriterPath(), { live, u"--lock-only"_s });
        QVERIFY(helper.waitForStarted());
        QVERIFY2(waitForProcessLine(helper, "QUPIL_LOCK_READY"), helperTail(helper));
        QTest::qWait(31000);
        QCOMPARE(helper.state(), QProcess::Running);

        const auto refused = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::LockFailed);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));

        helper.kill();
        QVERIFY(helper.waitForFinished(10000));
        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
    }

    void v9RecoveryDetectsRawWriteBeforeExchange()
    {
        RecoveryHooksReset hooksReset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recovery-before-exchange"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));

        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recovery-before-exchange-data"_s);
        options.baseline.groupId = u"group-recovery-before-exchange"_s;
        options.baseline.historyId = u"history-recovery-before-exchange"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        QProcess helper;
        helper.start(walWriterPath(), { live, u"--hold"_s });
        QVERIFY(helper.waitForStarted());
        QVERIFY2(waitForProcessLine(helper, "QUPIL_HOLD_READY"), helperTail(helper));

        bool rawWriteCommitted = false;
        V9Migration::setComparisonHookForTest([&] {
            helper.write("RAW_WRITE\n");
            helper.waitForBytesWritten(1000);
            rawWriteCommitted = waitForProcessLine(helper, "QUPIL_RAW_WRITE_OK");
        });

        const auto refused = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(rawWriteCommitted);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::NewDataPresent);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
        QVERIFY(QFileInfo::exists(failed.archivePath));
        Database check;
        QVERIFY2(DatabaseTestAccess::openV9(check, live, true, &error), qPrintable(error));
        QSqlQuery preserved(check.connection());
        QVERIFY(preserved.exec(u"SELECT COUNT(*) FROM student WHERE notes = 'HELPER_RAW'"_s));
        QVERIFY(preserved.next());
        QCOMPARE(preserved.value(0).toLongLong(), qint64(1));
        check.close();
        stopHelper(helper);
    }

    void v9MigrationAndRecoveryHandleMarkerFailures()
    {
        struct MarkerReset {
            ~MarkerReset() { V9Migration::setMarkerHookForTest({}); }
        } reset;
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-marker-failures"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));

        // A completed migration must not look successful when its marker
        // cannot be cleared.
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-marker-failures-data"_s);
        options.baseline.groupId = u"group-marker-failures"_s;
        options.baseline.historyId = u"history-marker-failures"_s;
        bool markerHookCalled = false;
        V9Migration::setMarkerHookForTest([&] {
            markerHookCalled = true;
            return false;
        });
        const auto incomplete = V9Migration::migrate(db, options);
        QVERIFY(markerHookCalled);
        QVERIFY(!incomplete.ok);
        QCOMPARE(incomplete.reason, V9Migration::Reason::RecoveryUnsafe);
        db.close();

        // Clearing the hook lets the same active migration complete normally.
        V9Migration::setMarkerHookForTest({});
        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        Database check;
        QVERIFY2(DatabaseTestAccess::openV9(check, live, true, &error), qPrintable(error));
        QVERIFY(check.meta(V9Migration::MigrationIdKey).isEmpty());
        check.close();

        // A foreign marker is a contradiction, not a successful completion.
        Database v9;
        QVERIFY2(DatabaseTestAccess::openV9(v9, live, true, &error), qPrintable(error));
        QVERIFY(v9.setMeta(V9Migration::MigrationIdKey, u"foreign-marker"_s));
        v9.close();
        const auto foreign = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!foreign.ok);
        QCOMPARE(foreign.reason, V9Migration::Reason::RecoveryUnsafe);
        Database stillV9;
        QVERIFY2(DatabaseTestAccess::openV9(stillV9, live, true, &error), qPrintable(error));
        QCOMPARE(stillV9.meta(V9Migration::MigrationIdKey), u"foreign-marker"_s);
    }

    void v9RecoveryActiveWithNewDataSucceedsButRollbackRefused()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-active-data"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-active-data-dir"_s);
        options.baseline.groupId = u"group-recover-active-data"_s;
        options.baseline.historyId = u"history-recover-active-data"_s;
        const auto migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        db.close();

        // An unchanged active V9 state is a normal successful restart.
        const auto unchanged = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(unchanged.ok, qPrintable(unchanged.error));
        QVERIFY(!unchanged.newDataSinceMigration);

        Database v9;
        QVERIFY2(DatabaseTestAccess::openV9(v9, live, true, &error), qPrintable(error));
        Store store(&v9);
        const QString fresh = store.create(u"student"_s, { { u"surname"_s, u"NEU_BEIM_NEUSTART"_s } });
        QVERIFY(!fresh.isEmpty());
        const auto current = V9Migration::fingerprint(v9, &error);
        QVERIFY2(current.has_value(), qPrintable(error));
        const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(v9);
        QVERIFY2(context.loaded, qPrintable(context.error));
        QCOMPARE(context.context.state, V9HistoryGate::State::V9Active);
        v9.close();

        // New user data is healthy. Recovery reports it but still succeeds and
        // keeps the original journal fingerprint untouched.
        const auto changed = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(changed.ok, qPrintable(changed.error));
        QVERIFY(changed.newDataSinceMigration);
        Database check;
        QVERIFY2(DatabaseTestAccess::openV9(check, live, true, &error), qPrintable(error));
        Store checkStore(&check);
        QCOMPARE(checkStore.select(u"student"_s, u"surname = ?"_s,
                                   { u"NEU_BEIM_NEUSTART"_s }).size(), 1);
        check.close();

        // New data must still block a rollback to the old V8 archive.
        const auto refused = V9Migration::rollback(live, options.dataDirectory, *current, &error);
        QCOMPARE(refused.reason, V9Migration::Reason::NewDataPresent);
        QCOMPARE(Database::schemaVersionOf(live), 9);

        // A damaged context remains a hard recovery failure and keeps the data.
        Database damaged;
        QVERIFY2(DatabaseTestAccess::openV9(damaged, live, true, &error), qPrintable(error));
        QVERIFY(damaged.setMeta(V9HistoryContextProvider::StateKey, u"conflict"_s));
        damaged.close();
        const auto rejected = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!rejected.ok);
        QCOMPARE(rejected.reason, V9Migration::Reason::RecoveryUnsafe);
        Database preserved;
        QVERIFY2(DatabaseTestAccess::openV9(preserved, live, true, &error), qPrintable(error));
        Store preservedStore(&preserved);
        QCOMPARE(preservedStore.select(u"student"_s, u"surname = ?"_s,
                                       { u"NEU_BEIM_NEUSTART"_s }).size(), 1);
    }

    void v9RollbackRequiresOriginalPostFingerprint()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-rollback-post-fingerprint"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-rollback-post-fingerprint-data"_s);
        options.baseline.groupId = u"group-rollback-post-fingerprint"_s;
        options.baseline.historyId = u"history-rollback-post-fingerprint"_s;
        const auto migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        db.close();

        Database v9;
        QVERIFY2(DatabaseTestAccess::openV9(v9, live, true, &error), qPrintable(error));
        Store store(&v9);
        QVERIFY(!store.create(u"student"_s, {
            { u"surname"_s, u"NEU_ROLLBACK_FINGERPRINT"_s },
            { u"forename"_s, u"Neu"_s },
        }).isEmpty());
        const auto current = V9Migration::fingerprint(v9, &error);
        QVERIFY2(current.has_value(), qPrintable(error));
        v9.close();

        const QString journalFile = V9Migration::journalPath(options.dataDirectory);
        const auto rewritePost = [&](const QString &value) {
            QFile input(journalFile);
            if (!input.open(QIODevice::ReadOnly))
                return false;
            QJsonDocument document = QJsonDocument::fromJson(input.readAll());
            input.close();
            if (!document.isObject())
                return false;
            QJsonObject object = document.object();
            object.insert(u"postFingerprint"_s, value);
            QSaveFile output(journalFile);
            if (!output.open(QIODevice::WriteOnly))
                return false;
            const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
            return output.write(data) == data.size() && output.commit();
        };
        const auto storedPost = [&]() {
            QFile input(journalFile);
            if (!input.open(QIODevice::ReadOnly))
                return QString();
            return QJsonDocument::fromJson(input.readAll())
                .object()
                .value(u"postFingerprint"_s)
                .toString();
        };
        const auto dataStillPresent = [&]() {
            Database check;
            QString openError;
            if (!DatabaseTestAccess::openV9(check, live, true, &openError))
                return false;
            Store checkStore(&check);
            return checkStore.select(u"student"_s, u"surname = ?"_s,
                                     { u"NEU_ROLLBACK_FINGERPRINT"_s }).size() == 1;
        };

        // Missing post-migration fingerprint: rollback and recovery must fail closed.
        QVERIFY(rewritePost(QString()));
        const auto missingRecovery = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!missingRecovery.ok);
        QCOMPARE(missingRecovery.reason, V9Migration::Reason::RecoveryUnsafe);
        auto refused = V9Migration::rollback(live, options.dataDirectory, *current, &error);
        QVERIFY(!refused.ok);
        QCOMPARE(refused.reason, V9Migration::Reason::JournalUnreadable);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QCOMPARE(storedPost(), QString());
        QVERIFY(dataStillPresent());

        // Non-canonical base64 and a formally valid but wrongly sized value.
        const QString malformed = u"not-base64!!!"_s;
        QVERIFY(rewritePost(malformed));
        refused = V9Migration::rollback(live, options.dataDirectory, *current, &error);
        QCOMPARE(refused.reason, V9Migration::Reason::JournalUnreadable);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QCOMPARE(storedPost(), malformed);
        QVERIFY(dataStillPresent());

        const QString shortPost = QString::fromLatin1(QByteArray(31, 'x').toBase64());
        QVERIFY(rewritePost(shortPost));
        refused = V9Migration::rollback(live, options.dataDirectory, *current, &error);
        QCOMPARE(refused.reason, V9Migration::Reason::JournalUnreadable);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QCOMPARE(storedPost(), shortPost);
        QVERIFY(dataStillPresent());

        // A formally valid but different post fingerprint must still block new data.
        const QString differentPost = QString::fromLatin1(QByteArray(32, 'y').toBase64());
        QVERIFY(rewritePost(differentPost));
        refused = V9Migration::rollback(live, options.dataDirectory, *current, &error);
        QCOMPARE(refused.reason, V9Migration::Reason::NewDataPresent);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QCOMPARE(storedPost(), differentPost);
        QVERIFY(dataStillPresent());

        // A missing expected fingerprint is refused before touching the database.
        QVERIFY(rewritePost(QString::fromLatin1(migrated.postFingerprint.toBase64())));
        refused = V9Migration::rollback(live, options.dataDirectory, {}, &error);
        QCOMPARE(refused.reason, V9Migration::Reason::InvalidArgument);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QCOMPARE(storedPost(), QString::fromLatin1(migrated.postFingerprint.toBase64()));
        QVERIFY(dataStillPresent());
    }

    void v9RecoveryInterruptedSwapPreservesBackupAndRestoreCopy()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-swap"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-swap-data"_s);
        options.baseline.groupId = u"group-recover-swap"_s;
        options.baseline.historyId = u"history-recover-swap"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        const QString oldDevice = failed.oldDeviceId;
        QVERIFY(!oldDevice.isEmpty());
        db.close();

        const QString journalFile = V9Migration::journalPath(options.dataDirectory);
        QVERIFY(QFileInfo::exists(journalFile));
        const QByteArray key = V9Migration::loadArchiveKey(options.dataDirectory, &error);
        QCOMPARE(key.size(), V9Migration::KeySize);

        // An unmodified copy that provably belongs to the archive and may be reused.
        const QString restorePath = QDir(fixture->dir).filePath(u"v9-restore-preserved.db"_s);
        const auto restored = V8MigrationArchive::restore(failed.archivePath, key, restorePath);
        QVERIFY2(restored.ok && restored.restoreVerified, qPrintable(restored.error));
        const auto archiveProof = V8MigrationArchive::verify(failed.archivePath, key);
        QVERIFY2(archiveProof.ok && archiveProof.archiveVerified, qPrintable(archiveProof.error));
        const QByteArray restoreBytes = contents(restorePath);
        QVERIFY(V8MigrationArchive::matchesSnapshot(restorePath, archiveProof.header, &error));
        QCOMPARE(contents(restorePath), restoreBytes);

        // Simulate the crash after the live V9 file was moved aside.
        const QString backup = QDir(fixture->dir).filePath(u"v9-before-rollback-crash.db"_s);
        QVERIFY(QFile::rename(live, backup));
        for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
            if (QFileInfo::exists(live + suffix))
                QVERIFY(QFile::rename(live + suffix, backup + suffix));
        }
        QVERIFY(!QFileInfo::exists(live));

        QFile journalInput(journalFile);
        QVERIFY(journalInput.open(QIODevice::ReadOnly));
        QJsonDocument document = QJsonDocument::fromJson(journalInput.readAll());
        journalInput.close();
        QVERIFY(document.isObject());
        QJsonObject object = document.object();
        object.insert(u"stage"_s, u"rolling_back"_s);
        object.insert(u"restore"_s, restorePath);
        object.insert(u"replaced"_s, backup);
        QSaveFile journalOutput(journalFile);
        QVERIFY(journalOutput.open(QIODevice::WriteOnly));
        const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
        QCOMPARE(journalOutput.write(data), data.size());
        QVERIFY(journalOutput.commit());

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QVERIFY(!QFileInfo::exists(journalFile));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        {
            Database check;
            QVERIFY2(check.open(live, &error), qPrintable(error));
            QCOMPARE(check.deviceId(), oldDevice);
            QCOMPARE(businessSnapshot(check, &error), fixture->oldBusiness);
        }
        // Reuse means the existing copy was moved to the live path, not left behind
        // while a second archive restore was created next to it.
        QVERIFY(!QFileInfo::exists(restorePath));
        QVERIFY(QFileInfo::exists(backup));
        QCOMPARE(Database::schemaVersionOf(backup), 9);
    }

    void v9RecoveryRejectsRestoreCopyWithWrongContent()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-wrong-restore"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-wrong-restore-data"_s);
        options.baseline.groupId = u"group-recover-wrong-restore"_s;
        options.baseline.historyId = u"history-recover-wrong-restore"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        const QByteArray key = V9Migration::loadArchiveKey(options.dataDirectory, &error);
        QCOMPARE(key.size(), V9Migration::KeySize);
        const auto archiveProof = V8MigrationArchive::verify(failed.archivePath, key);
        QVERIFY2(archiveProof.ok && archiveProof.archiveVerified, qPrintable(archiveProof.error));

        // Same schema and device id, but different business content.
        const QString wrongRestore = QDir(fixture->dir).filePath(u"wrong-restore.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, wrongRestore, &error), qPrintable(error));
        {
            Database wrongDb;
            QVERIFY2(wrongDb.open(wrongRestore, &error), qPrintable(error));
            QCOMPARE(wrongDb.deviceId(), fixture->oldDevice);
            Store wrongStore(&wrongDb);
            QVERIFY(!wrongStore.create(u"student"_s, {
                { u"surname"_s, u"FALSCHE_RESTORE_KOPIE"_s },
                { u"forename"_s, u"Falsch"_s },
            }).isEmpty());
        }
        QVERIFY(!V8MigrationArchive::matchesSnapshot(wrongRestore, archiveProof.header));
        const QByteArray wrongBytes = contents(wrongRestore);

        // Simulate an interrupted swap whose journal points at that wrong copy.
        const QString backup = QDir(fixture->dir).filePath(u"v9-before-wrong-restore.db"_s);
        QVERIFY(QFile::rename(live, backup));
        for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
            if (QFileInfo::exists(live + suffix))
                QVERIFY(QFile::rename(live + suffix, backup + suffix));
        }
        const QString journalFile = V9Migration::journalPath(options.dataDirectory);
        QFile journalInput(journalFile);
        QVERIFY(journalInput.open(QIODevice::ReadOnly));
        QJsonDocument document = QJsonDocument::fromJson(journalInput.readAll());
        journalInput.close();
        QJsonObject object = document.object();
        object.insert(u"stage"_s, u"rolling_back"_s);
        object.insert(u"restore"_s, wrongRestore);
        object.insert(u"replaced"_s, backup);
        QSaveFile journalOutput(journalFile);
        QVERIFY(journalOutput.open(QIODevice::WriteOnly));
        const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
        QCOMPARE(journalOutput.write(data), data.size());
        QVERIFY(journalOutput.commit());

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        Database check;
        QVERIFY2(check.open(live, &error), qPrintable(error));
        QCOMPARE(check.deviceId(), fixture->oldDevice);
        QCOMPARE(businessSnapshot(check, &error), fixture->oldBusiness);
        Store checkStore(&check);
        QCOMPARE(checkStore.select(u"student"_s, u"surname = ?"_s,
                                   { u"FALSCHE_RESTORE_KOPIE"_s }).size(), 0);
        // The rejected file is neither deleted nor overwritten.
        QVERIFY(QFileInfo::exists(wrongRestore));
        QCOMPARE(contents(wrongRestore), wrongBytes);
        QVERIFY(QFileInfo::exists(backup));
        QCOMPARE(Database::schemaVersionOf(backup), 9);
    }

    void v9RecoveryRejectsRestoreCopyWithSidecar()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-restore-sidecar"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-restore-sidecar-data"_s);
        options.baseline.groupId = u"group-recover-restore-sidecar"_s;
        options.baseline.historyId = u"history-recover-restore-sidecar"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        const QByteArray key = V9Migration::loadArchiveKey(options.dataDirectory, &error);
        QCOMPARE(key.size(), V9Migration::KeySize);
        const QString restorePath = QDir(fixture->dir).filePath(u"restore-with-sidecar.db"_s);
        const auto restored = V8MigrationArchive::restore(failed.archivePath, key, restorePath);
        QVERIFY2(restored.ok && restored.restoreVerified, qPrintable(restored.error));
        const QString sidecar = restorePath + u"-wal"_s;
        QVERIFY(!QFileInfo::exists(sidecar));
        QFile sidecarFile(sidecar);
        QVERIFY(sidecarFile.open(QIODevice::WriteOnly));
        QCOMPARE(sidecarFile.write("SIDECAR_SENTINEL"), qint64(16));
        sidecarFile.close();
        const QByteArray restoreBytes = contents(restorePath);
        const QByteArray sidecarBytes = contents(sidecar);

        const QString backup = QDir(fixture->dir).filePath(u"v9-before-sidecar-restore.db"_s);
        QVERIFY(QFile::rename(live, backup));
        for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
            if (QFileInfo::exists(live + suffix))
                QVERIFY(QFile::rename(live + suffix, backup + suffix));
        }
        const QString journalFile = V9Migration::journalPath(options.dataDirectory);
        QFile journalInput(journalFile);
        QVERIFY(journalInput.open(QIODevice::ReadOnly));
        QJsonDocument document = QJsonDocument::fromJson(journalInput.readAll());
        journalInput.close();
        QJsonObject object = document.object();
        object.insert(u"stage"_s, u"rolling_back"_s);
        object.insert(u"restore"_s, restorePath);
        object.insert(u"replaced"_s, backup);
        QSaveFile journalOutput(journalFile);
        QVERIFY(journalOutput.open(QIODevice::WriteOnly));
        const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
        QCOMPARE(journalOutput.write(data), data.size());
        QVERIFY(journalOutput.commit());

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        Database check;
        QVERIFY2(check.open(live, &error), qPrintable(error));
        QCOMPARE(businessSnapshot(check, &error), fixture->oldBusiness);
        QVERIFY(QFileInfo::exists(restorePath));
        QCOMPARE(contents(restorePath), restoreBytes);
        QVERIFY(QFileInfo::exists(sidecar));
        QCOMPARE(contents(sidecar), sidecarBytes);
        QVERIFY(QFileInfo::exists(backup));
        QCOMPARE(Database::schemaVersionOf(backup), 9);
    }

    void v9RecoveryWithoutArchiveKeepsRestoreAndBackup()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-no-archive"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-no-archive-data"_s);
        options.baseline.groupId = u"group-recover-no-archive"_s;
        options.baseline.historyId = u"history-recover-no-archive"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        const QByteArray key = V9Migration::loadArchiveKey(options.dataDirectory, &error);
        QCOMPARE(key.size(), V9Migration::KeySize);
        const QString restorePath = QDir(fixture->dir).filePath(u"restore-without-archive.db"_s);
        const auto restored = V8MigrationArchive::restore(failed.archivePath, key, restorePath);
        QVERIFY2(restored.ok && restored.restoreVerified, qPrintable(restored.error));
        const auto archiveProof = V8MigrationArchive::verify(failed.archivePath, key);
        QVERIFY2(archiveProof.ok, qPrintable(archiveProof.error));
        QVERIFY(V8MigrationArchive::matchesSnapshot(restorePath, archiveProof.header, &error));
        const QByteArray restoreBytes = contents(restorePath);

        // Keep every file but remove the archive proof from its journal path.
        const QString movedArchive = failed.archivePath + u".preserved"_s;
        QVERIFY(QFile::rename(failed.archivePath, movedArchive));
        const QString backup = QDir(fixture->dir).filePath(u"v9-before-no-archive.db"_s);
        QVERIFY(QFile::rename(live, backup));
        for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
            if (QFileInfo::exists(live + suffix))
                QVERIFY(QFile::rename(live + suffix, backup + suffix));
        }
        const QString journalFile = V9Migration::journalPath(options.dataDirectory);
        QFile journalInput(journalFile);
        QVERIFY(journalInput.open(QIODevice::ReadOnly));
        QJsonDocument document = QJsonDocument::fromJson(journalInput.readAll());
        journalInput.close();
        QJsonObject object = document.object();
        object.insert(u"stage"_s, u"rolling_back"_s);
        object.insert(u"restore"_s, restorePath);
        object.insert(u"replaced"_s, backup);
        QSaveFile journalOutput(journalFile);
        QVERIFY(journalOutput.open(QIODevice::WriteOnly));
        const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
        QCOMPARE(journalOutput.write(data), data.size());
        QVERIFY(journalOutput.commit());

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!recovered.ok);
        QCOMPARE(recovered.reason, V9Migration::Reason::ArchiveUnavailable);
        QVERIFY(!QFileInfo::exists(live));
        QVERIFY(QFileInfo::exists(restorePath));
        QCOMPARE(contents(restorePath), restoreBytes);
        QVERIFY(QFileInfo::exists(backup));
        QCOMPARE(Database::schemaVersionOf(backup), 9);
        QVERIFY(QFileInfo::exists(movedArchive));
    }

    void v9RecoveryDoesNotOverwriteUnknownRestoreFile()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-sentinel"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-sentinel-data"_s);
        options.baseline.groupId = u"group-recover-sentinel"_s;
        options.baseline.historyId = u"history-recover-sentinel"_s;
        options.failPoint = V9Migration::FailPoint::AfterV9Open;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();

        const QString journalFile = V9Migration::journalPath(options.dataDirectory);
        const QString sentinel = QDir(options.dataDirectory).filePath(u"do-not-touch.db"_s);
        QFile sentinelFile(sentinel);
        QVERIFY(sentinelFile.open(QIODevice::WriteOnly));
        QCOMPARE(sentinelFile.write("SENTINEL"), qint64(8));
        sentinelFile.close();

        const QString backup = QDir(fixture->dir).filePath(u"v9-before-sentinel-crash.db"_s);
        QVERIFY(QFile::rename(live, backup));
        for (const QString &suffix : { u"-wal"_s, u"-shm"_s, u"-journal"_s }) {
            if (QFileInfo::exists(live + suffix))
                QVERIFY(QFile::rename(live + suffix, backup + suffix));
        }

        QFile journalInput(journalFile);
        QVERIFY(journalInput.open(QIODevice::ReadOnly));
        QJsonDocument document = QJsonDocument::fromJson(journalInput.readAll());
        journalInput.close();
        QJsonObject object = document.object();
        object.insert(u"stage"_s, u"rolling_back"_s);
        object.insert(u"restore"_s, sentinel);
        object.insert(u"replaced"_s, backup);
        QSaveFile journalOutput(journalFile);
        QVERIFY(journalOutput.open(QIODevice::WriteOnly));
        const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
        QCOMPARE(journalOutput.write(data), data.size());
        QVERIFY(journalOutput.commit());

        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY2(recovered.ok, qPrintable(recovered.error));
        QCOMPARE(Database::schemaVersionOf(live), 8);
        QFile unchanged(sentinel);
        QVERIFY(unchanged.open(QIODevice::ReadOnly));
        QCOMPARE(unchanged.readAll(), QByteArrayLiteral("SENTINEL"));
        QVERIFY(QFileInfo::exists(backup));
    }

    void v9RecoveryPreparedMissingLiveFailsClosed()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-missing"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-missing-data"_s);
        options.baseline.groupId = u"group-recover-missing"_s;
        options.baseline.historyId = u"history-recover-missing"_s;
        options.failPoint = V9Migration::FailPoint::AfterArchive;
        const auto failed = V9Migration::migrate(db, options);
        QCOMPARE(failed.reason, V9Migration::Reason::InjectedFailure);
        db.close();
        const QString journal = V9Migration::journalPath(options.dataDirectory);
        QVERIFY(QFileInfo::exists(journal));
        QVERIFY(QFile::remove(live));
        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!recovered.ok);
        QVERIFY(QFileInfo::exists(journal));
        QVERIFY(QFileInfo::exists(failed.archivePath));
    }

    void v9RecoveryActiveNewDataAndBrokenContextFailsClosed()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-active"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-active-data"_s);
        options.baseline.groupId = u"group-recover-active"_s;
        options.baseline.historyId = u"history-recover-active"_s;
        const auto migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        Store store(&db);
        const QString fresh = store.create(u"student"_s, { { u"surname"_s, u"NEU_NACH_MIGRATION"_s } });
        QVERIFY(!fresh.isEmpty());
        QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, u"conflict"_s));
        db.close();
        const auto recovered = V9Migration::recover(live, options.dataDirectory, &error);
        QVERIFY(!recovered.ok);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        Database check;
        QVERIFY2(DatabaseTestAccess::openV9(check, live, true, &error), qPrintable(error));
        Store checkStore(&check);
        QCOMPARE(checkStore.select(u"student"_s, u"surname = ?"_s, { u"NEU_NACH_MIGRATION"_s }).size(), 1);
        QVERIFY(QFileInfo::exists(V9Migration::journalPath(options.dataDirectory)));
    }

    void v9RecoveryRejectsWrongLivePath()
    {
        QString error;
        const auto fixture = makeBaselineFixture(u"m2-recover-wrong-path"_s, &error);
        QVERIFY2(fixture.has_value(), qPrintable(error));
        const QString live = QDir(fixture->dir).filePath(u"live.db"_s);
        const QString wrong = QDir(fixture->dir).filePath(u"wrong.db"_s);
        QVERIFY2(makeV8WorkCopy(fixture->source, live, &error), qPrintable(error));
        Database db;
        QVERIFY2(db.open(live, &error), qPrintable(error));
        V9Migration::Options options;
        options.dataDirectory = QDir(fixture->dir).filePath(u"m2-recover-wrong-data"_s);
        options.baseline.groupId = u"group-recover-wrong"_s;
        options.baseline.historyId = u"history-recover-wrong"_s;
        const auto migrated = V9Migration::migrate(db, options);
        QVERIFY2(migrated.ok, qPrintable(migrated.error));
        db.close();
        const auto recovered = V9Migration::recover(wrong, options.dataDirectory, &error);
        QVERIFY(!recovered.ok);
        QCOMPARE(Database::schemaVersionOf(live), 9);
        QVERIFY(!QFileInfo::exists(wrong));
    }

    void v9SchemaOriginStorage()
    {
        const QString path = file(u"v9-schema-origin.db"_s);
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(error));
        QCOMPARE(db.schemaVersion(), 9);
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                             { u"forename"_s, u"Lena"_s } });
        QVERIFY(!localId.isEmpty());
        const QString device = db.deviceId();

        // A local V9 change stores schema 9 in the log and exposes it again.
        const QList<Change> local = store.changesOf(device, 0);
        QCOMPARE(local.size(), 1);
        QCOMPARE(local.first().schema, 9);
        for (const Change &change : store.changesSince({}))
            QCOMPARE(change.schema, 9);

        QSqlQuery q(db.connection());
        q.prepare(u"SELECT schema FROM change_log WHERE origin = ?"_s);
        q.addBindValue(db.originNumber(device));
        QVERIFY(q.exec() && q.next());
        QCOMPARE(q.value(0).toInt(), 9);

        // Reading the same log after reopening the database keeps the origin.
        db.close();
        Database reopened;
        QVERIFY2(DatabaseTestAccess::openV9(reopened, path, true, &error), qPrintable(error));
        Store reread(&reopened);
        const QList<Change> afterReopen = reread.changesOf(device, 0);
        QCOMPARE(afterReopen.size(), 1);
        QCOMPARE(afterReopen.first().schema, 9);
        QCOMPARE(afterReopen.first().fields.value(u"forename"_s).toString(), u"Lena"_s);

        // Received changes keep their original schema, and duplicates stay ignored.
        Change nine;
        nine.origin = u"0190a0b0-0000-7000-8000-0000000000a1"_s;
        nine.seq = 1;
        nine.time = HybridClock::make(1'900'000'000'000, 0);
        nine.entity = u"student"_s;
        nine.rowId = newId();
        nine.fields = { { u"surname"_s, u"Empfangen"_s } };
        nine.schema = 9;
        QCOMPARE(reread.applyRemote({ nine }), 1);
        QCOMPARE(reread.applyRemote({ nine }), 0);
        const QList<Change> receivedNine = reread.changesOf(nine.origin, 0);
        QCOMPARE(receivedNine.size(), 1);
        QCOMPARE(receivedNine.first().schema, 9);

        Change unknown;
        unknown.origin = u"0190a0b0-0000-7000-8000-0000000000a2"_s;
        unknown.seq = 1;
        unknown.time = HybridClock::make(1'900'000'000'001, 0);
        unknown.entity = u"student"_s;
        unknown.rowId = newId();
        unknown.fields = { { u"surname"_s, u"Unbekannt"_s } };
        unknown.schema = Change::SchemaUnknown;
        QCOMPARE(reread.applyRemote({ unknown }), 1);
        const QList<Change> receivedUnknown = reread.changesOf(unknown.origin, 0);
        QCOMPARE(receivedUnknown.size(), 1);
        QCOMPARE(receivedUnknown.first().schema, Change::SchemaUnknown);

        bool sawNine = false;
        bool sawUnknown = false;
        for (const Change &change : reread.changesSince({})) {
            if (change.origin == nine.origin) {
                sawNine = true;
                QCOMPARE(change.schema, 9);
            } else if (change.origin == unknown.origin) {
                sawUnknown = true;
                QCOMPARE(change.schema, Change::SchemaUnknown);
            }
        }
        QVERIFY(sawNine);
        QVERIFY(sawUnknown);

        // Forwarding through format 3 and into another V9 test database preserves
        // both the known and the explicitly unknown origin.
        QList<Change> forwarded = receivedNine;
        forwarded += receivedUnknown;
        const auto decoded = SyncFormat::decodeV3(SyncFormat::encodeV3(forwarded));
        QVERIFY(decoded);
        QCOMPARE(decoded->size(), 2);
        QCOMPARE(decoded->at(0).schema, 9);
        QCOMPARE(decoded->at(1).schema, Change::SchemaUnknown);

        Database other;
        QVERIFY2(DatabaseTestAccess::openV9(other, file(u"v9-schema-origin-other.db"_s), true, &error),
                 qPrintable(error));
        Store otherStore(&other);
        QCOMPARE(otherStore.applyRemote(*decoded), 2);
        QCOMPARE(otherStore.changesOf(nine.origin, 0).first().schema, 9);
        QCOMPARE(otherStore.changesOf(unknown.origin, 0).first().schema, Change::SchemaUnknown);

        // The productive V8 layout stays unchanged and reports unknown origin.
        Database v8;
        QVERIFY(v8.open(file(u"v8-schema-origin.db"_s)));
        Store v8Store(&v8);
        QVERIFY(!v8Store.create(u"student"_s, { { u"surname"_s, u"Acht"_s } }).isEmpty());
        const QList<Change> v8Changes = v8Store.changesOf(v8.deviceId(), 0);
        QCOMPARE(v8Changes.size(), 1);
        QCOMPARE(v8Changes.first().schema, Change::SchemaUnknown);
        QVERIFY(!hasColumn(v8, u"change_log"_s, u"schema"_s));
    }

    void v9HistoryGateAcceptsActiveChange()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-gate-active.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const V9HistoryGate::Context context = v9GateContext();
        const Change change = v9GateChange(u"active-a"_s, 1);
        V9HistoryGate::Packet packet = v9GatePacket({ change });

        // The gate must work on the real format-3 payload, not only on an
        // in-memory struct assembled by the test.
        const auto decoded = SyncFormat::decodeV3(SyncFormat::encodeV3(packet.changes));
        QVERIFY(decoded);
        QCOMPARE(decoded->size(), 1);
        QCOMPARE(decoded->first().schema, 9);
        packet.changes = *decoded;

        const V9HistoryGate::Result result = V9HistoryGate::check(context, packet);
        QVERIFY2(result.accepted, qPrintable(result.error));
        QCOMPARE(store.applyRemote(packet.changes), 1);

        const QList<Change> log = store.changesOf(u"active-a"_s, 0);
        QCOMPARE(log.size(), 1);
        QCOMPARE(log.first().seq, 1);
        QCOMPARE(log.first().schema, 9);
        QCOMPARE(store.get(u"student"_s, change.rowId).value(u"surname"_s).toString(), u"Muster"_s);
        QCOMPARE(store.versionVector().value(u"active-a"_s), 1);
    }

    void v9HistoryGateRejectsOldFormatsBeforeAnyWrite()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-gate-old-formats.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        const QVariantMap rowBefore = store.get(u"student"_s, localId);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        const V9HistoryGate::Context context = v9GateContext();

        for (const int format : { 1, 2 }) {
            V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });
            packet.formatVersion = format;
            requireGateRejection(context, packet, V9HistoryGate::Reason::WrongFormat);
        }

        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
    }

    void v9HistoryGateRejectsClosedV8Origin()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-gate-closed-origin.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const V9HistoryGate::Context context = v9GateContext();
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"v8-old"_s, 1) });

        requireGateRejection(context, packet, V9HistoryGate::Reason::ClosedV8Origin);
        QCOMPARE(changeLogSnapshot(db), QStringList());
        QVERIFY(store.versionVector().isEmpty());
    }

    void v9HistoryGateRejectsForeignHistoryOrBaseline()
    {
        const V9HistoryGate::Context context = v9GateContext();
        const V9HistoryGate::Packet valid = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });

        V9HistoryGate::Packet packet = valid;
        packet.historyId = u"history-2"_s;
        requireGateRejection(context, packet, V9HistoryGate::Reason::WrongHistory);

        packet = valid;
        packet.historyId.clear();
        requireGateRejection(context, packet, V9HistoryGate::Reason::MissingHistory);

        packet = valid;
        packet.baselineId = u"baseline-2"_s;
        requireGateRejection(context, packet, V9HistoryGate::Reason::WrongBaseline);

        packet = valid;
        packet.baselineId.clear();
        requireGateRejection(context, packet, V9HistoryGate::Reason::MissingBaseline);
    }

    void v9HistoryGateRejectsForeignGroup()
    {
        const V9HistoryGate::Context context = v9GateContext();
        const V9HistoryGate::Packet valid = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });

        V9HistoryGate::Packet packet = valid;
        packet.groupId = u"group-e2"_s;
        requireGateRejection(context, packet, V9HistoryGate::Reason::WrongGroup);

        packet = valid;
        packet.groupId.clear();
        requireGateRejection(context, packet, V9HistoryGate::Reason::MissingGroup);
    }

    void v9HistoryGateRejectsMalformedPackets()
    {
        const V9HistoryGate::Context context = v9GateContext();
        const Change good = v9GateChange(u"active-a"_s, 1);
        const V9HistoryGate::Packet base = v9GatePacket({ good });

        const auto withChange = [&](const std::function<void(Change &)> &change) {
            Change copy = good;
            change(copy);
            return v9GatePacket({ copy });
        };
        const auto withContext = [&](const std::function<void(V9HistoryGate::Context &)> &change) {
            V9HistoryGate::Context copy = context;
            change(copy);
            return copy;
        };
        const auto withPacket = [&](const std::function<void(V9HistoryGate::Packet &)> &change) {
            V9HistoryGate::Packet copy = base;
            change(copy);
            return copy;
        };

        // Format and schema of the packet itself.
        requireGateRejection(context, withPacket([](auto &p) { p.formatVersion = 0; }),
                             V9HistoryGate::Reason::WrongFormat);
        requireGateRejection(context, withPacket([](auto &p) { p.formatVersion = 4; }),
                             V9HistoryGate::Reason::WrongFormat);
        requireGateRejection(context, withPacket([](auto &p) { p.schemaVersion = 0; }),
                             V9HistoryGate::Reason::WrongSchema);
        requireGateRejection(context, withPacket([](auto &p) { p.schemaVersion = 8; }),
                             V9HistoryGate::Reason::WrongSchema);
        requireGateRejection(context, withPacket([](auto &p) { p.schemaVersion = 10; }),
                             V9HistoryGate::Reason::WrongSchema);
        requireGateRejection(context, withPacket([](auto &p) { p.changes.clear(); }),
                             V9HistoryGate::Reason::EmptyPacket);

        // Mandatory change fields.
        requireGateRejection(context, withChange([](auto &c) { c.origin.clear(); }),
                             V9HistoryGate::Reason::MissingOrigin);
        requireGateRejection(context, withChange([](auto &c) { c.origin = u"inactive"_s; }),
                             V9HistoryGate::Reason::InactiveOrigin);
        requireGateRejection(context, withChange([](auto &c) { c.seq = 0; }),
                             V9HistoryGate::Reason::InvalidSequence);
        requireGateRejection(context, withChange([](auto &c) { c.seq = -1; }),
                             V9HistoryGate::Reason::InvalidSequence);
        requireGateRejection(context, withChange([](auto &c) { c.entity.clear(); }),
                             V9HistoryGate::Reason::MissingEntity);
        requireGateRejection(context, withChange([](auto &c) { c.rowId.clear(); }),
                             V9HistoryGate::Reason::MissingRow);
        requireGateRejection(context, withChange([](auto &c) { c.fields.clear(); }),
                             V9HistoryGate::Reason::MissingFields);
        requireGateRejection(context, withChange([](auto &c) { c.time = 0; }),
                             V9HistoryGate::Reason::InvalidTime);

        // Duplicate identity inside one packet.
        {
            V9HistoryGate::Packet packet = base;
            packet.changes = { good, good };
            requireGateRejection(context, packet, V9HistoryGate::Reason::DuplicateSequence);
        }

        // Schema origin: unknown, old, and newer than V9.
        requireGateRejection(context, withChange([](auto &c) { c.schema = Change::SchemaUnknown; }),
                             V9HistoryGate::Reason::MissingSchema);
        requireGateRejection(context, withChange([](auto &c) { c.schema = 0; }),
                             V9HistoryGate::Reason::UnsupportedSchema);
        requireGateRejection(context, withChange([](auto &c) { c.schema = 8; }),
                             V9HistoryGate::Reason::UnsupportedSchema);
        requireGateRejection(context, withChange([](auto &c) { c.schema = 10; }),
                             V9HistoryGate::Reason::NewerSchema);

        // A receiving database that is not in the active V9 state.
        for (const auto state : { V9HistoryGate::State::V8Active, V9HistoryGate::State::Migrating,
                                  V9HistoryGate::State::Conflict, V9HistoryGate::State::Unknown }) {
            requireGateRejection(withContext([&](auto &c) { c.state = state; }),
                                 base, V9HistoryGate::Reason::ReceiveNotAllowed);
        }

        // Invalid local contexts fail closed.
        requireGateRejection(withContext([](auto &c) { c.formatVersion = 2; }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.schemaVersion = 8; }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.groupId.clear(); }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.historyId.clear(); }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.baselineId.clear(); }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.activeOrigins.clear(); }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.activeOrigins.insert(QString()); }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.closedV8Origins.insert(QString()); }),
                             base, V9HistoryGate::Reason::InvalidContext);
        requireGateRejection(withContext([](auto &c) { c.activeOrigins.insert(u"v8-old"_s); }),
                             base, V9HistoryGate::Reason::InvalidContext);
    }

    void v9HistoryGateRejectsBeforeLegacyCompaction()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-gate-no-compaction.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString id = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(store.update(u"student"_s, id, { { u"phone"_s, u"0123"_s } }));
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        QCOMPARE(logBefore.size(), 2);

        const V9HistoryGate::Context context = v9GateContext();
        V9HistoryGate::Packet legacy = v9GatePacket({ v9GateChange(u"v8-old"_s, 1) });
        legacy.formatVersion = 1;
        requireGateRejection(context, legacy, V9HistoryGate::Reason::WrongFormat);

        V9HistoryGate::Packet closed = v9GatePacket({ v9GateChange(u"v8-old"_s, 1) });
        requireGateRejection(context, closed, V9HistoryGate::Reason::ClosedV8Origin);

        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
        QCOMPARE(store.get(u"student"_s, id).value(u"phone"_s).toString(), u"0123"_s);
    }

    void v8SyncPathUnchangedByV9Gate()
    {
        Database a, b;
        QVERIFY(a.open(file(u"v9-gate-v8-a.db"_s)) && b.open(file(u"v9-gate-v8-b.db"_s)));
        QCOMPARE(a.schemaVersion(), 8);
        QVERIFY(!hasColumn(a, u"change_log"_s, u"schema"_s));
        Store sa(&a), sb(&b);
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QCOMPARE(sb.applyRemote(sa.changesOf(a.deviceId(), 0)), 1);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);

        const QList<Change> changes = sa.changesOf(a.deviceId(), 0);
        const auto decoded = SyncFormat::decode(SyncFormat::encode(changes));
        QVERIFY(decoded);
        QCOMPARE(decoded->size(), 1);
        QCOMPARE(decoded->first().schema, Change::SchemaUnknown);
        QCOMPARE(sb.applyRemote(*decoded), 0);

        // The V9 receive path must not open or migrate a productive V8 database.
        const auto received = V9ReceiveService::receive(sa, v9GatePacket({ v9GateChange(u"active-a"_s, 1) }));
        QVERIFY(received.status == V9ReceiveService::Status::ContextRejected);
        QVERIFY(received.contextReason == V9HistoryContextProvider::Reason::DatabaseNotV9);
        QCOMPARE(received.applied, 0);
        QCOMPARE(a.schemaVersion(), 8);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);
    }

    void v9HistoryContextProviderLoadsAndFeedsGate()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-context-valid.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        const QVariantMap rowBefore = store.get(u"student"_s, localId);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();

        writeV9HistoryContext(db);
        const V9HistoryContextProvider::Result loaded = V9HistoryContextProvider::read(db);
        QVERIFY2(loaded.loaded, qPrintable(loaded.error));
        QCOMPARE(loaded.context.formatVersion, V9HistoryGate::FormatVersion);
        QCOMPARE(loaded.context.schemaVersion, V9HistoryGate::SchemaVersion);
        QCOMPARE(loaded.context.groupId, u"group-e1"_s);
        QCOMPARE(loaded.context.historyId, u"history-1"_s);
        QCOMPARE(loaded.context.baselineId, u"baseline-1"_s);
        QVERIFY(loaded.context.state == V9HistoryGate::State::V9Active);
        QVERIFY(loaded.context.activeOrigins.contains(db.deviceId()));
        QVERIFY(loaded.context.activeOrigins.contains(u"active-b"_s));
        QVERIFY(loaded.context.closedV8Origins.contains(u"v8-old"_s));

        // Loading is read-only.
        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);

        V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });
        packet.formatVersion = loaded.context.formatVersion;
        packet.schemaVersion = loaded.context.schemaVersion;
        packet.groupId = loaded.context.groupId;
        packet.historyId = loaded.context.historyId;
        packet.baselineId = loaded.context.baselineId;
        const auto gate = V9HistoryGate::check(loaded.context, packet);
        QVERIFY2(gate.accepted, qPrintable(gate.error));
        const auto received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::Applied);
        QCOMPARE(received.applied, 1);
        QVERIFY(received.error.isEmpty());
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 1);
        QCOMPARE(store.get(u"student"_s, u"gate-student"_s).value(u"surname"_s).toString(), u"Muster"_s);
    }

    void v9HistoryContextProviderRejectsIncompleteOrWrongMetadata()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-context-missing.db"_s), true, &error),
                 qPrintable(error));

        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingFormatVersion);
        QVERIFY(db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"3"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingSchemaVersion);
        QVERIFY(db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"9"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingGroupId);
        QVERIFY(db.setMeta(V9HistoryContextProvider::GroupIdKey, u"group-e1"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingHistoryId);
        QVERIFY(db.setMeta(V9HistoryContextProvider::HistoryIdKey, u"history-1"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingBaselineId);
        QVERIFY(db.setMeta(V9HistoryContextProvider::BaselineIdKey, u"baseline-1"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::UnknownState);
        QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, u"v9_active"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingActiveOrigins);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey,
                           QStringList { db.deviceId(), u"active-b"_s }.join(u'\n')));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingClosedOrigins);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ClosedV8OriginsKey, u"v8-old"_s));
        {
            const auto loaded = V9HistoryContextProvider::read(db);
            QVERIFY2(loaded.loaded, qPrintable(loaded.error));
        }

        QVERIFY(db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"2"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::WrongFormatVersion);
        QVERIFY(db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"03"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::WrongFormatVersion);
        QVERIFY(db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"3"_s));
        QVERIFY(db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"8"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::WrongSchemaVersion);
        QVERIFY(db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"09"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::WrongSchemaVersion);
        QVERIFY(db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"9"_s));

        QVERIFY(db.setMeta(u"schema_version"_s, u"8"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::InconsistentSchema);
        QVERIFY(db.setMeta(u"schema_version"_s, u"9"_s));

        QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, u"paused"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::UnknownState);
        QVERIFY(db.setMeta(V9HistoryContextProvider::StateKey, u"v9_active"_s));

        QVERIFY(db.setMeta(V9HistoryContextProvider::GroupIdKey, u" group-e1"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::InvalidIdentifier);
        QVERIFY(db.setMeta(V9HistoryContextProvider::GroupIdKey, u"group-e1"_s));

        Database v8;
        QVERIFY(v8.open(file(u"v9-context-v8.db"_s)));
        requireContextRejection(V9HistoryContextProvider::read(v8),
                                V9HistoryContextProvider::Reason::DatabaseNotV9);
    }

    void v9HistoryContextProviderRejectsInvalidOrigins()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-context-origins.db"_s), true, &error),
                 qPrintable(error));
        writeV9HistoryContext(db);

        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, QString()));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::MissingActiveOrigins);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, u"\n"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::InvalidOrigin);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, db.deviceId() + u'\n'));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::InvalidOrigin);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, u" "_s + db.deviceId()));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::InvalidOrigin);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey,
                           db.deviceId() + u'\n' + db.deviceId()));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::DuplicateOrigin);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, u"active-b"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::LocalDeviceNotActive);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ClosedV8OriginsKey, u"active-b"_s));
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::OriginBothActiveAndClosed);

        writeV9HistoryContext(db);
        QVERIFY(db.setMeta(V9HistoryContextProvider::ClosedV8OriginsKey, QString()));
        const auto emptyClosed = V9HistoryContextProvider::read(db);
        QVERIFY2(emptyClosed.loaded, qPrintable(emptyClosed.error));
        QVERIFY(emptyClosed.context.closedV8Origins.isEmpty());

        writeV9HistoryContext(db);
        const auto valid = V9HistoryContextProvider::read(db);
        QVERIFY2(valid.loaded, qPrintable(valid.error));
        QCOMPARE(valid.context.activeOrigins.size(), 2);
    }

    void v9HistoryContextProviderDoesNotActivateForeignOriginFromLog()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-context-foreign.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);

        Change foreign = v9GateChange(u"foreign"_s, 1, 9, u"foreign-student"_s);
        QCOMPARE(store.applyRemote({ foreign }), 1);
        QVERIFY(store.changesOf(u"foreign"_s, 0).size() == 1);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const QVariantMap rowBefore = store.get(u"student"_s, foreign.rowId);

        const auto loaded = V9HistoryContextProvider::read(db);
        QVERIFY2(loaded.loaded, qPrintable(loaded.error));
        QVERIFY(!loaded.context.activeOrigins.contains(u"foreign"_s));
        QVERIFY(!loaded.context.closedV8Origins.contains(u"foreign"_s));

        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"foreign"_s, 2) });
        requireGateRejection(loaded.context, packet, V9HistoryGate::Reason::InactiveOrigin);
        const auto received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::InactiveOrigin);
        QCOMPARE(received.applied, 0);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.get(u"student"_s, foreign.rowId), rowBefore);
    }

    void v9HistoryContextProviderRejectsCopiedActivationAfterReset()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-context-copied.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!localId.isEmpty());
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        const QVariantMap rowBefore = store.get(u"student"_s, localId);

        QVERIFY(db.resetDeviceId());
        requireContextRejection(V9HistoryContextProvider::read(db),
                                V9HistoryContextProvider::Reason::LocalDeviceNotActive);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
    }

    void v9HistoryContextProviderFeedsGateRejections()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-context-gate.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        const auto loaded = V9HistoryContextProvider::read(db);
        QVERIFY2(loaded.loaded, qPrintable(loaded.error));

        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        const V9HistoryGate::Packet valid = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });

        V9HistoryGate::Packet packet = valid;
        packet.groupId = u"group-e2"_s;
        requireGateRejection(loaded.context, packet, V9HistoryGate::Reason::WrongGroup);
        auto received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::WrongGroup);
        QCOMPARE(received.applied, 0);

        packet = valid;
        packet.historyId = u"history-2"_s;
        requireGateRejection(loaded.context, packet, V9HistoryGate::Reason::WrongHistory);
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::WrongHistory);
        QCOMPARE(received.applied, 0);

        packet = valid;
        packet.baselineId = u"baseline-2"_s;
        requireGateRejection(loaded.context, packet, V9HistoryGate::Reason::WrongBaseline);
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::WrongBaseline);
        QCOMPARE(received.applied, 0);

        packet = v9GatePacket({ v9GateChange(u"v8-old"_s, 1) });
        requireGateRejection(loaded.context, packet, V9HistoryGate::Reason::ClosedV8Origin);
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::ClosedV8Origin);
        QCOMPARE(received.applied, 0);

        packet = v9GatePacket({ v9GateChange(u"inactive"_s, 1) });
        requireGateRejection(loaded.context, packet, V9HistoryGate::Reason::InactiveOrigin);
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::InactiveOrigin);
        QCOMPARE(received.applied, 0);

        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);

        writeV9HistoryContext(db, u"migrating"_s);
        const auto migrating = V9HistoryContextProvider::read(db);
        QVERIFY2(migrating.loaded, qPrintable(migrating.error));
        QVERIFY(migrating.context.state == V9HistoryGate::State::Migrating);
        requireGateRejection(migrating.context, valid, V9HistoryGate::Reason::ReceiveNotAllowed);
        received = V9ReceiveService::receive(store, valid);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::ReceiveNotAllowed);
        QCOMPARE(received.applied, 0);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
    }

    void v9ReceiveServiceAppliesAcceptedPacket()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-receive-valid.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        writeV9HistoryContext(db);

        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });
        const auto first = V9ReceiveService::receive(store, packet);
        QVERIFY(first.status == V9ReceiveService::Status::Applied);
        QCOMPARE(first.applied, 1);
        QVERIFY(first.error.isEmpty());
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 1);
        QCOMPARE(store.get(u"student"_s, u"gate-student"_s).value(u"surname"_s).toString(), u"Muster"_s);

        // An accepted duplicate is not a validation failure: Store reports 0
        // because nothing new was applied.
        const auto duplicate = V9ReceiveService::receive(store, packet);
        QVERIFY(duplicate.status == V9ReceiveService::Status::Applied);
        QCOMPARE(duplicate.applied, 0);
        QVERIFY(duplicate.error.isEmpty());
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 1);
    }

    void v9ReceiveServiceRejectsContextOrGateBeforeWrite()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-receive-reject.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        const QVariantMap rowBefore = store.get(u"student"_s, localId);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        const V9HistoryGate::Packet valid = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });

        // No local V9 context at all.
        auto received = V9ReceiveService::receive(store, valid);
        QVERIFY(received.status == V9ReceiveService::Status::ContextRejected);
        QVERIFY(received.contextReason == V9HistoryContextProvider::Reason::MissingFormatVersion);
        QCOMPARE(received.applied, 0);
        QVERIFY(!received.error.isEmpty());

        writeV9HistoryContext(db);

        V9HistoryGate::Packet packet = valid;
        packet.groupId = u"group-e2"_s;
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::WrongGroup);
        QCOMPARE(received.applied, 0);

        packet = valid;
        packet.historyId = u"history-2"_s;
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::WrongHistory);

        packet = valid;
        packet.baselineId = u"baseline-2"_s;
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::WrongBaseline);

        packet = v9GatePacket({ v9GateChange(u"v8-old"_s, 1) });
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::ClosedV8Origin);

        packet = v9GatePacket({ v9GateChange(u"foreign"_s, 1) });
        received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::InactiveOrigin);

        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
    }

    void v9ReceiveServiceRejectsInactiveStates()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-receive-states.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        const QVariantMap rowBefore = store.get(u"student"_s, localId);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });

        for (const QString &state : { u"migrating"_s, u"conflict"_s, u"v8_active"_s }) {
            writeV9HistoryContext(db, state);
            const auto received = V9ReceiveService::receive(store, packet);
            QVERIFY(received.status == V9ReceiveService::Status::GateRejected);
            QVERIFY(received.gateReason == V9HistoryGate::Reason::ReceiveNotAllowed);
            QCOMPARE(received.applied, 0);
        }

        writeV9HistoryContext(db, u"paused"_s);
        const auto unknown = V9ReceiveService::receive(store, packet);
        QVERIFY(unknown.status == V9ReceiveService::Status::ContextRejected);
        QVERIFY(unknown.contextReason == V9HistoryContextProvider::Reason::UnknownState);
        QCOMPARE(unknown.applied, 0);
        QVERIFY(!unknown.error.isEmpty());

        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
    }

    void v9ReceiveServiceReportsApplyFailure()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-receive-apply-fail.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        writeV9HistoryContext(db);
        const QVariantMap rowBefore = store.get(u"student"_s, localId);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();

        QVERIFY(installCommitFailure(db, u"change_log"_s, u"AFTER INSERT"_s));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });
        const auto received = V9ReceiveService::receive(store, packet);
        QVERIFY(received.status == V9ReceiveService::Status::ApplyFailed);
        QVERIFY(received.gateReason == V9HistoryGate::Reason::None);
        QCOMPARE(received.applied, -1);
        QVERIFY(!received.error.isEmpty());

        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
    }

    void v9BatchCodecRoundTrip()
    {
        const QByteArray key(32, char(0x42));
        const Change change = v9GateChange(u"active-a"_s, 1);
        const V9HistoryGate::Packet packet = v9GatePacket({ change });

        const auto encoded = V9BatchEnvelopeCodec::encode(packet, key);
        QVERIFY2(encoded.ok, qPrintable(encoded.error));
        QCOMPARE(int(encoded.hash.size()), V9BatchEnvelopeCodec::HashSize);
        QVERIFY(encoded.bytes.size() > encoded.hash.size());

        const auto decoded = V9BatchEnvelopeCodec::decode(encoded.bytes, key);
        QVERIFY2(decoded.ok, qPrintable(decoded.error));
        QCOMPARE(decoded.hash, encoded.hash);
        QCOMPARE(decoded.packet.formatVersion, V9HistoryGate::FormatVersion);
        QCOMPARE(decoded.packet.schemaVersion, V9HistoryGate::SchemaVersion);
        QCOMPARE(decoded.packet.groupId, packet.groupId);
        QCOMPARE(decoded.packet.historyId, packet.historyId);
        QCOMPARE(decoded.packet.baselineId, packet.baselineId);
        QCOMPARE(decoded.packet.changes.size(), 1);
        const Change &out = decoded.packet.changes.first();
        QCOMPARE(out.origin, change.origin);
        QCOMPARE(out.seq, change.seq);
        QCOMPARE(out.time, change.time);
        QCOMPARE(out.entity, change.entity);
        QCOMPARE(out.rowId, change.rowId);
        QCOMPARE(out.schema, change.schema);
        QCOMPARE(out.fields.value(u"surname"_s).toString(), u"Muster"_s);
    }

    void v9BatchCodecIsCanonical()
    {
        const QByteArray key(32, char(0x42));
        Change first = v9GateChange(u"active-b"_s, 2, 9, u"row-b"_s);
        first.fields = { { u"surname"_s, u"Zwei"_s }, { u"forename"_s, u"Lena"_s } };
        Change second = v9GateChange(u"active-a"_s, 1, 9, u"row-a"_s);
        second.fields = { { u"forename"_s, u"Lena"_s }, { u"surname"_s, u"Eins"_s } };

        // Same logical content, different change order and different map insertion order.
        const V9HistoryGate::Packet one = v9GatePacket({ second, first });
        const V9HistoryGate::Packet two = v9GatePacket({ first, second });
        const auto a = V9BatchEnvelopeCodec::encode(one, key);
        const auto b = V9BatchEnvelopeCodec::encode(two, key);
        QVERIFY2(a.ok, qPrintable(a.error));
        QVERIFY2(b.ok, qPrintable(b.error));
        QCOMPARE(a.hash, b.hash);
        QCOMPARE(a.bytes, b.bytes);

        // Integral numbers are canonical even when one side uses int and the other double.
        Change intChange = v9GateChange(u"active-a"_s, 1, 9, u"row-n"_s);
        intChange.fields = { { u"number"_s, 5 } };
        Change doubleChange = intChange;
        doubleChange.fields = { { u"number"_s, 5.0 } };
        QCOMPARE(V9BatchEnvelopeCodec::contentHash(v9GatePacket({ intChange }), key),
                 V9BatchEnvelopeCodec::contentHash(v9GatePacket({ doubleChange }), key));

        // A real content change must change the hash.
        Change other = intChange;
        other.fields = { { u"number"_s, 6 } };
        QVERIFY(V9BatchEnvelopeCodec::contentHash(v9GatePacket({ other }), key)
                != V9BatchEnvelopeCodec::contentHash(v9GatePacket({ intChange }), key));
    }

    void v9BatchCodecRejectsWrongHashKey()
    {
        const QByteArray key(32, char(0x42));
        const QByteArray wrongKey(32, char(0x43));
        const QByteArray shortKey(31, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });

        const auto encoded = V9BatchEnvelopeCodec::encode(packet, key);
        QVERIFY2(encoded.ok, qPrintable(encoded.error));
        const auto wrong = V9BatchEnvelopeCodec::decode(encoded.bytes, wrongKey);
        QVERIFY(!wrong.ok);
        QVERIFY(wrong.reason == V9BatchEnvelopeCodec::Reason::HashMismatch);
        QVERIFY(!wrong.error.isEmpty());

        auto content = V9BatchEnvelopeCodec::encode(packet, wrongKey);
        QVERIFY2(content.ok, qPrintable(content.error));
        QVERIFY(content.hash != encoded.hash);

        const auto invalidEncode = V9BatchEnvelopeCodec::encode(packet, shortKey);
        QVERIFY(!invalidEncode.ok);
        QVERIFY(invalidEncode.reason == V9BatchEnvelopeCodec::Reason::InvalidKey);
        const auto invalidDecode = V9BatchEnvelopeCodec::decode(encoded.bytes, shortKey);
        QVERIFY(!invalidDecode.ok);
        QVERIFY(invalidDecode.reason == V9BatchEnvelopeCodec::Reason::InvalidKey);

        auto hashReason = V9BatchEnvelopeCodec::Reason::None;
        QString hashError;
        QVERIFY(V9BatchEnvelopeCodec::contentHash(packet, shortKey, &hashReason, &hashError).isEmpty());
        QVERIFY(hashReason == V9BatchEnvelopeCodec::Reason::InvalidKey);
        QVERIFY(!hashError.isEmpty());
    }

    void v9BatchCodecRejectsTamperedOrMalformedData()
    {
        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });
        const auto encoded = V9BatchEnvelopeCodec::encode(packet, key);
        QVERIFY2(encoded.ok, qPrintable(encoded.error));

        QByteArray tampered = encoded.bytes;
        const int at = tampered.indexOf("Muster");
        QVERIFY(at >= 0);
        tampered[at] = 'N';
        const auto badHash = V9BatchEnvelopeCodec::decode(tampered, key);
        QVERIFY(!badHash.ok);
        QVERIFY(badHash.reason == V9BatchEnvelopeCodec::Reason::HashMismatch);
        QVERIFY(!badHash.error.isEmpty());

        QByteArray magic = encoded.bytes;
        magic[0] = char(magic[0] ^ 0x01);
        const auto badMagic = V9BatchEnvelopeCodec::decode(magic, key);
        QVERIFY(!badMagic.ok);
        QVERIFY(badMagic.reason == V9BatchEnvelopeCodec::Reason::MalformedData);

        const auto truncated = V9BatchEnvelopeCodec::decode(encoded.bytes.left(encoded.bytes.size() - 1), key);
        QVERIFY(!truncated.ok);
        QVERIFY(!truncated.error.isEmpty());

        const auto empty = V9BatchEnvelopeCodec::decode({}, key);
        QVERIFY(!empty.ok);
        QVERIFY(empty.reason == V9BatchEnvelopeCodec::Reason::MalformedData);
    }

    void v9BatchCodecRejectsInvalidPackets()
    {
        const QByteArray key(32, char(0x42));
        const Change good = v9GateChange(u"active-a"_s, 1);
        const V9HistoryGate::Packet base = v9GatePacket({ good });
        const auto reject = [&](const V9HistoryGate::Packet &packet, V9BatchEnvelopeCodec::Reason reason) {
            const auto encoded = V9BatchEnvelopeCodec::encode(packet, key);
            QVERIFY2(!encoded.ok, "codec accepted an invalid packet");
            QVERIFY2(encoded.reason == reason, qPrintable(encoded.error));
            QVERIFY2(!encoded.error.isEmpty(), "codec rejected without a diagnostic");
        };

        V9HistoryGate::Packet packet = base;
        packet.groupId.clear();
        reject(packet, V9BatchEnvelopeCodec::Reason::InvalidPacket);
        packet = base;
        packet.historyId.clear();
        reject(packet, V9BatchEnvelopeCodec::Reason::InvalidPacket);
        packet = base;
        packet.baselineId.clear();
        reject(packet, V9BatchEnvelopeCodec::Reason::InvalidPacket);
        packet = base;
        packet.formatVersion = 2;
        reject(packet, V9BatchEnvelopeCodec::Reason::InvalidPacket);
        packet = base;
        packet.schemaVersion = 8;
        reject(packet, V9BatchEnvelopeCodec::Reason::InvalidPacket);
        packet = base;
        packet.changes.clear();
        reject(packet, V9BatchEnvelopeCodec::Reason::InvalidPacket);

        const auto withChange = [&](const std::function<void(Change &)> &change) {
            Change copy = good;
            change(copy);
            return v9GatePacket({ copy });
        };
        reject(withChange([](auto &c) { c.origin.clear(); }), V9BatchEnvelopeCodec::Reason::InvalidPacket);
        reject(withChange([](auto &c) { c.seq = 0; }), V9BatchEnvelopeCodec::Reason::InvalidPacket);
        reject(withChange([](auto &c) { c.time = 0; }), V9BatchEnvelopeCodec::Reason::InvalidPacket);
        reject(withChange([](auto &c) { c.entity.clear(); }), V9BatchEnvelopeCodec::Reason::InvalidPacket);
        reject(withChange([](auto &c) { c.rowId.clear(); }), V9BatchEnvelopeCodec::Reason::InvalidPacket);
        reject(withChange([](auto &c) { c.schema = 8; }), V9BatchEnvelopeCodec::Reason::InvalidPacket);
        reject(withChange([](auto &c) { c.fields.clear(); }), V9BatchEnvelopeCodec::Reason::InvalidPacket);

        {
            V9HistoryGate::Packet duplicate = base;
            duplicate.changes = { good, good };
            reject(duplicate, V9BatchEnvelopeCodec::Reason::InvalidPacket);
        }
        {
            V9HistoryGate::Packet unsupported = base;
            unsupported.changes.first().fields.insert(u"when"_s, QDate::currentDate());
            reject(unsupported, V9BatchEnvelopeCodec::Reason::UnsupportedValue);
        }
    }

    void v9BatchCodecPreservesLargeNumbersAndSpecialValues()
    {
        const QByteArray key(32, char(0x42));
        Change change;
        change.origin = u"origin-big"_s;
        change.seq = std::numeric_limits<qint64>::max();
        change.time = HybridClock::make(1'900'000'000'000, 65535);
        change.entity = u"student"_s;
        change.rowId = u"row-big"_s;
        change.schema = 9;
        change.fields = {
            { u"empty"_s, QString() },
            { u"text"_s, QString::fromUtf8("Grüße") },
            { u"null"_s, QVariant() },
            { u"bigint"_s, QVariant::fromValue<qlonglong>(std::numeric_limits<qlonglong>::max()) },
            { u"negative"_s, QVariant::fromValue<qlonglong>(-42) },
            { u"double"_s, 1.5 },
            { u"truth"_s, true },
        };
        const V9HistoryGate::Packet packet = v9GatePacket({ change });

        const auto encoded = V9BatchEnvelopeCodec::encode(packet, key);
        QVERIFY2(encoded.ok, qPrintable(encoded.error));
        const auto decoded = V9BatchEnvelopeCodec::decode(encoded.bytes, key);
        QVERIFY2(decoded.ok, qPrintable(decoded.error));
        const Change &out = decoded.packet.changes.first();
        QCOMPARE(out.seq, std::numeric_limits<qint64>::max());
        QCOMPARE(out.time, change.time);
        QCOMPARE(out.fields.value(u"empty"_s).toString(), QString());
        QCOMPARE(out.fields.value(u"text"_s).toString(), QString::fromUtf8("Grüße"));
        QVERIFY(out.fields.value(u"null"_s).isNull());
        QCOMPARE(out.fields.value(u"bigint"_s).toLongLong(),
                 std::numeric_limits<qlonglong>::max());
        QCOMPARE(out.fields.value(u"negative"_s).toLongLong(), qint64(-42));
        QVERIFY(qFuzzyCompare(out.fields.value(u"double"_s).toDouble(), 1.5));
        QCOMPARE(out.fields.value(u"truth"_s).toBool(), true);
    }

    void v9BatchCodecFeedsReceiveService()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-codec-receive.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Lokal"_s } });
        QVERIFY(!localId.isEmpty());
        writeV9HistoryContext(db);

        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });
        const auto encoded = V9BatchEnvelopeCodec::encode(packet, key);
        QVERIFY2(encoded.ok, qPrintable(encoded.error));
        const auto decoded = V9BatchEnvelopeCodec::decode(encoded.bytes, key);
        QVERIFY2(decoded.ok, qPrintable(decoded.error));

        const auto received = V9ReceiveService::receive(store, decoded.packet);
        QVERIFY(received.status == V9ReceiveService::Status::Applied);
        QCOMPARE(received.applied, 1);
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 1);
        QCOMPARE(store.get(u"student"_s, u"gate-student"_s).value(u"surname"_s).toString(), u"Muster"_s);

        // A tampered envelope is rejected before any store write.
        const QVariantMap rowBefore = store.get(u"student"_s, localId);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        QByteArray bad = encoded.bytes;
        const int at = bad.indexOf("Muster");
        QVERIFY(at >= 0);
        bad[at] = 'N';
        const auto rejected = V9BatchEnvelopeCodec::decode(bad, key);
        QVERIFY(!rejected.ok);
        QCOMPARE(store.get(u"student"_s, localId), rowBefore);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
    }

    void v9BatchPayloadRoundTrip()
    {
        const QByteArray key(32, char(0x42));
        const Change change = v9GateChange(u"active-a"_s, 1);
        const V9HistoryGate::Packet packet = v9GatePacket({ change });

        const auto sealed = V9BatchTransportPayload::seal(packet, key);
        QVERIFY2(sealed.ok, qPrintable(sealed.error));
        QCOMPARE(int(sealed.contentHash.size()), V9BatchTransportPayload::HashSize);
        QVERIFY(sealed.bytes.size() > sealed.contentHash.size());

        const auto opened = V9BatchTransportPayload::open(sealed.bytes, key, v9PayloadContext());
        QVERIFY2(opened.ok, qPrintable(opened.error));
        QCOMPARE(opened.contentHash, sealed.contentHash);
        QCOMPARE(opened.packet.formatVersion, V9HistoryGate::FormatVersion);
        QCOMPARE(opened.packet.schemaVersion, V9HistoryGate::SchemaVersion);
        QCOMPARE(opened.packet.groupId, packet.groupId);
        QCOMPARE(opened.packet.historyId, packet.historyId);
        QCOMPARE(opened.packet.baselineId, packet.baselineId);
        QCOMPARE(opened.packet.changes.size(), 1);
        QCOMPARE(opened.packet.changes.first().origin, change.origin);
        QCOMPARE(opened.packet.changes.first().seq, change.seq);
        QCOMPARE(opened.packet.changes.first().time, change.time);
        QCOMPARE(opened.packet.changes.first().fields.value(u"surname"_s).toString(), u"Muster"_s);
    }

    void v9BatchPayloadRejectsWrongKeyAndContext()
    {
        const QByteArray key(32, char(0x42));
        const QByteArray wrongKey(32, char(0x43));
        const QByteArray shortKey(31, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });
        const auto sealed = V9BatchTransportPayload::seal(packet, key);
        QVERIFY2(sealed.ok, qPrintable(sealed.error));

        const auto wrong = V9BatchTransportPayload::open(sealed.bytes, wrongKey, v9PayloadContext());
        QVERIFY(!wrong.ok);
        QVERIFY(wrong.reason == V9BatchTransportPayload::Reason::CryptoFailed);

        const auto invalidSealKey = V9BatchTransportPayload::seal(packet, shortKey);
        QVERIFY(!invalidSealKey.ok);
        QVERIFY(invalidSealKey.reason == V9BatchTransportPayload::Reason::InvalidKey);
        const auto invalidOpenKey = V9BatchTransportPayload::open(sealed.bytes, shortKey, v9PayloadContext());
        QVERIFY(!invalidOpenKey.ok);
        QVERIFY(invalidOpenKey.reason == V9BatchTransportPayload::Reason::InvalidKey);

        // Same key material, foreign expected group: the header context check must reject.
        V9BatchTransportPayload::ExpectedContext expected = v9PayloadContext();
        expected.groupId = u"group-e2"_s;
        auto rejected = V9BatchTransportPayload::open(sealed.bytes, key, expected);
        QVERIFY(!rejected.ok);
        QVERIFY(rejected.reason == V9BatchTransportPayload::Reason::ContextMismatch);

        expected = v9PayloadContext();
        expected.historyId = u"history-2"_s;
        rejected = V9BatchTransportPayload::open(sealed.bytes, key, expected);
        QVERIFY(!rejected.ok);
        QVERIFY(rejected.reason == V9BatchTransportPayload::Reason::ContextMismatch);

        expected = v9PayloadContext();
        expected.baselineId = u"baseline-2"_s;
        rejected = V9BatchTransportPayload::open(sealed.bytes, key, expected);
        QVERIFY(!rejected.ok);
        QVERIFY(rejected.reason == V9BatchTransportPayload::Reason::ContextMismatch);

        expected = v9PayloadContext();
        expected.groupId.clear();
        rejected = V9BatchTransportPayload::open(sealed.bytes, key, expected);
        QVERIFY(!rejected.ok);
        QVERIFY(rejected.reason == V9BatchTransportPayload::Reason::InvalidContext);
    }

    void v9BatchPayloadRejectsTamperedHeaderAndCiphertext()
    {
        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });
        const auto sealed = V9BatchTransportPayload::seal(packet, key);
        QVERIFY2(sealed.ok, qPrintable(sealed.error));

        QByteArray badMagic = sealed.bytes;
        QVERIFY(badMagic.size() > 4);
        badMagic[4] = char(badMagic[4] ^ 0x01);
        const auto malformed = V9BatchTransportPayload::open(badMagic, key, v9PayloadContext());
        QVERIFY(!malformed.ok);
        QVERIFY(malformed.reason == V9BatchTransportPayload::Reason::MalformedPayload);

        QByteArray badCiphertext = sealed.bytes;
        badCiphertext[badCiphertext.size() - 1] = char(badCiphertext[badCiphertext.size() - 1] ^ 0x01);
        const auto tampered = V9BatchTransportPayload::open(badCiphertext, key, v9PayloadContext());
        QVERIFY(!tampered.ok);
        QVERIFY(tampered.reason == V9BatchTransportPayload::Reason::CryptoFailed);

        const auto truncated = V9BatchTransportPayload::open(
            sealed.bytes.left(sealed.bytes.size() - 3), key, v9PayloadContext());
        QVERIFY(!truncated.ok);
    }

    void v9BatchPayloadRejectsWrongContentHash()
    {
        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });
        const auto sealed = V9BatchTransportPayload::seal(packet, key);
        QVERIFY2(sealed.ok, qPrintable(sealed.error));
        const quint32 headerLength = v9PayloadHeaderLength(sealed.bytes);
        QVERIFY(headerLength > 32);
        QVERIFY(quint64(4) + headerLength < quint64(sealed.bytes.size()));

        QByteArray badHash = sealed.bytes;
        const int hashByte = 4 + int(headerLength) - 1;
        badHash[hashByte] = char(badHash[hashByte] ^ 0x01);
        const auto rejected = V9BatchTransportPayload::open(badHash, key, v9PayloadContext());
        QVERIFY(!rejected.ok);
        QVERIFY(rejected.reason == V9BatchTransportPayload::Reason::CryptoFailed);
        QVERIFY(!rejected.error.isEmpty());
    }

    void v9BatchPayloadUsesRandomNonces()
    {
        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });
        const auto first = V9BatchTransportPayload::seal(packet, key);
        const auto second = V9BatchTransportPayload::seal(packet, key);
        QVERIFY2(first.ok, qPrintable(first.error));
        QVERIFY2(second.ok, qPrintable(second.error));
        QVERIFY(first.bytes != second.bytes);
        QCOMPARE(first.contentHash, second.contentHash);

        const auto openedFirst = V9BatchTransportPayload::open(first.bytes, key, v9PayloadContext());
        const auto openedSecond = V9BatchTransportPayload::open(second.bytes, key, v9PayloadContext());
        QVERIFY2(openedFirst.ok, qPrintable(openedFirst.error));
        QVERIFY2(openedSecond.ok, qPrintable(openedSecond.error));
        QCOMPARE(openedFirst.packet.changes.size(), openedSecond.packet.changes.size());
        QCOMPARE(openedFirst.packet.changes.first().seq, openedSecond.packet.changes.first().seq);
        QCOMPARE(openedFirst.packet.changes.first().fields.value(u"surname"_s).toString(),
                 openedSecond.packet.changes.first().fields.value(u"surname"_s).toString());
    }

    void v9BatchPayloadRejectsInvalidInput()
    {
        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-a"_s, 1) });

        V9HistoryGate::Packet invalid = packet;
        invalid.groupId.clear();
        auto sealed = V9BatchTransportPayload::seal(invalid, key);
        QVERIFY(!sealed.ok);
        QVERIFY(sealed.reason == V9BatchTransportPayload::Reason::InvalidPacket);

        invalid = packet;
        invalid.formatVersion = 2;
        sealed = V9BatchTransportPayload::seal(invalid, key);
        QVERIFY(!sealed.ok);
        QVERIFY(sealed.reason == V9BatchTransportPayload::Reason::InvalidPacket);

        const auto empty = V9BatchTransportPayload::open({}, key, v9PayloadContext());
        QVERIFY(!empty.ok);
        QVERIFY(empty.reason == V9BatchTransportPayload::Reason::MalformedPayload);

        QByteArray tooLargeHeader;
        {
            QDataStream stream(&tooLargeHeader, QIODevice::WriteOnly);
            stream.setVersion(QDataStream::Qt_6_0);
            stream.setByteOrder(QDataStream::BigEndian);
            stream << quint32(0xFFFFFFFF);
        }
        const auto badLength = V9BatchTransportPayload::open(tooLargeHeader, key, v9PayloadContext());
        QVERIFY(!badLength.ok);
        QVERIFY(badLength.reason == V9BatchTransportPayload::Reason::MalformedPayload
                || badLength.reason == V9BatchTransportPayload::Reason::TooLarge);
    }

    void v9BatchPayloadFeedsReceiveService()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-payload-receive.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);

        const QByteArray key(32, char(0x42));
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });
        const auto sealed = V9BatchTransportPayload::seal(packet, key);
        QVERIFY2(sealed.ok, qPrintable(sealed.error));
        const auto opened = V9BatchTransportPayload::open(sealed.bytes, key, v9PayloadContext());
        QVERIFY2(opened.ok, qPrintable(opened.error));

        const auto received = V9ReceiveService::receive(store, opened.packet);
        QVERIFY(received.status == V9ReceiveService::Status::Applied);
        QCOMPARE(received.applied, 1);
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 1);

        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);
        const VersionVector versionsBefore = store.versionVector();
        QByteArray bad = sealed.bytes;
        bad[bad.size() - 1] = char(bad[bad.size() - 1] ^ 0x01);
        const auto rejected = V9BatchTransportPayload::open(bad, key, v9PayloadContext());
        QVERIFY(!rejected.ok);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.versionVector(), versionsBefore);
    }

    void v9FileAdapterRoundTripAndIdenticalUploads()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-roundtrip.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter adapter(&remote, &store, key, v9PayloadContext());
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });

        const auto first = adapter.upload(packet);
        QVERIFY2(first.ok, qPrintable(first.error));
        QVERIFY(first.path.startsWith(u"Qupil-Sync2/changes/active-b/"_s));
        QCOMPARE(int(first.contentHash.size()), V9BatchTransportPayload::HashSize);
        QVERIFY(remote.files.contains(first.path));

        const auto second = adapter.upload(packet);
        QVERIFY2(second.ok, qPrintable(second.error));
        QVERIFY(second.path != first.path);
        QCOMPARE(second.contentHash, first.contentHash);
        QVERIFY(remote.files.contains(second.path));

        const auto received = adapter.receiveAll();
        QVERIFY2(received.ok, qPrintable(received.error));
        QCOMPARE(received.files, 2);
        QCOMPARE(received.packetsAccepted, 2);
        QCOMPARE(received.changesApplied, 1);
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 1);
        QCOMPARE(store.get(u"student"_s, u"gate-student"_s).value(u"surname"_s).toString(), u"Muster"_s);
    }

    void v9FileAdapterRejectsSameSeqConflict()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-conflict.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter adapter(&remote, &store, key, v9PayloadContext());

        Change one = v9GateChange(u"active-b"_s, 1, 9, u"row-conflict"_s);
        one.fields = { { u"surname"_s, u"Eins"_s } };
        Change two = v9GateChange(u"active-b"_s, 1, 9, u"row-conflict"_s);
        two.fields = { { u"surname"_s, u"Zwei"_s } };

        const auto first = adapter.upload(v9GatePacket({ one }));
        const auto second = adapter.upload(v9GatePacket({ two }));
        QVERIFY2(first.ok, qPrintable(first.error));
        QVERIFY2(second.ok, qPrintable(second.error));
        QVERIFY(first.path != second.path);

        const auto received = adapter.receiveAll();
        QVERIFY(!received.ok);
        QVERIFY(received.reason == V9BatchFileAdapter::Reason::Conflict);
        QVERIFY(!received.error.isEmpty());
        QCOMPARE(changeLogSnapshot(db), QStringList());
        QVERIFY(store.versionVector().isEmpty());
        QVERIFY(store.get(u"student"_s, u"row-conflict"_s).isEmpty());
    }

    void v9FileAdapterHandlesOverlapsAndLateVisibility()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-overlap.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter adapter(&remote, &store, key, v9PayloadContext());

        V9HistoryGate::Packet low = v9GatePacket({
            v9GateChange(u"active-b"_s, 1), v9GateChange(u"active-b"_s, 2), v9GateChange(u"active-b"_s, 3) });
        V9HistoryGate::Packet high = v9GatePacket({
            v9GateChange(u"active-b"_s, 2), v9GateChange(u"active-b"_s, 3), v9GateChange(u"active-b"_s, 4) });
        const auto lowUpload = adapter.upload(low);
        const auto highUpload = adapter.upload(high);
        QVERIFY2(lowUpload.ok, qPrintable(lowUpload.error));
        QVERIFY2(highUpload.ok, qPrintable(highUpload.error));

        // Late visibility: the high range is hidden during the first run.
        remote.hidden.insert(highUpload.path);
        const auto first = adapter.receiveAll();
        QVERIFY2(first.ok, qPrintable(first.error));
        QCOMPARE(first.files, 1);
        QCOMPARE(first.packetsAccepted, 1);
        QCOMPARE(first.changesApplied, 3);
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 3);

        remote.hidden.clear();
        const auto visible = adapter.receiveAll();
        QVERIFY2(visible.ok, qPrintable(visible.error));
        QCOMPARE(visible.files, 2);
        QCOMPARE(visible.packetsAccepted, 2);
        QCOMPARE(visible.changesApplied, 1);
        QCOMPARE(store.changesOf(u"active-b"_s, 0).size(), 4);
    }

    void v9FileAdapterRejectsManipulatedFileNameAndContent()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-manipulated.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter adapter(&remote, &store, key, v9PayloadContext());
        const auto uploaded = adapter.upload(v9GatePacket({ v9GateChange(u"active-b"_s, 1) }));
        QVERIFY2(uploaded.ok, qPrintable(uploaded.error));

        QByteArray data = remote.files.take(uploaded.path);
        const int slash = uploaded.path.lastIndexOf(u'/');
        const QString directory = uploaded.path.left(slash + 1);
        QStringList parts = uploaded.path.mid(slash + 1).split(u'_');
        QCOMPARE(parts.size(), 4);
        parts[2] = QString(64, QChar(u'0'));
        const QString wrongHashPath = directory + parts.join(u'_');
        remote.files.insert(wrongHashPath, data);

        const auto badName = adapter.receiveAll();
        QVERIFY(!badName.ok);
        QVERIFY(badName.reason == V9BatchFileAdapter::Reason::FilenameMismatch);
        QCOMPARE(changeLogSnapshot(db), QStringList());

        remote.files.clear();
        QString wrongOriginPath = uploaded.path;
        wrongOriginPath.replace(u"/active-b/"_s, u"/other-origin/"_s);
        QVERIFY(remote.makeFolder(u"Qupil-Sync2/changes/other-origin"_s));
        remote.files.insert(wrongOriginPath, data);
        const auto badOrigin = adapter.receiveAll();
        QVERIFY(!badOrigin.ok);
        QVERIFY(badOrigin.reason == V9BatchFileAdapter::Reason::FilenameMismatch);
        QCOMPARE(changeLogSnapshot(db), QStringList());

        remote.files.clear();
        remote.files.insert(uploaded.path, data);
        QByteArray tampered = data;
        tampered[tampered.size() - 1] = char(tampered[tampered.size() - 1] ^ 0x01);
        remote.files[uploaded.path] = tampered;
        const auto badContent = adapter.receiveAll();
        QVERIFY(!badContent.ok);
        QVERIFY(badContent.reason == V9BatchFileAdapter::Reason::CryptoFailed
                || badContent.reason == V9BatchFileAdapter::Reason::HashMismatch);
        QCOMPARE(changeLogSnapshot(db), QStringList());
    }

    void v9FileAdapterRejectsForeignGroupWithSameKey()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-foreign.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter sender(&remote, &store, key, v9PayloadContext());
        const auto uploaded = sender.upload(v9GatePacket({ v9GateChange(u"active-b"_s, 1) }));
        QVERIFY2(uploaded.ok, qPrintable(uploaded.error));

        V9BatchTransportPayload::ExpectedContext foreign = v9PayloadContext();
        foreign.groupId = u"group-e2"_s;
        V9BatchFileAdapter receiver(&remote, &store, key, foreign);
        const auto received = receiver.receiveAll();
        QVERIFY(!received.ok);
        QVERIFY(received.reason == V9BatchFileAdapter::Reason::ContextMismatch
                || received.reason == V9BatchFileAdapter::Reason::CryptoFailed);
        QCOMPARE(changeLogSnapshot(db), QStringList());
    }

    void v9FileAdapterRejectsWriteAndReadErrors()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-errors.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter adapter(&remote, &store, key, v9PayloadContext());
        const V9HistoryGate::Packet packet = v9GatePacket({ v9GateChange(u"active-b"_s, 1) });

        remote.failWrites = true;
        const auto failedWrite = adapter.upload(packet);
        QVERIFY(!failedWrite.ok);
        QVERIFY(failedWrite.reason == V9BatchFileAdapter::Reason::WriteFailed);

        remote.failWrites = false;
        remote.corruptNextWrite = true;
        const auto unconfirmed = adapter.upload(packet);
        QVERIFY(!unconfirmed.ok);
        QVERIFY(unconfirmed.reason == V9BatchFileAdapter::Reason::WriteUnconfirmed);

        remote.corruptNextWrite = false;
        remote.files.clear();
        const auto valid = adapter.upload(packet);
        QVERIFY2(valid.ok, qPrintable(valid.error));
        remote.failReads = true;
        const auto failedRead = adapter.receiveAll();
        QVERIFY(!failedRead.ok);
        QVERIFY(failedRead.reason == V9BatchFileAdapter::Reason::ReadFailed);
        remote.failReads = false;
        remote.offline = true;
        const auto failedList = adapter.receiveAll();
        QVERIFY(!failedList.ok);
        QVERIFY(failedList.reason == V9BatchFileAdapter::Reason::ListFailed);
    }

    void v9FileAdapterRejectsConflictWithLocalSameSeq()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-file-local-conflict.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        writeV9HistoryContext(db);
        const Change local = v9GateChange(u"active-b"_s, 1, 9, u"row-local-conflict"_s);
        Change localValue = local;
        localValue.fields = { { u"surname"_s, u"Lokal"_s } };
        QCOMPARE(store.applyRemote({ localValue }), 1);
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList clocksBefore = fieldClockSnapshot(db);

        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9BatchFileAdapter adapter(&remote, &store, key, v9PayloadContext());
        Change remoteValue = local;
        remoteValue.fields = { { u"surname"_s, u"Remote"_s } };
        const auto uploaded = adapter.upload(v9GatePacket({ remoteValue }));
        QVERIFY2(uploaded.ok, qPrintable(uploaded.error));

        const auto received = adapter.receiveAll();
        QVERIFY(!received.ok);
        QVERIFY(received.reason == V9BatchFileAdapter::Reason::Conflict);
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(store.get(u"student"_s, local.rowId).value(u"surname"_s).toString(), u"Lokal"_s);
    }

    void v9SyncWorkerTwoDeviceRoundTrip()
    {
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-1.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-1.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());

        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        const auto first = wa.sync();
        QVERIFY2(first.status == V9SyncWorker::Status::Ok, qPrintable(first.error));
        QCOMPARE(first.uploadedBatches, 1);
        QCOMPARE(first.remoteFiles, 0);
        QCOMPARE(remote.files.size(), 1);

        const auto second = wb.sync();
        QVERIFY2(second.status == V9SyncWorker::Status::Ok, qPrintable(second.error));
        QCOMPARE(second.remoteFiles, 1);
        QCOMPARE(second.receivedPackets, 1);
        QCOMPARE(second.appliedChanges, 1);
        QCOMPARE(second.uploadedBatches, 0);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);
        QCOMPARE(sb.changesOf(a.deviceId(), 0).size(), 1);
        QCOMPARE(changeHistory(a), changeHistory(b));
        QCOMPARE(fieldClockTimes(b, u"student"_s, id), fieldClockTimes(a, u"student"_s, id));
    }

    void v9SyncWorkerTwoDeviceChangesConverge()
    {
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-2.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-2.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());

        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(sa.update(u"student"_s, id, { { u"phone"_s, u"111"_s } }));
        QVERIFY(sb.update(u"student"_s, id, { { u"email"_s, u"b@example.invalid"_s } }));

        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);

        QCOMPARE(sa.get(u"student"_s, id), sb.get(u"student"_s, id));
        QCOMPARE(sa.get(u"student"_s, id).value(u"phone"_s).toString(), u"111"_s);
        QCOMPARE(sa.get(u"student"_s, id).value(u"email"_s).toString(), u"b@example.invalid"_s);
        QCOMPARE(changeHistory(a), changeHistory(b));
        QCOMPARE(fieldClockTimes(a, u"student"_s, id), fieldClockTimes(b, u"student"_s, id));
    }

    void v9SyncWorkerThreeDevicesConverge()
    {
        Database a, b, c;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-3.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-3.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(c, file(u"v9-sync-c-3.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b), sc(&c);
        const QStringList active { a.deviceId(), b.deviceId(), c.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        writeV9GroupContext(c, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());
        V9SyncWorker wc(&sc, &remote, key, v9PayloadContext());

        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wc.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(sa.update(u"student"_s, id, { { u"phone"_s, u"111"_s } }));
        QVERIFY(sb.update(u"student"_s, id, { { u"email"_s, u"b@example.invalid"_s } }));
        QVERIFY(sc.update(u"student"_s, id, { { u"notes"_s, u"note-c"_s } }));

        // A -> B -> C -> A -> C -> B
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wc.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wc.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);

        const QVariantMap expected = sa.get(u"student"_s, id);
        QCOMPARE(sa.get(u"student"_s, id), expected);
        QCOMPARE(sb.get(u"student"_s, id), expected);
        QCOMPARE(sc.get(u"student"_s, id), expected);
        QCOMPARE(expected.value(u"phone"_s).toString(), u"111"_s);
        QCOMPARE(expected.value(u"email"_s).toString(), u"b@example.invalid"_s);
        QCOMPARE(expected.value(u"notes"_s).toString(), u"note-c"_s);
        QCOMPARE(changeHistory(a), changeHistory(b));
        QCOMPARE(changeHistory(a), changeHistory(c));
        QCOMPARE(fieldClockTimes(a, u"student"_s, id), fieldClockTimes(b, u"student"_s, id));
        QCOMPARE(fieldClockTimes(a, u"student"_s, id), fieldClockTimes(c, u"student"_s, id));
    }

    void v9SyncWorkerRepeatedSyncCreatesNoNewFiles()
    {
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-4.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-4.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        const int filesAfterFirst = remote.files.size();
        QCOMPARE(filesAfterFirst, 1);

        V9SyncWorker freshA(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker freshB(&sb, &remote, key, v9PayloadContext());
        const auto aAgain = freshA.sync();
        const auto bAgain = freshB.sync();
        QVERIFY2(aAgain.status == V9SyncWorker::Status::Ok, qPrintable(aAgain.error));
        QVERIFY2(bAgain.status == V9SyncWorker::Status::Ok, qPrintable(bAgain.error));
        QCOMPARE(aAgain.uploadedBatches, 0);
        QCOMPARE(bAgain.uploadedBatches, 0);
        QCOMPARE(remote.files.size(), filesAfterFirst);
        QCOMPARE(sa.get(u"student"_s, id), sb.get(u"student"_s, id));
    }

    void v9SyncWorkerRelaysForeignActiveOrigin()
    {
        Database a, b, c;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-5.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-5.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(c, file(u"v9-sync-c-5.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b), sc(&c);
        const QStringList active { a.deviceId(), b.deviceId(), c.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        writeV9GroupContext(c, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());
        V9SyncWorker wc(&sc, &remote, key, v9PayloadContext());

        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QCOMPARE(sb.applyRemote(sa.changesOf(a.deviceId(), 0)), 1);
        const auto relayed = wb.sync();
        QVERIFY2(relayed.status == V9SyncWorker::Status::Ok, qPrintable(relayed.error));
        QCOMPARE(relayed.uploadedBatches, 1);
        QCOMPARE(remote.files.size(), 1);
        QVERIFY(remote.files.firstKey().contains(u"/changes/"_s + a.deviceId() + u'/'));
        QCOMPARE(wc.sync().status, V9SyncWorker::Status::Ok);
        QCOMPARE(sc.changesOf(a.deviceId(), 0).size(), 1);
        QCOMPARE(sc.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);
        QVERIFY(sc.changesOf(b.deviceId(), 0).isEmpty());
    }

    void v9SyncWorkerRejectsSameSeqConflictBeforeUpload()
    {
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-6.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-6.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());
        const QString row = u"row-sync-conflict"_s;
        Change x = v9GateChange(a.deviceId(), 1, 9, row);
        x.fields = { { u"surname"_s, u"X"_s } };
        Change y = x;
        y.fields = { { u"surname"_s, u"Y"_s } };
        QCOMPARE(sa.applyRemote({ x }), 1);
        QCOMPARE(sb.applyRemote({ y }), 1);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(remote.files.size(), 1);
        const auto conflict = wb.sync();
        QVERIFY(conflict.status == V9SyncWorker::Status::Conflict);
        QVERIFY(conflict.reason == V9SyncWorker::Reason::Conflict);
        QCOMPARE(conflict.uploadedBatches, 0);
        QCOMPARE(remote.files.size(), 1);
        QCOMPARE(sb.get(u"student"_s, row).value(u"surname"_s).toString(), u"Y"_s);
        QCOMPARE(sb.changesOf(a.deviceId(), 0).size(), 1);
    }

    void v9SyncWorkerHandlesLateVisibilityAndRetryErrors()
    {
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-7.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-7.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeV9GroupContext(a, active);
        writeV9GroupContext(b, active);
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        V9SyncWorker wb(&sb, &remote, key, v9PayloadContext());
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        const QString visiblePath = remote.files.firstKey();
        remote.hidden.insert(visiblePath);
        const auto hidden = wb.sync();
        QVERIFY2(hidden.status == V9SyncWorker::Status::Ok, qPrintable(hidden.error));
        QCOMPARE(hidden.remoteFiles, 0);
        QVERIFY(sb.get(u"student"_s, id).isEmpty());
        remote.hidden.clear();
        const auto late = wb.sync();
        QVERIFY2(late.status == V9SyncWorker::Status::Ok, qPrintable(late.error));
        QCOMPARE(late.remoteFiles, 1);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);

        QVERIFY(sa.update(u"student"_s, id, { { u"phone"_s, u"111"_s } }));
        remote.failWrites = true;
        const auto failedUpload = wa.sync();
        QVERIFY(failedUpload.status == V9SyncWorker::Status::Error);
        QVERIFY(failedUpload.reason == V9SyncWorker::Reason::UploadFailed);
        remote.failWrites = false;
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(sb.get(u"student"_s, id).value(u"phone"_s).toString(), u"111"_s);

        remote.failReads = true;
        const auto failedRead = wb.sync();
        QVERIFY(failedRead.status == V9SyncWorker::Status::Error);
        QVERIFY(failedRead.reason == V9SyncWorker::Reason::ReceiveFailed);
        remote.failReads = false;
        QCOMPARE(wb.sync().status, V9SyncWorker::Status::Ok);
    }

    void v9SyncWorkerRejectsInnerSequenceGap()
    {
        Database a;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-gap.db"_s), true, &error), qPrintable(error));
        Store sa(&a);
        writeV9GroupContext(a, { a.deviceId() });
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));
        V9SyncWorker worker(&sa, &remote, key, v9PayloadContext());

        for (const qint64 seq : { qint64(1), qint64(2), qint64(4) }) {
            Change change = v9GateChange(a.deviceId(), seq, 9, u"row-gap"_s);
            change.fields = { { u"surname"_s, u"Seq"_s + QString::number(seq) } };
            QCOMPARE(sa.applyRemote({ change }), 1);
        }
        QCOMPARE(sa.changesOf(a.deviceId(), 0).size(), 3);

        const auto result = worker.sync();
        QVERIFY(result.status == V9SyncWorker::Status::Error);
        QVERIFY(result.reason == V9SyncWorker::Reason::SequenceGap);
        QCOMPARE(result.uploadedBatches, 0);
        QVERIFY(remote.files.isEmpty());
        QCOMPARE(sa.changesOf(a.deviceId(), 0).size(), 3);
    }

    void v9SyncWorkerRejectsClosedOriginAndForeignGroup()
    {
        QString error;
        MemoryFolder remote;
        const QByteArray key(32, char(0x42));

        // A closed V8 origin with historical log rows must stop the V9 worker.
        Database closedDb;
        QVERIFY2(DatabaseTestAccess::openV9(closedDb, file(u"v9-sync-closed-8.db"_s), true, &error),
                 qPrintable(error));
        Store closedStore(&closedDb);
        writeV9GroupContext(closedDb, { closedDb.deviceId() });
        V9SyncWorker closedWorker(&closedStore, &remote, key, v9PayloadContext());
        // A compacted V8 history has gaps. It must never be mistaken for the
        // active, contiguous V9 history or for a publishable V9 batch.
        for (const qint64 seq : { qint64(1), qint64(2), qint64(4) }) {
            Change closed = v9GateChange(u"v8-old"_s, seq, 9, u"row-closed"_s);
            QCOMPARE(closedStore.applyRemote({ closed }), 1);
        }
        QCOMPARE(closedStore.changesOf(u"v8-old"_s, 0).size(), 3);
        const auto rejectedOrigin = closedWorker.sync();
        QVERIFY(rejectedOrigin.status == V9SyncWorker::Status::Rejected);
        QVERIFY(rejectedOrigin.reason == V9SyncWorker::Reason::UnexpectedOrigin);
        QCOMPARE(rejectedOrigin.uploadedBatches, 0);
        QVERIFY(remote.files.isEmpty());

        // A legitimate E1 change for the foreign-group check.
        Database a;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"v9-sync-a-8.db"_s), true, &error), qPrintable(error));
        Store sa(&a);
        writeV9GroupContext(a, { a.deviceId() });
        V9SyncWorker wa(&sa, &remote, key, v9PayloadContext());
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(remote.files.size(), 1);

        Database b;
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"v9-sync-b-8.db"_s), true, &error), qPrintable(error));
        Store sb(&b);
        writeV9GroupContext(b, { b.deviceId() }, u"group-e2"_s);
        V9BatchTransportPayload::ExpectedContext foreign = v9PayloadContext();
        foreign.groupId = u"group-e2"_s;
        V9SyncWorker wb(&sb, &remote, key, foreign);
        const auto rejectedGroup = wb.sync();
        QVERIFY(rejectedGroup.status == V9SyncWorker::Status::Rejected);
        QVERIFY(rejectedGroup.reason == V9SyncWorker::Reason::ContextMismatch);
        QCOMPARE(rejectedGroup.uploadedBatches, 0);
        QVERIFY(sb.get(u"student"_s, id).isEmpty());
    }

    void v9MigrationWithoutApprovalLeavesFileUntouched()
    {
        const QString path = file(u"v8-no-approval.db"_s);
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        }
        const QByteArray before = contents(path);
        const QByteArray walBefore = contents(path + u"-wal"_s);
        const QByteArray shmBefore = contents(path + u"-shm"_s);

        Database db;
        QString error;
        QVERIFY(!DatabaseTestAccess::openV9(db, path, false, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(contents(path), before);
        QCOMPARE(contents(path + u"-wal"_s), walBefore);
        QCOMPARE(contents(path + u"-shm"_s), shmBefore);
        QCOMPARE(Database::schemaVersionOf(path), 8);
    }

    void v9MigrationWithoutApprovalKeepsWalAndShm()
    {
        const QString path = file(u"v8-wal-no-approval.db"_s);
        Database openDb;
        QVERIFY(openDb.open(path));
        QSqlQuery q(openDb.connection());
        QVERIFY(q.exec(u"PRAGMA wal_autocheckpoint = 0"_s));
        Store store(&openDb);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        QVERIFY(QFileInfo(path + u"-wal"_s).size() > 0);
        QVERIFY(QFileInfo(path + u"-shm"_s).size() > 0);
        const QByteArray walBefore = contents(path + u"-wal"_s);
        const QByteArray shmBefore = contents(path + u"-shm"_s);

        Database attempt;
        QString error;
        QVERIFY(!DatabaseTestAccess::openV9(attempt, path, false, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(attempt.schemaVersion(), 0);
        QCOMPARE(contents(path + u"-wal"_s), walBefore);
        QCOMPARE(contents(path + u"-shm"_s), shmBefore);
    }

    void v8CrashWithWalOpensAndKeepsChanges()
    {
        const QString path = file(u"v8-crash.db"_s);
        QProcess writer;
        writer.start(walWriterPath(), { path });
        QVERIFY2(writer.waitForStarted(10000), qPrintable(writer.errorString()));

        QByteArray ready;
        QElapsedTimer readyTimer;
        readyTimer.start();
        while (!ready.contains("QUPIL_WAL_READY") && readyTimer.elapsed() < 30000) {
            if (writer.waitForReadyRead(1000))
                ready += writer.readAllStandardOutput();
            else if (writer.state() == QProcess::NotRunning)
                break;
        }
        if (!ready.contains("QUPIL_WAL_READY")) {
            writer.kill();
            writer.waitForFinished(5000);
            QFAIL(qPrintable(u"tst_v8_wal_writer did not become ready: "_s + QString::fromUtf8(ready)
                             + QString::fromUtf8(writer.readAllStandardError())));
        }

        // Wait until the committed WAL is visible, then stop the helper. Its
        // connection stays open until this kill, so SQLite cannot checkpoint.
        qint64 walBeforeKill = 0;
        QElapsedTimer walTimer;
        walTimer.start();
        while ((walBeforeKill = QFileInfo(path + u"-wal"_s).size()) == 0 && walTimer.elapsed() < 5000)
            QThread::msleep(50);
        writer.kill();
        QVERIFY2(writer.waitForFinished(30000), "tst_v8_wal_writer did not terminate");
        QCOMPARE(writer.state(), QProcess::NotRunning);
        // TerminateProcess may report NormalExit on Windows, so do not check
        // exitStatus() or exitCode() here.
        QVERIFY2(walBeforeKill > 0, "No WAL was visible while the writer was running");
        QVERIFY2(QFileInfo::exists(path + u"-wal"_s), "The WAL disappeared after terminating the writer");
        QVERIFY2(QFileInfo(path + u"-wal"_s).size() > 0, "The WAL is empty after terminating the writer");

        Database db;
        QString error;
        QVERIFY2(db.open(path, &error), qPrintable(error));
        QCOMPARE(db.schemaVersion(), 8);
        Store store(&db);
        const auto students = store.select(u"student"_s, u"surname = ?"_s, { u"Absturz"_s });
        QCOMPARE(students.size(), 1);
        QCOMPARE(students.first().value(u"forename"_s).toString(), u"Lena"_s);
        QCOMPARE(students.first().value(u"phone"_s).toString(), u"0123"_s);
    }

    void schemaVersionOnlyInWalIsDetected()
    {
        const QString path = file(u"v8-version-in-wal.db"_s);
        Database writer;
        QVERIFY(writer.open(path));
        QSqlQuery q(writer.connection());
        QVERIFY(q.exec(u"PRAGMA wal_autocheckpoint = 0"_s));
        QVERIFY(writer.setMeta(u"schema_version"_s, u"9"_s));   // committed in the WAL

        Database db;
        QString error;
        QVERIFY(!db.open(path, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
    }

    void v8OpenRejectsLiveV9DatabaseWithWal()
    {
        const QString path = file(u"v9-live-wal.db"_s);
        Database openV9;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(openV9, path, true, &error), qPrintable(error));
        Store store(&openV9);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        QVERIFY(QFileInfo(path + u"-wal"_s).size() > 0);
        QVERIFY(QFileInfo(path + u"-shm"_s).size() > 0);
        const QByteArray mainBefore = contents(path);
        const QByteArray walBefore = contents(path + u"-wal"_s);

        Database v8;
        QVERIFY(!v8.open(path, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(v8.schemaVersion(), 0);
        QCOMPARE(contents(path), mainBefore);
        QCOMPARE(contents(path + u"-wal"_s), walBefore);
        // The transient SHM lock state may change during the read-only check;
        // committed data, the main database and the WAL must not.
    }

    void v8OpenRejectsV9DatabaseWithoutChanges()
    {
        const QString path = file(u"v9-for-v8.db"_s);
        {
            Database db;
            QString error;
            QVERIFY2(DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(error));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        }
        const QByteArray before = contents(path);
        const QByteArray walBefore = contents(path + u"-wal"_s);

        Database db;
        QString error;
        QVERIFY(!db.open(path, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(contents(path), before);
        QCOMPARE(contents(path + u"-wal"_s), walBefore);
        // Transient SHM lock state may change; committed data/WAL must not.
        QCOMPARE(Database::schemaVersionOf(path), 9);
    }

    void incompleteV9DatabaseIsRejected()
    {
        const QString path = file(u"v9-incomplete.db"_s);
        {
            Database db;
            QVERIFY(db.open(path));
            QVERIFY(db.setMeta(u"schema_version"_s, u"9"_s));
        }

        Database db;
        QString error;
        QVERIFY(!DatabaseTestAccess::openV9(db, path, true, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(Database::schemaVersionOf(path), 9);
    }

    void wrongV9ColumnDefinitionsAreRejected()
    {
        const QStringList wrongDefinitions {
            u"TEXT NOT NULL DEFAULT 'wrong'"_s,   // wrong default
            u"INTEGER NOT NULL DEFAULT ''"_s,     // wrong type
            u"TEXT DEFAULT ''"_s,                 // not NOT NULL
        };
        for (int i = 0; i < wrongDefinitions.size(); ++i) {
            const QString path = file(u"v9-wrong-definition-%1.db"_s.arg(i));
            {
                Database db;
                QVERIFY(db.open(path));
                QSqlQuery q(db.connection());
                QVERIFY(q.exec(u"ALTER TABLE student_archive ADD COLUMN internal_content %1"_s.arg(
                    wrongDefinitions.at(i))));
                QVERIFY(q.exec(u"ALTER TABLE student_archive ADD COLUMN format_version "
                               u"INTEGER NOT NULL DEFAULT 0"_s));
                QVERIFY(q.exec(u"ALTER TABLE change_log ADD COLUMN schema INTEGER NOT NULL DEFAULT -1"_s));
                QVERIFY(db.setMeta(u"schema_version"_s, u"9"_s));
            }

            Database db;
            QString error;
            QVERIFY(!DatabaseTestAccess::openV9(db, path, true, &error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(db.schemaVersion(), 0);
            QCOMPARE(Database::schemaVersionOf(path), 9);
        }
    }

    void failedV9MigrationRollsBack()
    {
        const QString path = file(u"v9-rollback.db"_s);
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"DROP TABLE change_log"_s));   // force the last V9 ALTER to fail
        }

        Database db;
        QString error;
        QVERIFY(!DatabaseTestAccess::openV9(db, path, true, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(Database::schemaVersionOf(path), 8);

        Database check;
        QVERIFY(check.open(path));
        QVERIFY(!hasColumn(check, u"student_archive"_s, u"internal_content"_s));
        QVERIFY(!hasColumn(check, u"student_archive"_s, u"format_version"_s));
        QCOMPARE(check.schemaVersion(), 8);
    }

    void v9CompactionKeepsSchemaOrigin()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-compact.db"_s), true, &error), qPrintable(error));
        db.clock().setWallClock(&TestCore::fakeWall);
        Store store(&db);

        const QString localId = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                             { u"forename"_s, u"Lena"_s } });
        QVERIFY(!localId.isEmpty());
        QVERIFY(store.update(u"student"_s, localId, { { u"forename"_s, u"Lea"_s } }));
        QVERIFY(store.update(u"student"_s, localId, { { u"phone"_s, u"0123"_s } }));
        const QString device = db.deviceId();
        const QList<Change> localBefore = store.changesOf(device, 0);
        QCOMPARE(localBefore.size(), 3);

        const QString origin9 = u"0190a0b0-0000-7000-8000-0000000000b1"_s;
        const QString row9 = newId();
        Change nine1;
        nine1.origin = origin9;
        nine1.seq = 1;
        nine1.time = HybridClock::make(1'900'000'000'000, 0);
        nine1.entity = u"student"_s;
        nine1.rowId = row9;
        nine1.fields = { { u"surname"_s, u"Remote9"_s } };
        nine1.schema = 9;
        Change nine2;
        nine2.origin = origin9;
        nine2.seq = 2;
        nine2.time = nine1.time + 1000;
        nine2.entity = u"student"_s;
        nine2.rowId = row9;
        nine2.fields = { { u"forename"_s, u"Remote"_s } };
        nine2.schema = 9;
        QCOMPARE(store.applyRemote({ nine1, nine2 }), 2);

        const QString origin8 = u"0190a0b0-0000-7000-8000-0000000000b6"_s;
        const QString row8 = newId();
        Change eight1;
        eight1.origin = origin8;
        eight1.seq = 1;
        eight1.time = HybridClock::make(1'900'000'000'500, 0);
        eight1.entity = u"student"_s;
        eight1.rowId = row8;
        eight1.fields = { { u"surname"_s, u"Remote8"_s } };
        eight1.schema = 8;
        Change eight2 = eight1;
        eight2.seq = 2;
        eight2.time = eight1.time + 1000;
        eight2.fields = { { u"forename"_s, u"Remote8Forename"_s } };
        QCOMPARE(store.applyRemote({ eight1, eight2 }), 2);

        const QString originMix = u"0190a0b0-0000-7000-8000-0000000000b2"_s;
        const QString rowMix = newId();
        Change mix8;
        mix8.origin = originMix;
        mix8.seq = 1;
        mix8.time = HybridClock::make(1'900'000'001'000, 0);
        mix8.entity = u"student"_s;
        mix8.rowId = rowMix;
        mix8.fields = { { u"surname"_s, u"Mix8"_s } };
        mix8.schema = 8;
        Change mix9 = mix8;
        mix9.seq = 2;
        mix9.time = mix8.time + 1000;
        mix9.fields = { { u"forename"_s, u"Mix9"_s } };
        mix9.schema = 9;
        QCOMPARE(store.applyRemote({ mix8, mix9 }), 2);

        const QString originUnknown = u"0190a0b0-0000-7000-8000-0000000000b3"_s;
        const QString rowUnknown = newId();
        Change unknown1;
        unknown1.origin = originUnknown;
        unknown1.seq = 1;
        unknown1.time = HybridClock::make(1'900'000'002'000, 0);
        unknown1.entity = u"student"_s;
        unknown1.rowId = rowUnknown;
        unknown1.fields = { { u"surname"_s, u"Unknown"_s } };
        unknown1.schema = Change::SchemaUnknown;
        Change unknown2 = unknown1;
        unknown2.seq = 2;
        unknown2.time = unknown1.time + 1000;
        unknown2.fields = { { u"forename"_s, u"Unknown2"_s } };
        QCOMPARE(store.applyRemote({ unknown1, unknown2 }), 2);

        const QString originUnknownMix = u"0190a0b0-0000-7000-8000-0000000000b5"_s;
        const QString rowUnknownMix = newId();
        Change unknownMix1;
        unknownMix1.origin = originUnknownMix;
        unknownMix1.seq = 1;
        unknownMix1.time = HybridClock::make(1'900'000'003'000, 0);
        unknownMix1.entity = u"student"_s;
        unknownMix1.rowId = rowUnknownMix;
        unknownMix1.fields = { { u"surname"_s, u"UnknownMix"_s } };
        unknownMix1.schema = Change::SchemaUnknown;
        Change unknownMix2 = unknownMix1;
        unknownMix2.seq = 2;
        unknownMix2.time = unknownMix1.time + 1000;
        unknownMix2.fields = { { u"forename"_s, u"KnownMix"_s } };
        unknownMix2.schema = 9;
        QCOMPARE(store.applyRemote({ unknownMix1, unknownMix2 }), 2);

        QVERIFY2(db.compactChangeLog(&error), qPrintable(error));

        // Local and remote changes of the same known schema are merged.
        const QList<Change> localAfter = store.changesOf(device, 0);
        QCOMPARE(localAfter.size(), 1);
        QCOMPARE(localAfter.first().seq, localBefore.last().seq);
        QCOMPARE(localAfter.first().time, localBefore.last().time);
        QCOMPARE(localAfter.first().schema, 9);
        QCOMPARE(localAfter.first().fields.value(u"forename"_s).toString(), u"Lea"_s);
        QCOMPARE(localAfter.first().fields.value(u"phone"_s).toString(), u"0123"_s);

        const QList<Change> nineAfter = store.changesOf(origin9, 0);
        QCOMPARE(nineAfter.size(), 1);
        QCOMPARE(nineAfter.first().seq, nine2.seq);
        QCOMPARE(nineAfter.first().time, nine2.time);
        QCOMPARE(nineAfter.first().schema, 9);
        QCOMPARE(nineAfter.first().fields.value(u"surname"_s).toString(), u"Remote9"_s);
        QCOMPARE(nineAfter.first().fields.value(u"forename"_s).toString(), u"Remote"_s);

        const QList<Change> eightAfter = store.changesOf(origin8, 0);
        QCOMPARE(eightAfter.size(), 1);
        QCOMPARE(eightAfter.first().seq, eight2.seq);
        QCOMPARE(eightAfter.first().time, eight2.time);
        QCOMPARE(eightAfter.first().schema, 8);
        QCOMPARE(eightAfter.first().fields.value(u"surname"_s).toString(), u"Remote8"_s);
        QCOMPARE(eightAfter.first().fields.value(u"forename"_s).toString(), u"Remote8Forename"_s);

        // Different known schemas and unknown origin stay separate.
        const QList<Change> mixAfter = store.changesOf(originMix, 0);
        QCOMPARE(mixAfter.size(), 2);
        QCOMPARE(mixAfter.at(0).schema, 8);
        QCOMPARE(mixAfter.at(1).schema, 9);
        QCOMPARE(mixAfter.at(0).seq, 1);
        QCOMPARE(mixAfter.at(1).seq, 2);
        QCOMPARE(mixAfter.at(0).time, mix8.time);
        QCOMPARE(mixAfter.at(1).time, mix9.time);
        QCOMPARE(mixAfter.at(0).fields, mix8.fields);
        QCOMPARE(mixAfter.at(1).fields, mix9.fields);

        const QList<Change> unknownAfter = store.changesOf(originUnknown, 0);
        QCOMPARE(unknownAfter.size(), 2);
        QCOMPARE(unknownAfter.at(0).schema, Change::SchemaUnknown);
        QCOMPARE(unknownAfter.at(1).schema, Change::SchemaUnknown);
        QCOMPARE(unknownAfter.at(0).seq, 1);
        QCOMPARE(unknownAfter.at(1).seq, 2);
        QCOMPARE(unknownAfter.at(0).time, unknown1.time);
        QCOMPARE(unknownAfter.at(1).time, unknown2.time);
        QCOMPARE(unknownAfter.at(0).fields, unknown1.fields);
        QCOMPARE(unknownAfter.at(1).fields, unknown2.fields);

        const QList<Change> unknownMixAfter = store.changesOf(originUnknownMix, 0);
        QCOMPARE(unknownMixAfter.size(), 2);
        QCOMPARE(unknownMixAfter.at(0).schema, Change::SchemaUnknown);
        QCOMPARE(unknownMixAfter.at(1).schema, 9);
        QCOMPARE(unknownMixAfter.at(0).seq, 1);
        QCOMPARE(unknownMixAfter.at(1).seq, 2);
        QCOMPARE(unknownMixAfter.at(0).fields, unknownMix1.fields);
        QCOMPARE(unknownMixAfter.at(1).fields, unknownMix2.fields);

        QVERIFY(hasColumn(db, u"change_log"_s, u"schema"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"internal_content"_s));
        QVERIFY(hasColumn(db, u"student_archive"_s, u"format_version"_s));

        // A second run is a no-op for log, schema and clocks.
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList schemasBefore = changeLogSchemaSnapshot(db.connection());
        const QStringList clocksBefore = fieldClockSnapshot(db);
        QVERIFY2(db.compactChangeLog(&error), qPrintable(error));
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(changeLogSchemaSnapshot(db.connection()), schemasBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);

        // Field clocks still decide Last Writer Wins after compaction.
        QCOMPARE(store.get(u"student"_s, localId).value(u"forename"_s).toString(), u"Lea"_s);
        Change older;
        older.origin = u"0190a0b0-0000-7000-8000-0000000000b4"_s;
        older.seq = 1;
        older.time = localBefore.last().time - 1;
        older.entity = u"student"_s;
        older.rowId = localId;
        older.fields = { { u"forename"_s, u"Alt"_s } };
        older.schema = 9;
        QCOMPARE(store.applyRemote({ older }), 0);
        QCOMPARE(store.get(u"student"_s, localId).value(u"forename"_s).toString(), u"Lea"_s);

        Change newer = older;
        newer.seq = 2;
        newer.time = localBefore.last().time + 1000;
        newer.fields = { { u"forename"_s, u"Neu"_s } };
        QCOMPARE(store.applyRemote({ newer }), 1);
        QCOMPARE(store.get(u"student"_s, localId).value(u"forename"_s).toString(), u"Neu"_s);

        const auto roundTrip = SyncFormat::decodeV3(SyncFormat::encodeV3(store.changesOf(origin9, 0)));
        QVERIFY(roundTrip);
        QCOMPARE(roundTrip->first().schema, 9);
    }

    void v9CompactionRejectsInvalidSchemaOrigins()
    {
        for (const int invalid : { 0, -2, 10 }) {
            Database db;
            QString error;
            QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-compact-invalid-%1.db"_s.arg(invalid)), true, &error),
                     qPrintable(error));
            Store store(&db);
            const QString id = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
            QVERIFY(!id.isEmpty());
            QVERIFY(store.update(u"student"_s, id, { { u"forename"_s, u"Lena"_s } }));

            QSqlQuery q(db.connection());
            q.prepare(u"UPDATE change_log SET schema = ?"_s);
            q.addBindValue(invalid);
            QVERIFY(q.exec());

            const QStringList logBefore = changeLogSnapshot(db);
            const QStringList schemasBefore = changeLogSchemaSnapshot(db.connection());
            const QStringList clocksBefore = fieldClockSnapshot(db);
            QCOMPARE(store.changesOf(db.deviceId(), 0).size(), 2);

            QVERIFY(!db.compactChangeLog(&error));
            QVERIFY2(error.contains(u"schema version"_s), qPrintable(error));
            QCOMPARE(changeLogSnapshot(db), logBefore);
            QCOMPARE(changeLogSchemaSnapshot(db.connection()), schemasBefore);
            QCOMPARE(fieldClockSnapshot(db), clocksBefore);
            QCOMPARE(store.changesOf(db.deviceId(), 0).size(), 2);
            QCOMPARE(db.schemaVersion(), 9);
            QVERIFY(hasColumn(db, u"change_log"_s, u"schema"_s));
        }
    }

    void v9CompactionRollsBackOnFailure()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-compact-rollback.db"_s), true, &error),
                 qPrintable(error));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                             { u"forename"_s, u"Lena"_s } }).isEmpty());
        QVERIFY(store.update(u"student"_s, store.select(u"student"_s).first().value(u"id"_s).toString(),
                             { { u"phone"_s, u"0123"_s } }));

        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList schemasBefore = changeLogSchemaSnapshot(db.connection());
        const QStringList clocksBefore = fieldClockSnapshot(db);

        // A view with the name of the second rebuild table makes the compaction
        // fail after change_log was already rebuilt.
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"CREATE VIEW field_clock_new AS SELECT 1 AS x"_s));
        QVERIFY(!db.compactChangeLog(&error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(changeLogSchemaSnapshot(db.connection()), schemasBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(db.schemaVersion(), 9);
        QVERIFY(hasColumn(db, u"change_log"_s, u"schema"_s));
        QVERIFY(q.exec(u"DROP VIEW field_clock_new"_s));
    }

    void v9CompactionAbortsOnConcurrentSchemaChange()
    {
        const QString path = file(u"v9-compact-race.db"_s);
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(error));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        const QStringList logBefore = changeLogSnapshot(db);
        const QStringList schemasBefore = changeLogSchemaSnapshot(db.connection());
        const QStringList clocksBefore = fieldClockSnapshot(db);

        DatabaseTestAccess::setCompactCheckHook(db, [&]() {
            const QString connection = u"qupil-compact-race-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
            bool ok = false;
            {
                QSqlDatabase other = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
                other.setDatabaseName(path);
                if (other.open()) {
                    QSqlQuery q(other);
                    ok = q.exec(u"PRAGMA busy_timeout = 10000"_s)
                         && q.exec(u"ALTER TABLE change_log ADD COLUMN extra TEXT"_s);
                    other.close();
                }
            }
            QSqlDatabase::removeDatabase(connection);
            return ok;
        });

        QVERIFY(!db.compactChangeLog(&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(hasColumn(db, u"change_log"_s, u"extra"_s));
        QCOMPARE(changeLogSnapshot(db), logBefore);
        QCOMPARE(changeLogSchemaSnapshot(db.connection()), schemasBefore);
        QCOMPARE(fieldClockSnapshot(db), clocksBefore);
        QCOMPARE(db.schemaVersion(), 9);
    }

    void incompleteV9InDeleteModeIsRejectedWithoutChanges()
    {
        const QString path = file(u"v9-incomplete-delete.db"_s);
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            QVERIFY(!store.create(u"student_archive"_s, { { u"surname"_s, u"Muster"_s },
                                                          { u"content"_s, u"<p>alt</p>"_s } })
                         .isEmpty());
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"PRAGMA wal_checkpoint(TRUNCATE)"_s));
            QVERIFY(q.exec(u"PRAGMA journal_mode = DELETE"_s));
            QVERIFY(q.next());
            QCOMPARE(q.value(0).toString().toLower(), u"delete"_s);
            QVERIFY(q.exec(u"ALTER TABLE student_archive ADD COLUMN internal_content TEXT NOT NULL DEFAULT ''"_s));
            QVERIFY(db.setMeta(u"schema_version"_s, u"9"_s));
        }
        QCOMPARE(journalMode(path), u"delete"_s);
        const QByteArray before = contents(path);
        QCOMPARE(Database::schemaVersionOf(path), 9);

        Database db;
        QString error;
        QVERIFY(!DatabaseTestAccess::openV9(db, path, true, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(journalMode(path), u"delete"_s);
        QCOMPARE(contents(path), before);
        QCOMPARE(Database::schemaVersionOf(path), 9);
    }

    void strictSchemaVersionValidation()
    {
        struct Case
        {
            QString name;
            QString value;
            bool nullValue = false;
            bool remove = false;
        };
        const QList<Case> cases {
            { u"unknown"_s, u"unbekannt"_s },
            { u"empty"_s, u""_s },
            { u"zero"_s, u"0"_s },
            { u"negative"_s, u"-1"_s },
            { u"newer"_s, u"10"_s },
            { u"null"_s, QString(), true, false },
            { u"missing"_s, QString(), false, true },
        };

        for (const Case &c : cases) {
            const QString path = file(u"version-%1.db"_s.arg(c.name));
            {
                Database db;
                QVERIFY(db.open(path));
                Store store(&db);
                QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
                QSqlQuery q(db.connection());
                if (c.remove) {
                    QVERIFY(q.exec(u"DELETE FROM meta WHERE key = 'schema_version'"_s));
                } else if (c.nullValue) {
                    QVERIFY(q.exec(u"UPDATE meta SET value = NULL WHERE key = 'schema_version'"_s));
                } else {
                    q.prepare(u"UPDATE meta SET value = ? WHERE key = 'schema_version'"_s);
                    q.addBindValue(c.value);
                    QVERIFY(q.exec());
                }
            }
            const QByteArray mainBefore = contents(path);
            const QByteArray walBefore = contents(path + u"-wal"_s);

            Database db;
            QString error;
            QVERIFY2(!db.open(path, &error), qPrintable(c.name + u": "_s + error));
            QVERIFY(!error.isEmpty());
            QCOMPARE(db.schemaVersion(), 0);
            QCOMPARE(contents(path), mainBefore);
            QCOMPARE(contents(path + u"-wal"_s), walBefore);
        }
    }

    void contradictoryV8WithSchemaColumnIsRejected()
    {
        const QString path = file(u"v8-contradiction.db"_s);
        QStringList schemasBefore;
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
            QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s } }).isEmpty());
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"PRAGMA wal_checkpoint(TRUNCATE)"_s));
            QVERIFY(q.exec(u"PRAGMA journal_mode = DELETE"_s));
            QVERIFY(q.next());
            QCOMPARE(q.value(0).toString().toLower(), u"delete"_s);
            QVERIFY(q.exec(u"ALTER TABLE change_log ADD COLUMN schema INTEGER NOT NULL DEFAULT -1"_s));
            QVERIFY(q.exec(u"UPDATE change_log SET schema = seq + 1"_s));
            schemasBefore = changeLogSchemaSnapshot(db.connection());
            QVERIFY(!schemasBefore.isEmpty());
            QCOMPARE(db.meta(u"schema_version"_s), u"8"_s);
        }
        const QByteArray before = contents(path);

        Database db;
        QString error;
        QVERIFY(!db.open(path, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(journalMode(path), u"delete"_s);
        QCOMPARE(contents(path), before);
        QCOMPARE(Database::schemaVersionOf(path), 8);
        QCOMPARE(changeLogSchemasAt(path), schemasBefore);
    }

    void compactionRejectsPresentSchemaColumn()
    {
        Database db;
        QVERIFY(db.open(file(u"v8-compact-schema.db"_s)));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"ALTER TABLE change_log ADD COLUMN schema INTEGER NOT NULL DEFAULT -1"_s));
        QVERIFY(q.exec(u"UPDATE change_log SET schema = seq + 7"_s));
        const QStringList before = changeLogSchemaSnapshot(db.connection());
        QVERIFY(!before.isEmpty());

        QString error;
        QVERIFY(!db.compactChangeLog(&error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(changeLogSchemaSnapshot(db.connection()), before);
        QCOMPARE(db.schemaVersion(), 8);
    }

    void compactionAbortsOnConcurrentSchemaChange()
    {
        const QString path = file(u"v8-compact-race.db"_s);
        Database db;
        QVERIFY(db.open(path));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s } }).isEmpty());
        const QStringList changesBefore = changeLogSnapshot(db);
        QVERIFY(!changesBefore.isEmpty());

        QStringList schemasAfterMigration;
        DatabaseTestAccess::setCompactCheckHook(db, [&]() {
            const QString connection = u"qupil-race-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
            bool ok = false;
            {
                QSqlDatabase other = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
                other.setDatabaseName(path);
                if (other.open()) {
                    QSqlQuery q(other);
                    ok = q.exec(u"PRAGMA busy_timeout = 10000"_s)
                         && q.exec(u"ALTER TABLE change_log ADD COLUMN schema INTEGER NOT NULL DEFAULT -1"_s)
                         && q.exec(u"UPDATE change_log SET schema = seq + 3"_s)
                         && q.exec(u"UPDATE meta SET value = '9' WHERE key = 'schema_version'"_s);
                    if (ok)
                        schemasAfterMigration = changeLogSchemaSnapshot(other);
                    other.close();
                }
            }
            QSqlDatabase::removeDatabase(connection);
            return ok;
        });

        QString error;
        QVERIFY(!db.compactChangeLog(&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!schemasAfterMigration.isEmpty());
        QVERIFY(hasColumn(db, u"change_log"_s, u"schema"_s));
        QCOMPARE(changeLogSchemaSnapshot(db.connection()), schemasAfterMigration);
        QCOMPARE(changeLogSnapshot(db), changesBefore);
        QCOMPARE(db.meta(u"schema_version"_s), u"9"_s);
        QCOMPARE(db.schemaVersion(), 8);
    }

    void emptyDatabaseFileWithSidecarsIsRejected()
    {
        const QString path = file(u"empty-main.db"_s);
        {
            QFile mainFile(path);
            QVERIFY(mainFile.open(QIODevice::WriteOnly));
        }
        QCOMPARE(QFileInfo(path).size(), 0);
        const QByteArray walData = "not a sqlite wal";
        {
            QFile wal(path + u"-wal"_s);
            QVERIFY(wal.open(QIODevice::WriteOnly));
            QCOMPARE(wal.write(walData), walData.size());
        }
        const QByteArray mainBefore = contents(path);
        const QByteArray walBefore = contents(path + u"-wal"_s);

        Database db;
        QString error;
        QVERIFY(!db.open(path, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(db.schemaVersion(), 0);
        QCOMPARE(contents(path), mainBefore);
        QCOMPARE(contents(path + u"-wal"_s), walBefore);
        QVERIFY(!QFileInfo::exists(path + u"-shm"_s));

        // An empty main file without sidecars is still a new, valid database.
        const QString empty = file(u"empty-only.db"_s);
        {
            QFile mainFile(empty);
            QVERIFY(mainFile.open(QIODevice::WriteOnly));
        }
        Database fresh;
        QVERIFY2(fresh.open(empty, &error), qPrintable(error));
        QCOMPARE(fresh.schemaVersion(), 8);
    }

    void migratesSyncLog()
    {
        // A database as schema 2 wrote it: one log row and one clock per field, the clock as text
        const QString path = file(u"v2-sync.db"_s);
        const QString me = u"0190a0b0-0000-7000-8000-00000000000a"_s;
        const QString other = u"0190a0b0-0000-7000-8000-00000000000b"_s;
        const QString id = u"0190a0b0-1111-7000-8000-000000000001"_s;
        const qint64 ms = 1'800'000'000'000;
        const EntityDef *def = Schema::entity(u"student"_s);
        const qint64 createdSeq = def->fields.size() + 1;
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            for (const char *sql : {
                     "DROP TABLE change_log", "DROP TABLE field_clock", "DROP TABLE origin",
                     "CREATE TABLE field_clock (entity TEXT NOT NULL, row_id TEXT NOT NULL, field TEXT NOT NULL, "
                     "hlc TEXT NOT NULL, PRIMARY KEY (entity, row_id, field)) WITHOUT ROWID",
                     "CREATE TABLE change_log (origin TEXT NOT NULL, seq INTEGER NOT NULL, hlc TEXT NOT NULL, "
                     "entity TEXT NOT NULL, row_id TEXT NOT NULL, field TEXT NOT NULL, value TEXT, "
                     "PRIMARY KEY (origin, seq)) WITHOUT ROWID",
                     "CREATE INDEX idx_change_log_hlc ON change_log (hlc)" })
                QVERIFY2(q.exec(QString::fromLatin1(sql)), sql);
            QVERIFY(db.setMeta(u"device_id"_s, me));
            QVERIFY(db.setMeta(u"schema_version"_s, u"2"_s));
            QVERIFY(q.exec(u"INSERT INTO student (id) VALUES ('%1')"_s.arg(id)));
            int counter = 0;
            const auto write = [&](const QString &origin, qint64 seq, qint64 at, const QString &field, const QVariant &value) {
                const QString hlc = HybridClock::format(HybridClock::make(at, counter++), origin);
                q.prepare(u"INSERT INTO change_log VALUES (?, ?, ?, 'student', ?, ?, ?)"_s);
                for (const QVariant &v : { QVariant(origin), QVariant(seq), QVariant(hlc), QVariant(id), QVariant(field),
                                           QVariant(Store::encodeValue(value)) })
                    q.addBindValue(v);
                QVERIFY(q.exec());
                q.prepare(u"INSERT INTO field_clock VALUES ('student', ?, ?, ?) "
                          u"ON CONFLICT(entity, row_id, field) DO UPDATE SET hlc = excluded.hlc"_s);
                for (const QVariant &v : { QVariant(id), QVariant(field), QVariant(hlc) })
                    q.addBindValue(v);
                QVERIFY(q.exec());
                q.prepare(u"UPDATE student SET %1 = ? WHERE id = ?"_s.arg(field));
                q.addBindValue(value);
                q.addBindValue(id);
                QVERIFY(q.exec());
            };
            // The old Store: a new record wrote every field with its own time, "deleted" last …
            qint64 seq = 0;
            for (const FieldDef &f : def->fields)
                write(me, ++seq, ms, f.name, f.type == u"INTEGER"_s ? QVariant(3) : QVariant(u"alt-"_s + f.name));
            write(me, ++seq, ms + 1, u"deleted"_s, 0);
            // … and changes later on: one here, one on another device
            write(me, ++seq, ms + 60'000, u"forename"_s, u"Lena"_s);
            write(other, 1, ms + 120'000, u"phone"_s, u"0123"_s);
        }

        Database db;
        db.setMigrationBackup(file(u"v2-sync-backup.db"_s));
        QString error;
        QVERIFY2(db.open(path, &error), qPrintable(error));
        QCOMPARE(db.meta(u"schema_version"_s).toInt(), Schema::Version);
        QCOMPARE(Database::schemaVersionOf(file(u"v2-sync-backup.db"_s)), 2);   // the copy from before
        QCOMPARE(db.deviceId(), me);
        QCOMPARE(db.localOrigin(), 1);
        Store store(&db);

        // Same data, same change identities (device and last sequence number)
        const QVariantMap r = store.get(u"student"_s, id);
        QCOMPARE(r.value(u"surname"_s).toString(), u"alt-surname"_s);
        QCOMPARE(r.value(u"forename"_s).toString(), u"Lena"_s);
        QCOMPARE(r.value(u"phone"_s).toString(), u"0123"_s);
        QCOMPARE(r.value(u"recital_interval"_s).toInt(), 3);
        const VersionVector vv = store.versionVector();
        QCOMPARE(vv.value(me), createdSeq + 1);
        QCOMPARE(vv.value(other), 1);

        // The new record is one log row now, the clock one for the record plus the fields changed later
        const QList<Change> mine = store.changesOf(me, 0);
        QCOMPARE(mine.size(), 2);
        QCOMPARE(mine.at(0).seq, createdSeq);
        QCOMPARE(mine.at(0).fields.size(), def->fields.size() + 1);
        QCOMPARE(mine.at(0).fields.value(u"forename"_s).toString(), u"alt-forename"_s);
        QCOMPARE(mine.at(1).fields, (QVariantMap { { u"forename"_s, u"Lena"_s } }));
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"SELECT field FROM field_clock WHERE row_id = '%1' ORDER BY field"_s.arg(id)));
        QStringList clocks;
        while (q.next())
            clocks << q.value(0).toString();
        QCOMPARE(clocks, (QStringList { QString(), u"forename"_s, u"phone"_s }));
        QVERIFY(q.exec(u"SELECT COUNT(*) FROM sqlite_master WHERE name = 'idx_change_log_hlc'"_s) && q.next());
        QCOMPARE(q.value(0).toInt(), 0);

        // Decisions stay the same: older than the phone change loses, newer than the record wins
        const QString third = u"0190a0b0-0000-7000-8000-00000000000c"_s;
        QCOMPARE(store.applyRemote({ { third, 1, HybridClock::make(ms + 90'000, 0), u"student"_s, id,
                                       { { u"phone"_s, u"alt"_s }, { u"email"_s, u"neu@example.org"_s } } } }),
                 1);
        QCOMPARE(store.get(u"student"_s, id).value(u"phone"_s).toString(), u"0123"_s);
        QCOMPARE(store.get(u"student"_s, id).value(u"email"_s).toString(), u"neu@example.org"_s);

        // A new device gets everything from the updated log
        Database fresh;
        QVERIFY(fresh.open(file(u"v2-fresh.db"_s)));
        Store sf(&fresh);
        QVERIFY(sf.applyRemote(store.changesSince({})) > 0);
        QCOMPARE(sf.get(u"student"_s, id), store.get(u"student"_s, id));
        QCOMPARE(sf.versionVector(), store.versionVector());

        // New changes continue after the last number
        QVERIFY(!store.create(u"event"_s, { { u"title"_s, u"Neu"_s } }).isEmpty());
        QCOMPARE(store.versionVector().value(me), createdSeq + 2);
    }

    void migratesParentNotes()
    {
        // Schema 3: the parents' occupation (mother_job, father_job) with clocks and log rows
        const QString path = file(u"v3-parents.db"_s);
        const QString me = u"0190a0b0-0000-7000-8000-00000000000a"_s;
        const QString newer = u"0190a0b0-0000-7000-8000-00000000000b"_s;   // already on schema 4
        const QString older = u"0190a0b0-0000-7000-8000-00000000000c"_s;   // still on schema 3
        const QString id = u"0190a0b0-2222-7000-8000-000000000001"_s;
        const qint64 t0 = HybridClock::make(1'800'000'000'000, 0);
        const qint64 t1 = HybridClock::make(1'800'000'060'000, 0);
        const qint64 t2 = HybridClock::make(1'800'000'120'000, 0);
        int nMe = 0;
        int nNewer = 0;
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"ALTER TABLE student RENAME COLUMN mother_note TO mother_job"_s));
            QVERIFY(q.exec(u"ALTER TABLE student RENAME COLUMN father_note TO father_job"_s));
            QVERIFY(db.setMeta(u"schema_version"_s, u"3"_s));
            QVERIFY(db.setMeta(u"device_id"_s, me));
            nMe = db.originNumber(me);
            nNewer = db.originNumber(newer);
            QVERIFY(q.exec(u"INSERT INTO student (id, surname, mother_job, father_job) "
                           u"VALUES ('%1', 'Muster', 'Ärztin', 'Bäcker, Frühschicht')"_s.arg(id)));
            const auto log = [&](int origin, qint64 seq, qint64 time, const QVariantMap &data) {
                q.prepare(u"INSERT INTO change_log VALUES (?, ?, ?, 'student', ?, ?)"_s);
                for (const QVariant &v : { QVariant(origin), QVariant(seq), QVariant(time), QVariant(id),
                                           QVariant(Store::encodeFields(data)) })
                    q.addBindValue(v);
                QVERIFY(q.exec());
            };
            const auto clock = [&](const QString &field, qint64 time, int origin) {
                q.prepare(u"INSERT INTO field_clock VALUES ('student', ?, ?, ?, ?)"_s);
                for (const QVariant &v : { QVariant(id), QVariant(field), QVariant(time), QVariant(origin) })
                    q.addBindValue(v);
                QVERIFY(q.exec());
            };
            log(nMe, 1, t0, { { u"surname"_s, u"Muster"_s }, { u"mother_job"_s, u"Ärztin"_s },
                              { u"father_job"_s, u"Bäcker"_s }, { u"deleted"_s, 0 } });
            clock(u""_s, t0, nMe);   // the record (not a null string: NOT NULL)
            log(nMe, 2, t1, { { u"father_job"_s, u"Bäcker, Frühschicht"_s } });
            clock(u"father_job"_s, t1, nMe);
            // Received from a device with the new build while this one was older: in the
            // log, not applied (the field was unknown here); one newer, one older than ours
            log(nNewer, 1, t2, { { u"mother_note"_s, u"Bitte per Mail"_s } });
            log(nNewer, 2, t0 - 1, { { u"father_note"_s, u"zu alt"_s } });
        }

        Database db;
        db.setMigrationBackup(file(u"v3-parents-backup.db"_s));
        QString error;
        QVERIFY2(db.open(path, &error), qPrintable(error));
        QCOMPARE(db.meta(u"schema_version"_s).toInt(), Schema::Version);
        QCOMPARE(Database::schemaVersionOf(file(u"v3-parents-backup.db"_s)), 3);

        // The occupation columns are gone, their values are the notes
        QSqlQuery q(db.connection());
        QStringList columns;
        QVERIFY(q.exec(u"PRAGMA table_info(student)"_s));
        while (q.next())
            columns << q.value(1).toString();
        QVERIFY(!columns.contains(u"mother_job"_s) && !columns.contains(u"father_job"_s));
        Store store(&db);
        QVariantMap s = store.get(u"student"_s, id);
        QCOMPARE(s.value(u"mother_note"_s).toString(), u"Bitte per Mail"_s);        // the newer device's note
        QCOMPARE(s.value(u"father_note"_s).toString(), u"Bäcker, Frühschicht"_s);   // copied, the older note lost

        // Clocks and log under the new names, the same changes (device and number)
        QVERIFY(q.exec(u"SELECT field, time, origin FROM field_clock WHERE row_id = '%1' ORDER BY field"_s.arg(id)));
        QList<QStringList> clocks;
        while (q.next())
            clocks << QStringList { q.value(0).toString(), q.value(1).toString(), q.value(2).toString() };
        QCOMPARE(clocks, (QList<QStringList> { { QString(), QString::number(t0), QString::number(nMe) },
                                               { u"father_note"_s, QString::number(t1), QString::number(nMe) },
                                               { u"mother_note"_s, QString::number(t2), QString::number(nNewer) } }));
        const QList<Change> mine = store.changesOf(me, 0);
        QCOMPARE(mine.size(), 2);
        QCOMPARE(mine.at(0).fields.value(u"mother_note"_s).toString(), u"Ärztin"_s);
        QVERIFY(!mine.at(0).fields.contains(u"mother_job"_s));
        QCOMPARE(mine.at(1).fields, (QVariantMap { { u"father_note"_s, u"Bäcker, Frühschicht"_s } }));
        QCOMPARE(store.versionVector().value(me), 2);
        QCOMPARE(store.versionVector().value(newer), 2);

        // A device still on the old build sends the occupation: it arrives as the note
        QCOMPARE(store.applyRemote({ { older, 1, HybridClock::make(1'800'000'180'000, 0), u"student"_s, id,
                                       { { u"mother_job"_s, u"Nur abends"_s } } } }),
                 1);
        QCOMPARE(store.get(u"student"_s, id).value(u"mother_note"_s).toString(), u"Nur abends"_s);
        QCOMPARE(store.changesOf(older, 0).first().fields, (QVariantMap { { u"mother_note"_s, u"Nur abends"_s } }));
        QVERIFY(!store.update(u"student"_s, id, { { u"mother_job"_s, u"x"_s } }));
        QVERIFY(store.update(u"student"_s, id, { { u"father_note"_s, u"Spricht Englisch"_s } }));

        // A new device gets the same from the log
        Database fresh;
        QVERIFY(fresh.open(file(u"v3-parents-fresh.db"_s)));
        Store sf(&fresh);
        QVERIFY(sf.applyRemote(store.changesSince({})) > 0);
        QCOMPARE(sf.get(u"student"_s, id), store.get(u"student"_s, id));
    }

    void birthdays()
    {
        using namespace Qupil::Birthday;
        const QDate tuesday(2026, 11, 3);
        // Today, also 29 February in other years (1 March)
        Note n = noteFor(QDate(2015, 11, 3), tuesday, QDate(2026, 10, 27));
        QCOMPARE(int(n.kind), int(Kind::Today));
        QCOMPARE(n.turns, 11);
        QCOMPARE(int(noteFor(QDate(2012, 2, 29), QDate(2026, 3, 1), {}).kind), int(Kind::Today));
        // Saturday after last week's lesson
        n = noteFor(QDate(2014, 10, 31), tuesday, QDate(2026, 10, 27));
        QCOMPARE(int(n.kind), int(Kind::Past));
        QCOMPARE(n.date, QDate(2026, 10, 31));
        QCOMPARE(n.turns, 12);
        QCOMPARE(n.days, 3);
        // On the day of the last lesson or before it: already seen
        QCOMPARE(int(noteFor(QDate(2014, 10, 20), tuesday, QDate(2026, 10, 27)).kind), int(Kind::None));
        // At least the last week: last note yesterday, or none at all
        QCOMPARE(int(noteFor(QDate(2014, 10, 29), tuesday, QDate(2026, 11, 2)).kind), int(Kind::Past));
        QCOMPARE(int(noteFor(QDate(2014, 10, 29), tuesday, {}).kind), int(Kind::Past));
        QCOMPARE(int(noteFor(QDate(2014, 10, 20), tuesday, {}).kind), int(Kind::None));
        // Holidays: back to the last note, seven weeks of summer holidays included …
        const QDate afterSummer(2026, 9, 1);
        n = noteFor(QDate(2013, 7, 16), afterSummer, QDate(2026, 7, 14));
        QCOMPARE(int(n.kind), int(Kind::Past));
        QCOMPARE(n.days, 47);
        // … but not further than eight weeks
        QCOMPARE(int(noteFor(QDate(2013, 7, 5), afterSummer, QDate(2026, 6, 30)).kind), int(Kind::None));
        // Coming birthdays and unknown ones are not shown here
        QCOMPARE(int(noteFor(QDate(2014, 11, 6), tuesday, QDate(2026, 10, 27)).kind), int(Kind::None));
        QCOMPARE(int(noteFor(QDate(), tuesday, {}).kind), int(Kind::None));
    }

    void performerLine()
    {
        using Qupil::Performers::Person;
        using Qupil::Performers::line;
        // Same instrument: once at the end
        QCOMPARE(line({ { u"Lena Muster (10)"_s, u"Violine"_s }, { u"Max Beispiel (11)"_s, u"Violine"_s } }),
                 u"Lena Muster (10) · Max Beispiel (11) – Violine"_s);
        // String quartet: after each name
        QCOMPARE(line({ { u"Anna A. (12)"_s, u"Violine"_s }, { u"Ben B. (13)"_s, u"Violine"_s },
                        { u"Clara C. (12)"_s, u"Viola"_s }, { u"David D. (14)"_s, u"Violoncello"_s } }),
                 u"Anna A. (12), Violine · Ben B. (13), Violine · Clara C. (12), Viola · David D. (14), Violoncello"_s);
        // Someone without an instrument: only they have none, the others keep theirs
        QCOMPARE(line({ { u"Anna A."_s, u"Violine"_s }, { u"Ben B."_s, u""_s }, { u"Clara C."_s, u"Violine"_s } }),
                 u"Anna A., Violine · Ben B. · Clara C., Violine"_s);
        // Nobody with an instrument, one person, nobody
        QCOMPARE(line({ { u"Anna A."_s, u" "_s }, { u"Ben B."_s, u""_s } }), u"Anna A. · Ben B."_s);
        QCOMPARE(line({ { u"Anna A. (9)"_s, u"Klavier"_s } }), u"Anna A. (9) – Klavier"_s);
        QCOMPARE(line({}), QString());
    }

    void catchesUpNewEntities()
    {
        // Schema 4 knew no lesson plans: changes for them from a newer device stayed in the
        // log. After the update to 5 the table is there and catchUp() applies them once.
        const QString path = file(u"v4-plans.db"_s);
        const QString newer = u"0190a0b0-0000-7000-8000-00000000000d"_s;
        const QString id = u"0190a0b0-3333-7000-8000-000000000001"_s;
        const qint64 t0 = HybridClock::make(1'800'000'000'000, 0);
        const qint64 t1 = HybridClock::make(1'800'000'060'000, 0);
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"DROP TABLE plan"_s));
            QVERIFY(db.setMeta(u"schema_version"_s, u"4"_s));
            const int origin = db.originNumber(newer);
            const auto log = [&](qint64 seq, qint64 time, const QVariantMap &data) {
                q.prepare(u"INSERT INTO change_log VALUES (?, ?, ?, 'plan', ?, ?)"_s);
                for (const QVariant &v : { QVariant(origin), QVariant(seq), QVariant(time), QVariant(id),
                                           QVariant(Store::encodeFields(data)) })
                    q.addBindValue(v);
                QVERIFY(q.exec());
            };
            log(1, t0, { { u"membership_id"_s, u"m1"_s }, { u"group_key"_s, u"g1"_s }, { u"date"_s, u"2026-11-03"_s },
                         { u"content"_s, u"Tonleiter"_s }, { u"deleted"_s, 0 } });
            log(2, t1, { { u"content"_s, u"Tonleiter\nEtüde"_s } });
        }

        Database db;
        QString error;
        QVERIFY2(db.open(path, &error), qPrintable(error));
        QCOMPARE(db.meta(u"schema_version"_s).toInt(), Schema::Version);
        QCOMPARE(db.meta(u"catch_up"_s), u"plan,task,coupling,membership.shared_key,reminder.lesson_id"_s);
        Store store(&db);
        QCOMPARE(store.catchUp(), 2);
        QCOMPARE(store.catchUp(), 0);   // once
        const QVariantMap plan = store.get(u"plan"_s, id);
        QCOMPARE(plan.value(u"membership_id"_s).toString(), u"m1"_s);
        QCOMPARE(plan.value(u"content"_s).toString(), u"Tonleiter\nEtüde"_s);
        // Clocks are there: an older change does not win, a newer one does
        QCOMPARE(store.applyRemote({ { newer, 3, t0 + 1, u"plan"_s, id, { { u"content"_s, u"alt"_s } } } }), 0);
        QCOMPARE(store.get(u"plan"_s, id).value(u"content"_s).toString(), u"Tonleiter\nEtüde"_s);
        QCOMPARE(store.applyRemote({ { newer, 4, t1 + 1, u"plan"_s, id, { { u"date"_s, u"2026-11-10"_s } } } }), 1);
        QCOMPARE(store.get(u"plan"_s, id).value(u"date"_s).toString(), u"2026-11-10"_s);
    }

    void catchesUpNewFields()
    {
        // Schema 5 had no membership.shared_key: an older device took the other fields of
        // changes that set it and ignored the field (the change stayed in its log). After the
        // update the column is there and catchUp() applies the field - also when the change
        // that set it is the one the record's clock comes from.
        const QString path = file(u"v5-shared.db"_s);
        const QString newer = u"0190a0b0-0000-7000-8000-00000000000e"_s;
        const QString a = u"0190a0b0-4444-7000-8000-000000000001"_s;   // created with the key
        const QString b = u"0190a0b0-4444-7000-8000-000000000002"_s;   // key set later
        const qint64 t0 = HybridClock::make(1'800'000'000'000, 0);
        const qint64 t1 = HybridClock::make(1'800'000'060'000, 0);
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"ALTER TABLE membership DROP COLUMN shared_key"_s));
            QVERIFY(db.setMeta(u"schema_version"_s, u"5"_s));
            const int origin = db.originNumber(newer);
            for (const QString &id : { a, b }) {
                q.prepare(u"INSERT INTO membership (id, lesson_id, student_id, start_date) VALUES (?, 'l1', 's1', '2026-09-01')"_s);
                q.addBindValue(id);
                QVERIFY(q.exec());
                q.prepare(u"INSERT INTO field_clock (entity, row_id, field, time, origin) VALUES ('membership', ?, '', ?, ?)"_s);
                q.addBindValue(id);
                q.addBindValue(t0);
                q.addBindValue(origin);
                QVERIFY(q.exec());
            }
            const auto log = [&](qint64 seq, qint64 time, const QString &id, const QVariantMap &data) {
                q.prepare(u"INSERT INTO change_log VALUES (?, ?, ?, 'membership', ?, ?)"_s);
                for (const QVariant &v : { QVariant(origin), QVariant(seq), QVariant(time), QVariant(id),
                                           QVariant(Store::encodeFields(data)) })
                    q.addBindValue(v);
                QVERIFY(q.exec());
            };
            const QVariantMap created { { u"lesson_id"_s, u"l1"_s }, { u"student_id"_s, u"s1"_s },
                                        { u"start_date"_s, u"2026-09-01"_s }, { u"end_date"_s, QString() },
                                        { u"previous_name"_s, QString() }, { u"deleted"_s, 0 } };
            QVariantMap withKey = created;
            withKey.insert(u"shared_key"_s, u"k1"_s);
            log(1, t0, a, withKey);
            log(2, t0, b, created);
            log(3, t1, b, { { u"shared_key"_s, u"k1"_s } });
        }

        Database db;
        QString error;
        QVERIFY2(db.open(path, &error), qPrintable(error));
        QCOMPARE(db.meta(u"schema_version"_s).toInt(), Schema::Version);
        QCOMPARE(db.meta(u"catch_up"_s), u"task,coupling,membership.shared_key,reminder.lesson_id"_s);
        Store store(&db);
        QCOMPARE(store.get(u"membership"_s, a).value(u"shared_key"_s).toString(), QString());
        QCOMPARE(store.catchUp(), 2);
        QCOMPARE(store.catchUp(), 0);   // once
        QCOMPARE(store.get(u"membership"_s, a).value(u"shared_key"_s).toString(), u"k1"_s);
        QCOMPARE(store.get(u"membership"_s, b).value(u"shared_key"_s).toString(), u"k1"_s);
        QCOMPARE(store.get(u"membership"_s, b).value(u"lesson_id"_s).toString(), u"l1"_s);   // the rest untouched
        // The field has its own clock now: an older change does not win, a newer one does
        QCOMPARE(store.applyRemote({ { newer, 4, t0 + 1, u"membership"_s, b, { { u"shared_key"_s, u"old"_s } } } }), 0);
        QCOMPARE(store.applyRemote({ { newer, 5, t1 + 1, u"membership"_s, b, { { u"shared_key"_s, QString() } } } }), 1);
        QCOMPARE(store.get(u"membership"_s, b).value(u"shared_key"_s).toString(), QString());
    }

    void countsHeldBack()
    {
        // Changes from a newer Qupil: a record of an entity this version does not know, a
        // field it does not know. Kept in the log and counted, so the user can be told
        Database db;
        QVERIFY(db.open(file(u"held-back.db"_s)));
        Store store(&db);
        store.recountHeldBack();
        QCOMPARE(store.heldBack(), 0);
        const QString newer = u"0190a0b0-0000-7000-8000-00000000000f"_s;
        const QString lena = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        const qint64 t = HybridClock::make(1'900'000'000'000, 0);
        const QString future = u"0190a0b0-5555-7000-8000-000000000001"_s;
        const QList<Change> changes {
            { newer, 1, t, u"future_thing"_s, future, { { u"title"_s, u"Neu"_s } } },
            { newer, 2, t + 1, u"student"_s, lena, { { u"forename"_s, u"Lea"_s }, { u"future_field"_s, 1 } } },
            { newer, 3, t + 2, u"student"_s, lena, { { u"phone"_s, u"0123"_s } } },
        };
        QCOMPARE(store.applyRemote(changes), 2);
        QCOMPARE(store.heldBack(), 2);
        // What it knows is applied: the known field of the change with an unknown one too
        QCOMPARE(store.get(u"student"_s, lena).value(u"forename"_s).toString(), u"Lea"_s);
        // The same changes again (e.g. from a third device): not counted twice
        QCOMPARE(store.applyRemote(changes), 0);
        QCOMPARE(store.heldBack(), 2);
        // Kept in the log for the other devices
        QCOMPARE(store.changesOf(newer, 0).size(), 3);

        // After an update the count starts again from the log: still unknown records
        // are counted, fields from then on
        QVERIFY(db.setMeta(u"held_back"_s, u"%1:9"_s.arg(Schema::Version - 1)));
        QCOMPARE(store.heldBack(), 0);
        store.recountHeldBack();
        QCOMPARE(store.heldBack(), 1);
    }

    void syncFormats()
    {
        const Change c { u"dev-a"_s, 42, HybridClock::make(1'800'000'000'123, 7), u"note"_s, u"n1"_s,
                         { { u"content"_s, u"**Tonleiter** G-Dur"_s }, { u"deleted"_s, 0 }, { u"pieces"_s, QVariant() } } };
        int version = 0;
        const auto back = SyncFormat::decode(SyncFormat::encode({ c }), &version);
        QVERIFY(back);
        QCOMPARE(version, 2);
        QCOMPARE(back->size(), 1);
        const Change &d = back->first();
        QCOMPARE(d.origin, c.origin);
        QCOMPARE(d.seq, c.seq);
        QCOMPARE(d.time, c.time);
        QCOMPARE(d.entity, c.entity);
        QCOMPARE(d.rowId, c.rowId);
        QCOMPARE(d.fields.value(u"content"_s).toString(), u"**Tonleiter** G-Dur"_s);
        QCOMPARE(d.fields.value(u"deleted"_s).toInt(), 0);
        QVERIFY(d.fields.contains(u"pieces"_s) && d.fields.value(u"pieces"_s).isNull());

        // Files of older builds: one field per change, the clock as text
        const QJsonArray old { u"dev-a"_s, 7.0, u"1800000000123.0007.dev-a"_s, u"note"_s, u"n1"_s, u"content"_s,
                               u"[\"alt\"]"_s };
        QJsonArray list;   // not QJsonArray { old }: some compilers make that a copy of old
        list.append(old);
        const auto fromV1 = SyncFormat::decode(
            qCompress(QJsonDocument(QJsonObject { { u"v"_s, 1 }, { u"changes"_s, list } }).toJson(), 6), &version);
        QVERIFY(fromV1);
        QCOMPARE(version, 1);
        QCOMPARE(fromV1->first().time, c.time);
        QCOMPARE(fromV1->first().seq, 7);
        QCOMPARE(fromV1->first().fields, (QVariantMap { { u"content"_s, u"alt"_s } }));

        // A newer format is refused, and recognised as newer
        QVERIFY(!SyncFormat::decode(qCompress(QByteArray("{\"v\":3,\"changes\":[]}"), 6), &version));
        QCOMPARE(version, 3);
    }

    void syncFormat3()
    {
        const QString origin = u"0190a0b0-0000-7000-8000-0000000000aa"_s;
        const QString rowId = u"0190a0b0-1111-7000-8000-000000000001"_s;
        const qint64 time = HybridClock::make(1'800'000'000'123, 7);
        const QVariantMap fields { { u"content"_s, u"**Tonleiter** G-Dur"_s }, { u"deleted"_s, 0 },
                                   { u"pieces"_s, QVariant() } };
        const auto change = [&](int schema) {
            Change c;
            c.origin = origin;
            c.seq = 42;
            c.time = time;
            c.entity = u"note"_s;
            c.rowId = rowId;
            c.fields = fields;
            c.schema = schema;
            return c;
        };
        const auto checkFields = [](const Change &c) {
            QCOMPARE(c.fields.value(u"content"_s).toString(), u"**Tonleiter** G-Dur"_s);
            QCOMPARE(c.fields.value(u"deleted"_s).toInt(), 0);
            QVERIFY(c.fields.value(u"pieces"_s).isNull());
        };

        QCOMPARE(SyncFormat::Version, 2);

        // Schema 8 and 9 survive encoding and decoding unchanged
        for (const int schema : { 8, 9 }) {
            int version = 0;
            const auto back = SyncFormat::decodeV3(SyncFormat::encodeV3({ change(schema) }), &version);
            QVERIFY(back);
            QCOMPARE(version, 3);
            QCOMPARE(back->size(), 1);
            const Change &d = back->first();
            QCOMPARE(d.origin, origin);
            QCOMPARE(d.seq, 42);
            QCOMPARE(d.time, time);
            QCOMPARE(d.entity, u"note"_s);
            QCOMPARE(d.rowId, rowId);
            checkFields(d);
            QCOMPARE(d.schema, schema);
        }

        // A mixed batch keeps every original schema version
        const QList<Change> mixed { change(8), change(9), change(10) };
        const auto mixedBack = SyncFormat::decodeV3(SyncFormat::encodeV3(mixed));
        QVERIFY(mixedBack);
        QCOMPARE(mixedBack->size(), 3);
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(mixedBack->at(i).schema, mixed.at(i).schema);
            checkFields(mixedBack->at(i));
        }

        // Receiving and forwarding does not replace the original schema
        const auto received = SyncFormat::decodeV3(SyncFormat::encodeV3({ change(9) }));
        QVERIFY(received);
        const auto forwarded = SyncFormat::decodeV3(SyncFormat::encodeV3(*received));
        QVERIFY(forwarded);
        QCOMPARE(forwarded->first().schema, 9);

        // Unknown is explicit null, not a missing field and not a valid version
        const auto unknown = SyncFormat::decodeV3(SyncFormat::encodeV3({ change(Change::SchemaUnknown) }));
        QVERIFY(unknown);
        QCOMPARE(unknown->first().schema, Change::SchemaUnknown);
        const auto unknownAgain = SyncFormat::decodeV3(SyncFormat::encodeV3(*unknown));
        QVERIFY(unknownAgain);
        QCOMPARE(unknownAgain->first().schema, Change::SchemaUnknown);

        // Invalid schemas are rejected before encoding
        QVERIFY(SyncFormat::encodeV3({ change(0) }).isEmpty());
        QVERIFY(SyncFormat::encodeV3({ change(-2) }).isEmpty());
        QVERIFY(SyncFormat::encodeV3({ change(8), change(0) }).isEmpty());

        const auto v3 = [](const QJsonArray &changes) {
            return qCompress(QJsonDocument(QJsonObject { { u"v"_s, 3 }, { u"changes"_s, changes } })
                                 .toJson(QJsonDocument::Compact),
                             6);
        };
        QJsonArray withoutSchema { origin, double(42), double(time >> 16), double(time & 0xFFFF), u"note"_s,
                                   rowId, QJsonObject::fromVariantMap(fields) };
        QJsonArray one;
        one.append(withoutSchema);
        QVERIFY(!SyncFormat::decodeV3(v3(one)));   // eight elements are required now

        for (const QJsonValue &bad : { QJsonValue(0), QJsonValue(-1), QJsonValue(1e100), QJsonValue(u"8"_s),
                                       QJsonValue(true) }) {
            QJsonArray item = withoutSchema;
            item.append(bad);
            QJsonArray list;
            list.append(item);
            QVERIFY(!SyncFormat::decodeV3(v3(list)));
        }

        // A null schema is the explicit legacy unknown and remains distinguishable
        QJsonArray unknownItem = withoutSchema;
        unknownItem.append(QJsonValue(QJsonValue::Null));
        QJsonArray unknownList;
        unknownList.append(unknownItem);
        const auto unknownJson = SyncFormat::decodeV3(v3(unknownList));
        QVERIFY(unknownJson);
        QCOMPARE(unknownJson->first().schema, Change::SchemaUnknown);

        // Format 3 is separate: format 2 still ignores the new field and remains version 2
        int version = 0;
        const auto format2 = SyncFormat::decode(SyncFormat::encode({ change(9) }), &version);
        QVERIFY(format2);
        QCOMPARE(version, 2);
        QCOMPARE(format2->first().schema, Change::SchemaUnknown);

        QVERIFY(!SyncFormat::decodeV3(qCompress(QByteArray("{\"v\":2,\"changes\":[]}"), 6), &version));
        QCOMPARE(version, 2);
    }

    void readsOldSyncFiles()
    {
        // The sync folder still holds files of a build before sync format 2
        MemoryFolder cloud;
        Database a;
        QVERIFY(a.open(file(u"old-files.db"_s)));
        Store sa(&a);
        FolderSync fa(&sa, &cloud);
        FolderSync::Status status;
        const QByteArray key = fa.unlock(u"Geige 3/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);

        const QString origin = u"0190a0b0-0000-7000-8000-0000000000dd"_s;
        const QString id = u"0190a0b0-2222-7000-8000-000000000001"_s;
        QJsonArray changes;
        qint64 seq = 0;
        const auto add = [&](const QString &field, const QVariant &value) {
            ++seq;
            changes.append(QJsonArray { origin, double(seq),
                                        HybridClock::format(HybridClock::make(1'800'000'000'000, int(seq)), origin),
                                        u"event"_s, id, field, Store::encodeValue(value) });
        };
        for (const FieldDef &f : Schema::entity(u"event"_s)->fields)
            add(f.name, f.name == u"title"_s ? QVariant(u"Vorspiel"_s)
                                             : (f.type == u"INTEGER"_s ? QVariant(0) : QVariant(QString())));
        add(u"deleted"_s, 0);
        const QByteArray plain =
            qCompress(QJsonDocument(QJsonObject { { u"v"_s, 1 }, { u"changes"_s, changes } }).toJson(QJsonDocument::Compact), 6);
        const QString name = u"%1-%2.bin"_s.arg(1, 12, 10, QLatin1Char('0')).arg(seq, 12, 10, QLatin1Char('0'));
        cloud.folders.insert(u"Qupil/changes"_s);
        cloud.folders.insert(u"Qupil/changes/"_s + origin);
        cloud.files.insert(u"Qupil/changes/"_s + origin + u'/' + name,
                           Crypto::seal(key, plain, (origin + u'/' + name).toUtf8()));

        FolderSync::Stats stats;
        QCOMPARE(fa.run(key, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QCOMPARE(sa.get(u"event"_s, id).value(u"title"_s).toString(), u"Vorspiel"_s);
        QCOMPARE(stats.maxTime, HybridClock::make(1'800'000'000'000, int(seq)));
        // Compacted like an updated database: one log row, one clock
        const QList<Change> logged = sa.changesOf(origin, 0);
        QCOMPARE(logged.size(), 1);
        QCOMPARE(logged.first().seq, seq);
        QCOMPARE(sa.versionVector().value(origin), seq);
        QSqlQuery q(a.connection());
        QVERIFY(q.exec(u"SELECT COUNT(*) FROM field_clock WHERE row_id = '%1'"_s.arg(id)) && q.next());
        QCOMPARE(q.value(0).toInt(), 1);
        // Nothing of it is uploaded again
        const int files = int(cloud.files.size());
        QCOMPARE(fa.run(key, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QCOMPARE(int(cloud.files.size()), files);
    }

    void rejectsForeignFiles()
    {
        const QString foreign = file(u"foreign.db"_s);
        {
            QSqlDatabase d = QSqlDatabase::addDatabase(u"QSQLITE"_s, u"foreign"_s);
            d.setDatabaseName(foreign);
            QVERIFY(d.open());
            QSqlQuery(d).exec(u"CREATE TABLE something (x)"_s);
            d.close();
        }
        QSqlDatabase::removeDatabase(u"foreign"_s);
        QCOMPARE(Database::detectFormat(foreign), 0);
        Database db;
        QString error;
        QVERIFY(!db.open(foreign, &error));
        QVERIFY(!error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
