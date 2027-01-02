// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QAtomicInt>
#include <QSemaphore>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QMap>
#include <QMutex>
#include <QProcess>
#include <QQueue>
#include <QThread>
#include <QWaitCondition>
#include <QSet>
#include <QTemporaryDir>
#include <QCryptographicHash>
#include <QTest>
#include <QTimeZone>
#include <QUuid>

#include <algorithm>
#include <memory>

#include "Birthday.h"
#include "Clock.h"
#include "Crypto.h"
#include "Csv.h"
#include "Database.h"
#include "InstanceLock.h"
#include "Inventory.h"
#include "FolderSync.h"
#include "DemoData.h"
#include "Ids.h"
#include "LegacyFixture.h"
#include "LegacyImporter.h"
#include "Schema.h"
#include "LessonAlerts.h"
#include "Performers.h"
#include "Mdns.h"
#include "Store.h"
#include "TakeOver.h"
#include "Wav.h"
#include "WifiSession.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace {
//! The tables of the schema-9 task model (docs/tasks-model.md)
const QStringList kPracticeTables { u"lesson_card"_s, u"practice_task"_s, u"task_point"_s,
                                    u"lesson_entry"_s, u"lesson_close"_s, u"task_feedback"_s };
} // namespace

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
};
} // namespace Qupil

//! A sync folder in memory (instead of Nextcloud)
class MemoryFolder : public RemoteFolder
{
public:
    QMap<QString, QByteArray> files;
    QSet<QString> folders;
    bool offline = false;
    bool notFound = false;
    bool hideOnce = false;   // the next read finds nothing: the file appears right after it
    bool there = false;

    bool makeFolder(const QString &path) override
    {
        if (offline)
            return false;
        folders.insert(path);
        return true;
    }
    std::optional<QStringList> list(const QString &path) override
    {
        if (offline)
            return std::nullopt;
        QStringList names;
        const QString prefix = path + u'/';
        for (const QString &f : folders)
            if (f.startsWith(prefix) && !f.mid(prefix.size()).contains(u'/'))
                names << f.mid(prefix.size()) + u'/';
        for (auto it = files.cbegin(); it != files.cend(); ++it)
            if (it.key().startsWith(prefix) && !it.key().mid(prefix.size()).contains(u'/'))
                names << it.key().mid(prefix.size());
        return names;
    }
    std::optional<QByteArray> read(const QString &path) override
    {
        notFound = !offline && (!files.contains(path) || std::exchange(hideOnce, false));
        if (offline || notFound)
            return std::nullopt;
        return files.value(path);
    }
    bool write(const QString &path, const QByteArray &data) override
    {
        if (offline)
            return false;
        files.insert(path, data);
        return true;
    }
    bool create(const QString &path, const QByteArray &data) override
    {
        there = !offline && files.contains(path);
        return !there && write(path, data);
    }
    bool move(const QString &from, const QString &to) override
    {
        if (offline)
            return false;
        QMap<QString, QByteArray> movedFiles;
        for (auto it = files.cbegin(); it != files.cend(); ++it)
            movedFiles.insert(it.key() == from || it.key().startsWith(from + u'/') ? to + it.key().mid(from.size())
                                                                                    : it.key(),
                              it.value());
        QSet<QString> movedFolders;
        for (const QString &f : std::as_const(folders))
            movedFolders.insert(f == from || f.startsWith(from + u'/') ? to + f.mid(from.size()) : f);
        files = movedFiles;
        folders = movedFolders;
        return true;
    }
    bool remove(const QString &path) override
    {
        if (offline)
            return false;
        files.remove(path);
        return true;
    }
    QString lastError() const override { return QStringLiteral("offline"); }
    bool lastErrorWasNotFound() const override { return notFound; }
    bool lastErrorWasThere() const override { return there; }
};

// Two connected ends of an in-memory connection (Wi-Fi tests)
struct PipeQueue
{
    QMutex mutex;
    QWaitCondition ready;
    QQueue<QByteArray> frames;
    bool closed = false;
};

class PipeEnd : public FrameChannel
{
public:
    PipeEnd(std::shared_ptr<PipeQueue> in, std::shared_ptr<PipeQueue> out)
        : m_in(std::move(in))
        , m_out(std::move(out))
    {
    }
    ~PipeEnd() override
    {
        QMutexLocker lock(&m_out->mutex);
        m_out->closed = true;
        m_out->ready.wakeAll();
    }
    bool send(const QByteArray &frame) override
    {
        QMutexLocker lock(&m_out->mutex);
        if (m_out->closed)
            return false;
        m_out->frames.enqueue(frame);
        m_out->ready.wakeAll();
        return true;
    }
    std::optional<QByteArray> receive() override
    {
        QMutexLocker lock(&m_in->mutex);
        while (m_in->frames.isEmpty() && !m_in->closed) {
            if (!m_in->ready.wait(&m_in->mutex, 10000))
                return std::nullopt;
        }
        if (m_in->frames.isEmpty())
            return std::nullopt;
        return m_in->frames.dequeue();
    }

private:
    std::shared_ptr<PipeQueue> m_in;
    std::shared_ptr<PipeQueue> m_out;
};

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

    void closeTellsFirstWhileOpen()
    {
        // Review round 11 (B1): closing the data tells first, while it is still open, so every
        // window that writes to it closes before the next data opens; closed data tells nothing
        Database db;
        QString error;
        QVERIFY2(db.open(file(u"close.db"_s), &error), qPrintable(error));
        QCOMPARE(db.schemaVersion(), Schema::Version);
        int told = 0;
        bool openWhenTold = false;
        connect(&db, &Database::aboutToClose, this, [&] {
            ++told;
            openWhenTold = db.isOpen();
        });
        db.close();
        QCOMPARE(told, 1);
        QVERIFY(openWhenTold);
        QVERIFY(!db.isOpen());
        db.close();
        QCOMPARE(told, 1);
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

    void anEarlyReturnLeavesTheBatchAroundItAsItWas()
    {
        // A function in a batch that only looks and returns is no failure of the batch; one that
        // wrote and then gave up takes everything with it, never a half (review round 14)
        Database db;
        QVERIFY(db.open(file(u"early-return.db"_s)));
        Store store(&db);
        const auto create = [&store](const QString &forename) {
            return store.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, forename } });
        };
        {
            Store::Transaction outer(&store);
            QVERIFY(!create(u"Lena"_s).isEmpty());
            {
                Store::Transaction looked(&store);
                QCOMPARE(store.select(u"student"_s).size(), 1);
            }
            QVERIFY(outer.end(true));
        }
        QCOMPARE(store.select(u"student"_s).size(), 1);
        {
            Store::Transaction outer(&store);
            QVERIFY(!create(u"Mika"_s).isEmpty());
            {
                Store::Transaction gaveUp(&store);
                QVERIFY(!create(u"Nora"_s).isEmpty());
            }
            QVERIFY(!outer.end(true));
        }
        QCOMPARE(store.select(u"student"_s).size(), 1);
        {
            Store::Transaction alone(&store);
            QVERIFY(!create(u"Ole"_s).isEmpty());
        }
        QCOMPARE(store.select(u"student"_s).size(), 1);
        QVERIFY(!create(u"Pia"_s).isEmpty());   // and nothing is left open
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
        QVERIFY(store.lastError().isEmpty());
        QVERIFY(!store.endBatch(true));
        QVERIFY(!store.lastError().isEmpty());   // a form tells by it that nothing was saved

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

    void whatSeveralHeardIsPutTogether()
    {
        // The questions and practice days of a coupling: in whatever order the changes of three devices
        // come in, everyone has all of it, on the productive database (docs/sync.md)
        const auto joined = [](const QString &field, const QStringList &all) {
            QString out;
            for (const QString &one : all)
                out = Schema::joined(field, out, one);
            return out;
        };
        QStringList questions { u"[{\"id\":\"b\",\"text\":\"Wo?\",\"at\":20}]"_s,
                                u"[{\"id\":\"a\",\"text\":\"Wann?\",\"at\":30,\"read\":true},{\"id\":\"b\",\"text\":\"Wo?\",\"at\":20}]"_s,
                                u"[{\"id\":\"a\",\"text\":\"Wann?\",\"at\":30},{\"id\":\"b\",\"text\":\"Wo?\",\"at\":20,\"read\":true},{\"id\":\"c\",\"text\":\"Wie?\",\"at\":20}]"_s,
                                QString(), u"{broken"_s };
        QStringList days { u"{\"2026-11-17\":{\"on\":true,\"at\":5}}"_s, u"{\"2026-11-17\":{\"on\":false,\"at\":6},\"2026-11-18\":{\"on\":false,\"at\":7}}"_s,
                           u"{\"2026-11-18\":{\"on\":true,\"at\":7},\"2026-11-19\":{\"on\":true,\"at\":1}}"_s, QString(), u"[]"_s };
        const QString allQuestions = u"[{\"at\":20,\"id\":\"b\",\"read\":true,\"text\":\"Wo?\"},{\"at\":20,\"id\":\"c\",\"text\":\"Wie?\"},{\"at\":30,\"id\":\"a\",\"read\":true,\"text\":\"Wann?\"}]"_s;
        const QString allDays = u"{\"2026-11-17\":{\"at\":6,\"on\":false},\"2026-11-18\":{\"at\":7,\"on\":true},\"2026-11-19\":{\"at\":1,\"on\":true}}"_s;
        std::sort(questions.begin(), questions.end());
        do {
            QCOMPARE(joined(u"questions"_s, questions), allQuestions);
            QCOMPARE(joined(u"questions"_s, { joined(u"questions"_s, questions.mid(0, 2)), joined(u"questions"_s, questions.mid(2)) }), allQuestions);
        } while (std::next_permutation(questions.begin(), questions.end()));
        std::sort(days.begin(), days.end());
        do {
            QCOMPARE(joined(u"practice_days"_s, days), allDays);
            QCOMPARE(joined(u"practice_days"_s, { joined(u"practice_days"_s, days.mid(0, 2)), joined(u"practice_days"_s, days.mid(2)) }), allDays);
        } while (std::next_permutation(days.begin(), days.end()));

        // Days are kept 120 days, counted from the newest one: the field does not grow for ever, and
        // it is the same in every order
        const QString old = u"{\"2026-07-20\":{\"on\":true,\"at\":1},\"2026-07-22\":{\"on\":true,\"at\":1}}"_s;   // 122 and 120 days before the 19th
        const QString kept = QString(allDays).insert(1, u"\"2026-07-22\":{\"at\":1,\"on\":true},"_s);
        QCOMPARE(joined(u"practice_days"_s, days + QStringList { old }), kept);
        QCOMPARE(joined(u"practice_days"_s, QStringList { old } + days), kept);
        QCOMPARE(joined(u"practice_days"_s, { old, allDays, old }), kept);

        // Through the sync, three devices, each of them changed without knowing the others
        Database db[4];
        std::unique_ptr<Store> store[4];
        for (int i = 0; i < 4; ++i) {
            QVERIFY(db[i].open(file(u"joined-%1.db"_s.arg(i))));
            QCOMPARE(db[i].schemaVersion(), 8);
            db[i].clock().setWallClock(&TestCore::fakeWall);
            store[i] = std::make_unique<Store>(&db[i]);
        }
        const QString id = store[0]->create(u"coupling"_s, { { u"student_id"_s, u"s"_s } });
        QVERIFY(store[1]->applyRemote(store[0]->changesSince({})) > 0);
        QVERIFY(store[2]->applyRemote(store[0]->changesSince({})) > 0);
        int device = 0;
        for (const QString &one : { questions.at(0), questions.at(1), questions.at(2), questions.at(3), questions.at(4) })
            if (one.startsWith(u'['))
                QVERIFY(store[device++]->update(u"coupling"_s, id, { { u"questions"_s, one } }));
        QCOMPARE(device, 3);
        QVERIFY(store[1]->update(u"coupling"_s, id, { { u"token"_s, u"T"_s } }));
        const auto from = [&](int to, int i) { return store[to]->applyRemote(store[i]->changesSince(store[to]->versionVector())) >= 0; };
        QVERIFY(from(3, 2) && from(3, 0) && from(3, 1));   // the newest one first
        QVERIFY(from(0, 1) && from(1, 0) && from(0, 2) && from(2, 0) && from(1, 2));
        for (const auto &one : store) {
            QCOMPARE(one->get(u"coupling"_s, id).value(u"questions"_s).toString(), allQuestions);
            QCOMPARE(one->get(u"coupling"_s, id).value(u"token"_s).toString(), u"T"_s);   // every other field as before
        }
        QCOMPARE(store[3]->applyRemote(store[0]->changesSince({})), 0);
        // A writer that knows less takes nothing out
        QVERIFY(store[0]->update(u"coupling"_s, id, { { u"questions"_s, u"[]"_s } }));
        QCOMPARE(store[0]->get(u"coupling"_s, id).value(u"questions"_s).toString(), allQuestions);
        QVERIFY(store[0]->changesSince(store[3]->versionVector()).isEmpty());
    }

    void compactingTheLogKeepsWhatSeveralHeard()
    {
        // Several log rows of one record become one (compactChangeLog). A new device is built from the
        // log alone: it has to know the same as from all the rows, also of the fields that are put
        // together instead of replaced (review round 12). On the productive database, the ways random
        const QString a = u"0190a0b0-0000-7000-8000-0000000000a1"_s, b = u"0190a0b0-0000-7000-8000-0000000000b2"_s;
        const QString row = u"0190a0b0-2222-7000-8000-00000000000c"_s;
        const auto questions = [](const QStringList &all) {   // "2r": the second one, read
            QJsonArray list;
            for (const QString &one : all) {
                QJsonObject q { { u"id"_s, u"q"_s + one.left(1) }, { u"text"_s, u"Frage "_s + one.left(1) }, { u"at"_s, one.left(1).toInt() } };
                if (one.endsWith(u'r'))
                    q.insert(u"read"_s, true);
                list.append(q);
            }
            return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact));
        };
        const auto change = [&](const QString &origin, qint64 seq, qint64 ms, const QVariantMap &fields) {
            return Change { origin, seq, HybridClock::make(1'800'000'000'000 + ms, int(seq)), u"coupling"_s, row, fields };
        };
        int number = 0;
        // What a device says after these changes, after the compaction, and a new device built from it
        const auto check = [&](const QList<Change> &changes, QStringList *says) {
            Database db, fresh;
            QVERIFY(db.open(file(u"compact-%1.db"_s.arg(++number))));
            QVERIFY(fresh.open(file(u"compact-%1.db"_s.arg(++number))));
            QCOMPARE(db.schemaVersion(), 8);
            Store store(&db), other(&fresh);
            QVERIFY(store.applyRemote(changes) >= 0);
            const auto read = [&](Store &from) {
                const QVariantMap c = from.get(u"coupling"_s, row);
                *says << c.value(u"questions"_s).toString() + u" "_s + c.value(u"allow_feedback"_s).toString();
            };
            read(store);
            QString error;
            QVERIFY2(db.compactChangeLog(&error), qPrintable(error));
            read(store);
            QVERIFY(other.applyRemote(store.changesSince({})) >= 0);
            read(other);
            *says << QString::number(store.changesSince({}).size());
        };

        // An earlier version on A took B's write as a whole and wrote again within two seconds
        QStringList says;
        check({ change(a, 10, 0, { { u"questions"_s, questions({ u"1"_s }) }, { u"allow_feedback"_s, 0 } }), change(b, 5, 500, { { u"questions"_s, questions({ u"2"_s }) } }),
                change(a, 11, 1000, { { u"questions"_s, questions({ u"2r"_s }) }, { u"allow_feedback"_s, 1 } }) }, &says);
        if (QTest::currentTestFailed())
            return;
        const QString all = Schema::joined(u"questions"_s, questions({ u"1"_s, u"2r"_s }), QString()) + u" 1"_s;
        QCOMPARE(says, (QStringList { all, all, all, u"2"_s }));   // the switch as before: the later one

        QRandomGenerator dice(12);
        int fewer = 0;
        for (int way = 0; way < 60; ++way) {
            QList<Change> changes;
            qint64 seq[2] { 0, 0 }, ms = 0;
            for (int i = 0; i < 12; ++i) {
                const int d = dice.bounded(2);
                ms += dice.bounded(1500);
                QStringList some;
                for (int q = 1; q <= 5; ++q)
                    if (dice.bounded(3) == 0)
                        some << QString::number(q) + (dice.bounded(3) == 0 ? u"r"_s : QString());
                changes << change(d == 0 ? a : b, ++seq[d], ms, { { u"questions"_s, questions(some) } });
            }
            says.clear();
            check(changes, &says);
            if (QTest::currentTestFailed())
                return;
            QCOMPARE(says.at(1), says.at(0));
            QCOMPARE(says.at(2), says.at(0));
            fewer += says.at(3).toInt() < changes.size() ? 1 : 0;
        }
        QVERIFY(fewer > 30);   // it was compacted

        // The way it comes about: a file of an old version in the folder, later a new folder
        MemoryFolder cloud, moved;
        Database c, d;
        QVERIFY(c.open(file(u"compact-c.db"_s)));
        QVERIFY(d.open(file(u"compact-d.db"_s)));
        Store sc(&c), sd(&d);
        FolderSync fc(&sc, &cloud);
        FolderSync::Status status;
        const QByteArray key = fc.unlock(u"Geige 3/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        const auto put = [&](const QString &origin, qint64 first, const QStringList &values, qint64 ms) {
            QJsonArray list;
            qint64 seq = first;
            for (const QString &value : values) {
                list.append(QJsonArray { origin, double(seq), HybridClock::format(HybridClock::make(1'800'000'000'000 + ms, int(seq)), origin),
                                         u"coupling"_s, row, u"questions"_s, Store::encodeValue(value) });
                ++seq;
                ms += 1000;
            }
            const QByteArray plain = qCompress(QJsonDocument(QJsonObject { { u"v"_s, 1 }, { u"changes"_s, list } }).toJson(QJsonDocument::Compact), 6);
            const QString name = u"%1-%2.bin"_s.arg(first, 12, 10, QLatin1Char('0')).arg(seq - 1, 12, 10, QLatin1Char('0'));
            cloud.folders.insert(u"Qupil/changes"_s);
            cloud.folders.insert(u"Qupil/changes/"_s + origin);
            cloud.files.insert(u"Qupil/changes/"_s + origin + u'/' + name, Crypto::seal(key, plain, (origin + u'/' + name).toUtf8()));
        };
        put(a, 1, { questions({ u"1"_s }), questions({ u"2r"_s }) }, 0);
        put(b, 1, { questions({ u"2"_s }) }, 500);
        FolderSync::Stats stats;
        QCOMPARE(fc.run(key, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QCOMPARE(sc.changesOf(a, 0).size(), 1);   // compacted
        FolderSync toNew(&sc, &moved), fromNew(&sd, &moved);
        const QByteArray newKey = toNew.unlock(u"Geige 4/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        QCOMPARE(toNew.run(newKey, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QCOMPARE(fromNew.run(fromNew.unlock(u"Geige 4/4"_s, &status), u"Tablet"_s, &stats), FolderSync::Status::Ok);
        const QString here = sc.get(u"coupling"_s, row).value(u"questions"_s).toString();
        QCOMPARE(here + u" 1"_s, all);
        QCOMPARE(sd.get(u"coupling"_s, row).value(u"questions"_s).toString(), here);
    }

    void aSaveWhileTheSyncWritesWaitsAndKeepsWhatCame()
    {
        // The sync writes from a second connection while the app is used. A save in the middle of it
        // waits, and what is put together (Schema::isJoined) is put together with what the sync has
        // brought by then, not with what was there before the wait (review round 13)
        const QString path = file(u"twoconnections.db"_s);
        const auto question = [](int n, bool read = false) {
            QJsonObject q { { u"id"_s, u"q%1"_s.arg(n, 4, 10, QLatin1Char('0')) }, { u"text"_s, u"Frage"_s }, { u"at"_s, n } };
            if (read)
                q.insert(u"read"_s, true);
            return q;
        };
        const auto text = [](const QJsonArray &list) { return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact)); };
        Database db;
        QVERIFY(db.open(path));
        QCOMPARE(db.schemaVersion(), 8);
        Store store(&db);
        const QString id = store.create(u"coupling"_s, { { u"questions"_s, text({ question(1) }) } });
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Ada"_s } });
        const QString tablet = u"0190a0b0-0000-7000-8000-0000000000d4"_s;
        const auto arrived = [&](int n) {
            return Change { tablet, n, HybridClock::make(QDateTime::currentMSecsSinceEpoch(), 0), u"coupling"_s, id, { { u"questions"_s, text({ question(n + 1) }) } } };
        };

        // The sync is in the middle of its transaction
        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            if (!other.open(path)) {
                written.release();
                return;
            }
            Store theirs(&other);
            theirs.beginBatch();
            const bool ok = theirs.applyRemote({ arrived(1) }) == 1;
            written.release();
            QThread::msleep(400);
            synced = theirs.endBatch(ok);
        }));
        sync->start();
        written.acquire();
        const bool saved = store.update(u"coupling"_s, id, { { u"questions"_s, text({ question(1, true) }) } });
        const QString error = store.lastError();
        QVERIFY(sync->wait());
        QVERIFY(synced);
        QVERIFY2(saved, qPrintable(error));
        QCOMPARE(store.get(u"coupling"_s, id).value(u"questions"_s).toString(), text({ question(1, true), question(2) }));

        // Again and again, at whatever moment: every save works, nothing that came is gone, and a new
        // device built from the log says the same
        const int many = 150;
        QAtomicInt failed = 0;
        sync.reset(QThread::create([&] {
            Database other;
            if (!other.open(path)) {
                failed = 1;
                return;
            }
            Store theirs(&other);
            for (int n = 2; n <= many; ++n) {
                if (theirs.applyRemote({ arrived(n) }) < 0)
                    failed.ref();
                QThread::msleep(2);
            }
        }));
        sync->start();
        int saves = 0, refused = 0;
        while (!sync->isFinished() || saves < 20) {
            ++saves;
            refused += store.update(u"coupling"_s, id, { { u"questions"_s, text({ question(saves % many + 1, true) }) } }) ? 0 : 1;
            refused += store.update(u"student"_s, student, { { u"forename"_s, u"Ada %1"_s.arg(saves) } }) ? 0 : 1;
        }
        QVERIFY(sync->wait());
        QCOMPARE(failed.loadRelaxed(), 0);
        QCOMPARE(refused, 0);
        const QString here = store.get(u"coupling"_s, id).value(u"questions"_s).toString();
        QCOMPARE(QJsonDocument::fromJson(here.toUtf8()).array().size(), many + 1);
        Database fresh;
        QVERIFY(fresh.open(file(u"twoconnections-new.db"_s)));
        Store built(&fresh);
        QVERIFY(built.applyRemote(store.changesSince({})) > 0);
        QCOMPARE(built.get(u"coupling"_s, id).value(u"questions"_s).toString(), here);
    }

    void aFormWithAnUnchangedFieldKeepsWhatCame()
    {
        // A form sends all of its fields. One the user did not change is no change, also when the
        // sync brings another value for it while the save waits (fresh check after review round 13)
        const QString path = file(u"unchangedfield.db"_s);
        Database db;
        QVERIFY(db.open(path));
        Store store(&db);
        const QString id = store.create(u"student"_s, { { u"forename"_s, u"Ada"_s }, { u"surname"_s, u"Muster"_s } });
        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            if (!other.open(path)) {
                written.release();
                return;
            }
            Store theirs(&other);
            theirs.beginBatch();
            const bool ok = theirs.applyRemote({ Change { u"0190a0b0-0000-7000-8000-0000000000d4"_s, 1, HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 1000, 0),
                                                          u"student"_s, id, { { u"surname"_s, u"Beispiel"_s } } } }) == 1;
            written.release();
            QThread::msleep(200);
            synced = theirs.endBatch(ok);
        }));
        sync->start();
        written.acquire();
        const bool saved = store.update(u"student"_s, id, { { u"forename"_s, u"Ida"_s }, { u"surname"_s, u"Muster"_s } });
        QVERIFY(sync->wait());
        QVERIFY(synced && saved);
        QCOMPARE(store.get(u"student"_s, id).value(u"forename"_s).toString(), u"Ida"_s);
        QCOMPARE(store.get(u"student"_s, id).value(u"surname"_s).toString(), u"Beispiel"_s);
    }

    void aWriteOnThisDeviceIsTheNewest_data()
    {
        QTest::addColumn<bool>("restart");
        QTest::newRow("at once") << false;
        QTest::newRow("after a restart") << true;
    }

    void aWriteOnThisDeviceIsTheNewest()
    {
        // The clock of another device is two minutes ahead. The sync, on its own connection, brought
        // its change; the app's connection has not heard of that time. A change made here after it
        // counts on every device, not only on this one (fresh check after review round 13)
        QFETCH(bool, restart);
        const QString path = file(u"newest-%1.db"_s.arg(restart));
        auto db = std::make_unique<Database>();
        QVERIFY(db->open(path));
        auto store = std::make_unique<Store>(db.get());
        const QString id = store->create(u"student"_s, { { u"forename"_s, u"Ada"_s } });
        {
            Database other;
            QVERIFY(other.open(path));
            Store theirs(&other);
            QCOMPARE(theirs.applyRemote({ Change { u"0190a0b0-0000-7000-8000-0000000000d4"_s, 1, HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 120000, 0),
                                                   u"student"_s, id, { { u"forename"_s, u"Ida"_s } } } }), 1);
        }
        if (restart) {
            QVERIFY(!store->create(u"student"_s, { { u"forename"_s, u"Mia"_s } }).isEmpty());   // writes the app's clock, an earlier one
            store.reset();
            db = std::make_unique<Database>();
            QVERIFY(db->open(path));
            store = std::make_unique<Store>(db.get());
        }
        QVERIFY(store->update(u"student"_s, id, { { u"forename"_s, u"Eva"_s } }));
        Database fresh;
        QVERIFY(fresh.open(file(u"newest-new-%1.db"_s.arg(restart))));
        Store built(&fresh);
        QVERIFY(built.applyRemote(store->changesSince({})) > 0);
        QCOMPARE(store->get(u"student"_s, id).value(u"forename"_s).toString(), u"Eva"_s);
        QCOMPARE(built.get(u"student"_s, id).value(u"forename"_s).toString(), u"Eva"_s);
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

    void oneQupilPerDataFolder()
    {
        // A second Qupil on the same data folder does not start; once the first has ended, it can
        const QString folder = file(u"lock-folder"_s);
        auto first = std::make_unique<InstanceLock>();
        QCOMPARE(first->acquire(folder), InstanceLock::Acquired);
        InstanceLock second;
        QCOMPARE(second.acquire(folder), InstanceLock::HeldByAnother);
        first.reset();
        InstanceLock third;
        QCOMPARE(third.acquire(folder), InstanceLock::Acquired);
        // Another folder is another Qupil (test mode and screenshots use their own)
        InstanceLock elsewhere;
        QCOMPARE(elsewhere.acquire(file(u"other-folder"_s)), InstanceLock::Acquired);
    }

    void verifiedBackup()
    {
        // datenbewahrung §2: the copy is checked (integrity, same inventory) and hashed; a
        // backup that cannot be written or checked does not exist afterwards
        const QString live = file(u"verified-live.db"_s);
        Database db;
        QVERIFY(db.open(live));
        Store s(&db);
        const QString student = s.create(u"student"_s, { { u"surname"_s, u"Sicher"_s } });
        const QString lesson = s.create(u"lesson"_s, { { u"kind"_s, 1 } });
        const QString m = s.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
                                                      { u"start_date"_s, u"2015-09-01"_s } });
        for (int i = 0; i < 30; ++i)
            QVERIFY(!s.create(u"note"_s, { { u"membership_id"_s, m }, { u"date"_s, QDate(2016, 1, 1).addDays(i * 90).toString(Qt::ISODate) },
                                           { u"content"_s, u"Notiz %1"_s.arg(i) } }).isEmpty());
        QVERIFY(s.remove(u"note"_s, s.select(u"note"_s, u"deleted = 0"_s).first().value(u"id"_s).toString()));

        const QString backup = file(u"verified-backup.db"_s);
        QString error;
        QByteArray sha;
        QVERIFY2(db.verifiedBackupTo(backup, &error, &sha), qPrintable(error));
        QCOMPARE(sha.size(), 64);
        QFile f(backup);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex(), sha);

        // The inventory: numbers, dates and hashes only
        const Inventory inv = Inventory::of(db.connection());
        // Restored in a separate place (as a new device would): the same data
        {
            const QString restored = file(u"verified-restored.db"_s);
            QVERIFY(QFile::copy(backup, restored));
            Database other;
            QVERIFY(other.open(restored));
            QCOMPARE(Inventory::of(other.connection()), inv);
            QVERIFY(other.resetDeviceId());
            // (What was never sent is the new device's in the log: the same changes, another origin)
            Inventory mine = inv, theirs = Inventory::of(other.connection());
            QVERIFY(mine.checksums.remove(u"change_log"_s) == 1 && theirs.checksums.remove(u"change_log"_s) == 1);
            QCOMPARE(theirs, mine);
        }
        QVERIFY(inv.isValid());
        QCOMPARE(inv.rows.value(u"note"_s), 30);
        QCOMPARE(inv.visible.value(u"note"_s), 29);
        QCOMPARE(inv.lastDate.value(u"note.date"_s), QDate(2016, 1, 1).addDays(29 * 90).toString(Qt::ISODate));
        QVERIFY(!inv.toText().contains(u"Sicher"_s));
        QVERIFY(!inv.toText().contains(u"Notiz"_s));
        // The origin of imported data: a path or a picked copy's file name can name a person
        db.setMeta(u"imported_from"_s, u"/home/beispiel/Qupil Lena Sicher"_s);
        db.setMeta(u"imported_copy"_s, u"Qupil von Lena Sicher.db"_s);
        const QString origin = Inventory::of(db.connection()).toText();
        QVERIFY(origin.contains(u"imported_copy: (set)"_s));
        QVERIFY(!origin.contains(u"Sicher"_s));
        QVERIFY(!origin.contains(u"Lena"_s));
        db.setMeta(u"imported_from"_s, QString());
        db.setMeta(u"imported_copy"_s, QString());
        // Every synchronised table is in the inventory, so a backup check never misses a
        // table that a later schema adds (Phase 2)
        for (const EntityDef &e : Schema::entities())
            QVERIFY2(Inventory::tables().contains(e.name), qPrintable(e.name));
        // A change shows in the inventory: the backup no longer has the same data
        QVERIFY(s.update(u"student"_s, student, { { u"surname"_s, u"Anders"_s } }));
        const Inventory changed = Inventory::of(db.connection());
        QVERIFY(changed != inv);
        QVERIFY(changed.differences(inv).contains(u"student"_s));

        // Cannot be written: false, and nothing that looks like a backup stays behind
        const QString nowhere = file(u"no-such-folder/backup.db"_s);
        QVERIFY(!db.verifiedBackupTo(nowhere, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!QFileInfo::exists(nowhere));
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

    void folderSetUpByTwoAtOnce()
    {
        // The key file of another device appears right after this one looked for it (review round
        // 3): it is told, and the key file stays as it is
        MemoryFolder cloud;
        FolderSync::Status status;
        const QByteArray first = FolderSync(nullptr, &cloud).unlock(u"Bratsche 4/4"_s, &status);
        QVERIFY(!first.isEmpty());
        const QMap<QString, QByteArray> files = cloud.files;
        for (const bool hidden : { true, false }) {
            cloud.hideOnce = hidden;
            QVERIFY(FolderSync(nullptr, &cloud).unlock(u"Bratsche 4/4"_s, &status, FolderSync::Want::New).isEmpty());
            QCOMPARE(status, FolderSync::Status::AlreadyThere);
        }
        QCOMPARE(cloud.files, files);
        QCOMPARE(FolderSync(nullptr, &cloud).unlock(u"Bratsche 4/4"_s, &status, FolderSync::Want::Existing), first);
    }

    void whatCameAfterTheDeletionIsSeen_data()
    {
        QTest::addColumn<bool>("deleterFirst");
        QTest::addColumn<QString>("what");
        for (const bool first : { true, false })
            for (const char *what : { "note", "plan", "membership", "edited" })
                QTest::addRow("%s, %s", what, first ? "the deletion is synced first" : "the note is synced first") << first << QString::fromLatin1(what);
    }

    void whatCameAfterTheDeletionIsSeen()
    {
        // The laptop archives and deletes Lena, the iPad was offline and has something of hers that
        // the laptop does not know. It is not in the archive, so it must be seen (S1, OP-103;
        // decision of 29.12.2026: she is there again, without a lesson)
        QFETCH(bool, deleterFirst);
        QFETCH(QString, what);
        MemoryFolder cloud;
        Database a, b;
        QFile::remove(file(u"back-a.db"_s));
        QFile::remove(file(u"back-b.db"_s));
        QVERIFY(a.open(file(u"back-a.db"_s)) && b.open(file(u"back-b.db"_s)));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        const QString lesson = laptop.create(u"lesson"_s, { { u"name"_s, u"EU Lena"_s }, { u"active"_s, 1 } });
        const QString membership = laptop.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, lena }, { u"start_date"_s, u"2024-09-01"_s } });
        const QString old = laptop.create(u"note"_s, { { u"membership_id"_s, membership }, { u"content"_s, u"Tonleiter"_s } });
        FolderSync fa(&laptop, &cloud), fb(&ipad, &cloud);
        FolderSync::Status status;
        const QByteArray key = fa.unlock(u"Bratsche 4/4"_s, &status);
        FolderSync::Stats onLaptop, onIpad;
        QCOMPARE(fa.run(key, u"Laptop"_s, &onLaptop), FolderSync::Status::Ok);
        QCOMPARE(fb.run(key, u"iPad"_s, &onIpad), FolderSync::Status::Ok);
        QVERIFY(onLaptop.broughtBack.isEmpty() && onIpad.broughtBack.isEmpty());

        QString came = old;
        QString where = membership;
        if (what == u"edited"_s) {
            QVERIFY(ipad.update(u"note"_s, old, { { u"content"_s, u"Tonleiter in Terzen"_s } }));
        } else {
            if (what == u"membership"_s)   // a second lesson the laptop does not know, with a note
                where = ipad.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, lena }, { u"start_date"_s, u"2026-12-01"_s } });
            came = ipad.create(what == u"plan"_s ? u"plan"_s : u"note"_s, { { u"membership_id"_s, where }, { u"content"_s, u"Bourrée"_s } });
        }
        QVERIFY(laptop.remove(u"note"_s, old) && laptop.remove(u"membership"_s, membership) && laptop.remove(u"student"_s, lena));

        onLaptop = {};
        onIpad = {};
        QStringList told;
        for (int i = 0; i < 4; ++i) {
            const bool turn = (i % 2 == 0) == deleterFirst;
            QCOMPARE(turn ? fa.run(key, u"Laptop"_s, &onLaptop) : fb.run(key, u"iPad"_s, &onIpad), FolderSync::Status::Ok);
            told += turn ? std::exchange(onLaptop.broughtBack, {}) : std::exchange(onIpad.broughtBack, {});
        }
        QVERIFY(!told.isEmpty());
        QCOMPARE(told.first(), u"Lena Muster"_s);
        for (Store *s : { &laptop, &ipad }) {
            QCOMPARE(s->get(u"student"_s, lena).value(u"deleted"_s).toInt(), 0);
            const QVariantMap m = s->get(u"membership"_s, where);
            QCOMPARE(m.value(u"deleted"_s).toInt(), 0);
            QCOMPARE(m.value(u"end_date"_s).toString(), Clock::today().toString(Qt::ISODate));   // no lesson in the timetable
            QCOMPARE(m.value(u"previous_name"_s).toString(), u"EU Lena"_s);
            const QVariantMap n = s->get(what == u"plan"_s ? u"plan"_s : u"note"_s, came);
            QCOMPARE(n.value(u"deleted"_s).toInt(), 0);
            QCOMPARE(n.value(u"content"_s).toString(), what == u"edited"_s ? u"Tonleiter in Terzen"_s : u"Bourrée"_s);
            if (what != u"edited"_s)
                QCOMPARE(s->get(u"note"_s, old).value(u"deleted"_s).toInt(), 1);   // archived and deleted, stays so
        }
        QCOMPARE(laptop.versionVector(), ipad.versionVector());
        // Archived and deleted once more: that is it, nobody brings her back
        for (const QVariantMap &n : laptop.select(u"note"_s, u"deleted = 0"_s) + laptop.select(u"plan"_s, u"deleted = 0"_s))
            QVERIFY(laptop.remove(laptop.exists(u"note"_s, n.value(u"id"_s).toString()) ? u"note"_s : u"plan"_s, n.value(u"id"_s).toString()));
        for (const QVariantMap &m : laptop.select(u"membership"_s, u"deleted = 0"_s))
            QVERIFY(laptop.remove(u"membership"_s, m.value(u"id"_s).toString()));
        QVERIFY(laptop.remove(u"student"_s, lena));
        QCOMPARE(fa.run(key, u"Laptop"_s, &onLaptop), FolderSync::Status::Ok);
        QCOMPARE(fb.run(key, u"iPad"_s, &onIpad), FolderSync::Status::Ok);
        QVERIFY(onLaptop.broughtBack.isEmpty() && onIpad.broughtBack.isEmpty());
        QCOMPARE(ipad.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 1);
    }

    void aTimeKnowsItsMilliseconds()
    {
        const qint64 ms = QDateTime(QDate(2026, 12, 29), QTime(12, 0), QTimeZone::utc()).toMSecsSinceEpoch();
        QCOMPARE(HybridClock::msOf(HybridClock::make(ms, 65535)), ms);   // the counter is no part of it (Ids.h)
    }

    void ownChangesFromTwoConnectionsAllCount()
    {
        // The app and the sync each have their connection to the same data, and both write changes of
        // this device. Every one has its own number, else it would be missing on all other devices,
        // and nobody would be told (S1, fresh check of 29.12.2026)
        const QString path = file(u"two-writers.db"_s);
        Database app, worker;
        QVERIFY(app.open(path) && worker.open(path));
        Store inApp(&app), inSync(&worker);
        QStringList ids;
        const auto write = [&ids](Store &s) { ids << s.create(u"note"_s, { { u"content"_s, u"Bourrée %1"_s.arg(ids.size()) } }); };
        write(inApp);
        write(inSync);
        write(inSync);
        write(inApp);
        write(inApp);
        write(inSync);
        write(inApp);
        Database tablet;
        QVERIFY(tablet.open(file(u"two-writers-tablet.db"_s)));
        Store there(&tablet);
        QVERIFY(there.applyRemote(inApp.changesSince({})) > 0);
        for (const QString &id : std::as_const(ids))
            QVERIFY2(there.exists(u"note"_s, id), qPrintable(id));
    }

    void whatBelongsTogetherIsChangedTogether_data()
    {
        QTest::addColumn<QString>("entity");
        QTest::addColumn<QVariantMap>("record");
        QTest::addColumn<QVariantMap>("moved");
        QTest::addColumn<QVariantMap>("changed");
        QTest::addColumn<bool>("tabletFirst");
        for (const bool first : { false, true }) {
            const QByteArray order = first ? ", the tablet syncs first" : ", the laptop syncs first";
            QTest::newRow("lesson" + order) << u"lesson"_s
                << QVariantMap { { u"weekday"_s, 1 }, { u"start_time"_s, u"14:00"_s }, { u"end_time"_s, u"14:45"_s } }
                << QVariantMap { { u"weekday"_s, 3 }, { u"start_time"_s, u"16:00"_s }, { u"end_time"_s, u"16:45"_s } } << QVariantMap { { u"end_time"_s, u"15:00"_s } } << first;
            QTest::newRow("event" + order) << u"event"_s << QVariantMap { { u"date"_s, u"2026-06-13"_s }, { u"time"_s, u"18:00"_s } }
                << QVariantMap { { u"date"_s, u"2026-06-20"_s }, { u"time"_s, u"11:00"_s } } << QVariantMap { { u"time"_s, u"17:00"_s } } << first;
            QTest::newRow("activity" + order) << u"activity"_s << QVariantMap { { u"continuous"_s, 1 }, { u"weekday"_s, 1 }, { u"time"_s, u"18:00"_s } }
                << QVariantMap { { u"weekday"_s, 4 }, { u"time"_s, u"10:00"_s } } << QVariantMap { { u"time"_s, u"19:00"_s } } << first;
            // Whose it is: at a lesson on the tablet, Ben's on the laptop (review round 3 of PR #33)
            QTest::newRow("reminder" + order) << u"reminder"_s << QVariantMap { { u"mode"_s, 2 }, { u"student_id"_s, u"anna"_s }, { u"lesson_id"_s, QString() } }
                << QVariantMap { { u"mode"_s, 3 }, { u"student_id"_s, QString() }, { u"lesson_id"_s, u"ensemble"_s } } << QVariantMap { { u"student_id"_s, u"ben"_s } } << first;
            // Given back on the tablet, another one rented later on the laptop: it is rented
            QTest::newRow("rental" + order) << u"student"_s << QVariantMap { { u"rental"_s, 1 }, { u"rental_desc"_s, u"Geige 3/4"_s }, { u"rental_since"_s, u"2025-09-01"_s } }
                << QVariantMap { { u"rental"_s, 0 } } << QVariantMap { { u"rental_desc"_s, u"Geige 4/4"_s } } << first;
            QTest::newRow("loan" + order) << u"library_item"_s << QVariantMap { { u"lent_to"_s, u"anna"_s }, { u"lent_since"_s, u"2026-10-01"_s } }
                << QVariantMap { { u"lent_to"_s, u"clara"_s }, { u"lent_since"_s, u"2026-11-01"_s } } << QVariantMap { { u"lent_to"_s, u"ben"_s } } << first;
        }
    }
    void whatBelongsTogetherIsChangedTogether()
    {
        // Moved on the tablet, then made longer on the laptop that does not know it yet: the last change
        // counts as a whole, not Thursday 16:00 to 15:00 (fresh check of 30.12.2026)
        QFETCH(QString, entity);
        QFETCH(QVariantMap, record);
        QFETCH(QVariantMap, moved);
        QFETCH(QVariantMap, changed);
        QFETCH(bool, tabletFirst);
        Database a, b;
        QFile::remove(file(u"group-a.db"_s));
        QFile::remove(file(u"group-b.db"_s));
        QVERIFY(a.open(file(u"group-a.db"_s)) && b.open(file(u"group-b.db"_s)));
        Store laptop(&a), tablet(&b);
        const QString id = laptop.create(entity, record);
        QVERIFY(tablet.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(tablet.update(entity, id, moved));
        QTest::qSleep(2);
        QVERIFY(laptop.update(entity, id, changed));
        for (const bool toTablet : { tabletFirst, !tabletFirst })
            QVERIFY((toTablet ? tablet.applyRemote(laptop.changesSince({})) : laptop.applyRemote(tablet.changesSince({}))) >= 0);
        QVariantMap expected = record;
        for (auto it = changed.cbegin(); it != changed.cend(); ++it)
            expected.insert(it.key(), it.value());
        for (const Store *s : { &laptop, &tablet })
            for (auto it = expected.cbegin(); it != expected.cend(); ++it)
                QCOMPARE(s->get(entity, id).value(it.key()).toString(), it.value().toString());
    }
    void theEndOfAnActivityIsAChangeOfItsOwn()
    {
        // Ended on the tablet, then another time on the laptop that does not know: it has ended
        Database a, b;
        QFile::remove(file(u"end-a.db"_s));
        QFile::remove(file(u"end-b.db"_s));
        QVERIFY(a.open(file(u"end-a.db"_s)) && b.open(file(u"end-b.db"_s)));
        Store laptop(&a), tablet(&b);
        const QString id = laptop.create(u"activity"_s, { { u"continuous"_s, 1 }, { u"weekday"_s, 1 }, { u"time"_s, u"17:00"_s } });
        QVERIFY(tablet.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(tablet.update(u"activity"_s, id, { { u"end_date"_s, u"2026-12-20"_s } }));
        QTest::qSleep(2);
        QVERIFY(laptop.update(u"activity"_s, id, { { u"time"_s, u"17:15"_s } }));
        QVERIFY(laptop.applyRemote(tablet.changesSince({})) >= 0);
        QCOMPARE(laptop.get(u"activity"_s, id).value(u"end_date"_s).toString(), u"2026-12-20"_s);
        QCOMPARE(laptop.get(u"activity"_s, id).value(u"time"_s).toString(), u"17:15"_s);
    }
    void whatBelongsToTheStudentBringsThemBack_data()
    {
        QTest::addColumn<QString>("what");
        for (const char *what : { "notes of the student", "activity", "reminder", "coupling" })
            QTest::newRow(what) << QString::fromLatin1(what);
    }

    void whatBelongsToTheStudentBringsThemBack()
    {
        // Not at a lesson but at the student: a text in the student form, an activity, a reminder; and
        // a coupling whose link would stay open with nobody to end it (D-33)
        QFETCH(QString, what);
        Database a, b;
        QFile::remove(file(u"own-a.db"_s));
        QFile::remove(file(u"own-b.db"_s));
        QVERIFY(a.open(file(u"own-a.db"_s)) && b.open(file(u"own-b.db"_s)));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        ipad.beginSync();
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(ipad.bringBackHidden().isEmpty());
        if (what == u"notes of the student"_s)
            QVERIFY(ipad.update(u"student"_s, lena, { { u"notes"_s, u"neue Bratsche ab Mai"_s } }));
        else if (what == u"activity"_s)
            QVERIFY(!ipad.create(u"activity"_s, { { u"student_id"_s, lena }, { u"description"_s, u"Orchester"_s } }).isEmpty());
        else if (what == u"reminder"_s)
            QVERIFY(!ipad.create(u"reminder"_s, { { u"student_id"_s, lena }, { u"mode"_s, 2 }, { u"text"_s, u"Saiten mitbringen"_s } }).isEmpty());
        else
            QVERIFY(!ipad.create(u"coupling"_s, { { u"student_id"_s, lena }, { u"share_id"_s, u"7"_s } }).isEmpty());
        QVERIFY(laptop.remove(u"student"_s, lena));

        laptop.beginSync();
        QVERIFY(laptop.applyRemote(ipad.changesSince({})) > 0);
        QCOMPARE(laptop.bringBackHidden(), QStringList { u"Lena Muster"_s });
        QCOMPARE(laptop.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 0);
        // Told once, also when the sync failed after it and Qupil was closed
        {
            Store later(&a);
            QCOMPARE(later.takeBroughtBack(), QStringList { u"Lena Muster"_s });
            QVERIFY(later.takeBroughtBack().isEmpty());
        }
        // Only what no archive shows: the student stays deleted
        QVERIFY(laptop.remove(u"student"_s, lena));
        ipad.beginSync();
        QVERIFY(ipad.update(u"student"_s, lena, { { u"recital_interval"_s, 3 } }));
        for (const char *table : { "activity", "reminder", "coupling" })
            for (const QVariantMap &r : laptop.select(QLatin1StringView(table)))
                QVERIFY(laptop.remove(QLatin1StringView(table), r.value(u"id"_s).toString()));
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(ipad.changesSince({})) >= 0);
        QVERIFY(laptop.bringBackHidden().isEmpty());
    }

    void aLessonTheDeleterDidNotKnowIsSeenHere()
    {
        // Only the student's deletion comes: this device's own lesson and note are hidden by it
        Database a, b;
        QVERIFY(a.open(file(u"lesson-a.db"_s)) && b.open(file(u"lesson-b.db"_s)));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        const QString m = ipad.create(u"membership"_s, { { u"student_id"_s, lena } });
        QVERIFY(!ipad.create(u"note"_s, { { u"membership_id"_s, m }, { u"content"_s, u"Bourrée"_s } }).isEmpty());
        QVERIFY(laptop.remove(u"student"_s, lena));
        ipad.beginSync();
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QCOMPARE(ipad.bringBackHidden(), QStringList { u"Muster"_s });
    }

    void whoComesBackComesWithEverything_data()
    {
        QTest::addColumn<bool>("withText");
        QTest::newRow("a changed text and a plan") << true;
        QTest::newRow("two lessons, a note and a plan") << false;
    }

    void whoComesBackComesWithEverything()
    {
        // More than one reason at once: the plan is seen, too, though she is back for another; and a
        // lesson only the iPad knew, with nothing in it, is over like the others (29.12.2026)
        QFETCH(bool, withText);
        Database a, b;
        QFile::remove(file(u"all-a.db"_s));
        QFile::remove(file(u"all-b.db"_s));
        QVERIFY(a.open(file(u"all-a.db"_s)) && b.open(file(u"all-b.db"_s)));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        const QString one = laptop.create(u"membership"_s, { { u"student_id"_s, lena } }), two = laptop.create(u"membership"_s, { { u"student_id"_s, lena } });
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        if (withText)
            QVERIFY(ipad.update(u"student"_s, lena, { { u"notes"_s, u"neue Bratsche"_s } }));
        else
            QVERIFY(!ipad.create(u"note"_s, { { u"membership_id"_s, one }, { u"content"_s, u"Bourrée"_s } }).isEmpty());
        QVERIFY(!ipad.create(u"plan"_s, { { u"membership_id"_s, two }, { u"content"_s, u"Vibrato"_s } }).isEmpty());
        const QString fresh = ipad.create(u"membership"_s, { { u"student_id"_s, lena } });
        QVERIFY(laptop.remove(u"membership"_s, one) && laptop.remove(u"membership"_s, two) && laptop.remove(u"student"_s, lena));
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(ipad.changesSince({})) > 0);
        QCOMPARE(laptop.bringBackHidden(), QStringList { u"Muster"_s });
        QCOMPARE(laptop.get(u"membership"_s, two).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(laptop.get(u"membership"_s, one).value(u"deleted"_s).toInt(), withText ? 1 : 0);
        for (const QVariantMap &m : laptop.select(u"membership"_s, u"student_id = ?"_s, { lena }))
            QCOMPARE(m.value(u"end_date"_s).toString(), Clock::today().toString(Qt::ISODate));
        QVERIFY(laptop.exists(u"membership"_s, fresh));
    }

    void aDeviceReplacedByTheFolderLooksFromThenOn()
    {
        MemoryFolder cloud;
        Database a;
        QVERIFY(a.open(file(u"replaced-a.db"_s)));
        Store sa(&a);
        QVERIFY(!sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        FolderSync fa(&sa, &cloud);
        FolderSync::Status status;
        const QByteArray key = fa.unlock(u"Bratsche 4/4"_s, &status);
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        const QString path = file(u"replaced-b.db"_s);
        QVERIFY(FolderSync::loadInto(path, &cloud, key, u"iPad"_s, u"2.0"_s).complete());
        Database b;
        QVERIFY(b.open(path));
        QCOMPARE(b.meta(u"first_sync"_s), QString());
    }

    void aDeletionAfterABrokenOffFirstSync()
    {
        // A new device, its first sync breaks off, the teacher works with what is there and deletes Lena. What
        // the rest of the sync brings of her was not in her archive: she is back. Whom the others deleted long
        // ago stays deleted, and that Mika has a note as well changes nothing (review round 8 of PR #33)
        Database a, b, c;
        QVERIFY(a.open(file(u"first-a.db"_s)) && b.open(file(u"first-b.db"_s)) && c.open(file(u"first-c.db"_s)));
        Store laptop(&a), ipad(&b);
        QStringList students, memberships, notes;
        for (const QString &name : { u"Muster"_s, u"Beispiel"_s, u"Probe"_s }) {
            students << laptop.create(u"student"_s, { { u"surname"_s, name } });
            memberships << laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, students.last() } });
            notes << laptop.create(u"note"_s, { { u"membership_id"_s, memberships.last() }, { u"content"_s, u"Tonleiter"_s } });
        }
        const QList<Change> first = laptop.changesSince({});
        QVERIFY(ipad.applyRemote(first) > 0);
        for (const QString &n : notes)
            QVERIFY(ipad.update(u"note"_s, n, { { u"content"_s, u"Tonleiter in Terzen"_s } }));
        QVERIFY(laptop.remove(u"note"_s, notes.at(1)) && laptop.remove(u"membership"_s, memberships.at(1)) && laptop.remove(u"student"_s, students.at(1)));
        {
            Store fresh(&c);
            fresh.beginSync();
            QVERIFY(fresh.applyRemote(first) > 0);   // here it breaks off
        }
        Store fresh(&c);   // Qupil was started again
        QVERIFY(fresh.remove(u"note"_s, notes.at(0)) && fresh.remove(u"membership"_s, memberships.at(0)) && fresh.remove(u"student"_s, students.at(0)));
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(laptop.changesSince({})) >= 0 && fresh.applyRemote(ipad.changesSince({})) > 0);
        QCOMPARE(fresh.bringBackHidden(), QStringList { u"Muster"_s });
        QCOMPARE(fresh.get(u"note"_s, notes.at(0)).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(fresh.get(u"note"_s, notes.at(0)).value(u"content"_s).toString(), u"Tonleiter in Terzen"_s);
        QVERIFY(fresh.get(u"student"_s, students.at(1)).value(u"deleted"_s).toInt() != 0);
        QCOMPARE(fresh.get(u"student"_s, students.at(2)).value(u"deleted"_s).toInt(), 0);
        QVERIFY(fresh.bringBackHidden().isEmpty());
    }

    void oneWritesUnderWhomTheOthersDeletedInTheFirstSync()
    {
        // The new device has written something of its own meanwhile, and deleted somebody. A note left under a
        // student the others deleted is still history
        Database a, c;
        QVERIFY(a.open(file(u"past-a.db"_s)) && c.open(file(u"past-c.db"_s)));
        Store laptop(&a), fresh(&c);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }), mika = laptop.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s } });
        const QString hers = laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, lena } });
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(laptop.changesSince({})) > 0 && fresh.remove(u"student"_s, mika));
        QVERIFY(!laptop.create(u"note"_s, { { u"membership_id"_s, hers }, { u"content"_s, u"Gavotte"_s } }).isEmpty());
        QVERIFY(!laptop.create(u"activity"_s, { { u"student_id"_s, lena }, { u"description"_s, u"Vorspiel"_s } }).isEmpty());
        QVERIFY(laptop.remove(u"membership"_s, hers) && laptop.remove(u"student"_s, lena));
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(fresh.bringBackHidden().isEmpty());
        QVERIFY(fresh.get(u"student"_s, lena).value(u"deleted"_s).toInt() != 0 && fresh.get(u"student"_s, mika).value(u"deleted"_s).toInt() != 0);
    }

    void whatWasWrittenAfterABrokenOffFirstSync_data()
    {
        QTest::addColumn<QString>("entity");
        QTest::newRow("a note") << u"note"_s;
        QTest::newRow("an activity") << u"activity"_s;
        QTest::newRow("a lesson more") << u"membership"_s;   // review round 9 of PR #33
        QTest::newRow("her telephone number") << u"student"_s;
    }
    void whatWasWrittenAfterABrokenOffFirstSync()
    {
        // A new device, its first sync breaks off, the teacher writes something for Lena. The rest brings that the
        // others deleted her long ago: she is back with it, as after every other sync (check after review round 8)
        QFETCH(QString, entity);
        Database a, c;
        QVERIFY(a.open(file(u"wrote-a-%1.db"_s.arg(entity))) && c.open(file(u"wrote-c-%1.db"_s.arg(entity))));
        Store laptop(&a), fresh(&c);
        QStringList students, memberships;
        for (const QString &name : { u"Muster"_s, u"Beispiel"_s }) {
            students << laptop.create(u"student"_s, { { u"surname"_s, name } });
            memberships << laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, students.last() } });
        }
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(laptop.changesSince({})) > 0);   // here it breaks off
        QString own = students.at(0);
        if (entity == u"note"_s)
            own = fresh.create(entity, { { u"membership_id"_s, memberships.at(0) }, { u"content"_s, u"Gavotte"_s } });
        else if (entity == u"activity"_s)
            own = fresh.create(entity, { { u"student_id"_s, own }, { u"description"_s, u"Vorspiel"_s } });
        else if (entity == u"membership"_s)
            own = fresh.create(entity, { { u"student_id"_s, own }, { u"lesson_id"_s, u"more"_s } });
        // Of Mika something was left over there as well: that is history
        QVERIFY(!laptop.create(u"activity"_s, { { u"student_id"_s, students.at(1) }, { u"description"_s, u"Konzert"_s } }).isEmpty());
        for (int i : { 0, 1 })
            QVERIFY(laptop.remove(u"membership"_s, memberships.at(i)) && laptop.remove(u"student"_s, students.at(i)));
        QTest::qWait(5);
        if (entity == u"student"_s)   // after the others deleted her: they cannot have known
            QVERIFY(fresh.update(entity, own, { { u"phone"_s, u"0123"_s } }));
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(laptop.changesSince({})) > 0);
        QCOMPARE(fresh.bringBackHidden(), QStringList { u"Muster"_s });
        QCOMPARE(fresh.get(entity, own).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(fresh.get(u"student"_s, students.at(0)).value(u"deleted"_s).toInt(), 0);
        QVERIFY(fresh.get(u"student"_s, students.at(1)).value(u"deleted"_s).toInt() != 0);
    }

    void whatWasNeverSentGoesWithTheNewId()
    {
        // A number of an id that is left behind may be given out once more by an older file of it (OP-117)
        Database a;
        QVERIFY(a.open(file(u"never-sent.db"_s)));
        Store s(&a);
        const QString old = a.deviceId();
        QVERIFY(!s.create(u"student"_s, { { u"surname"_s, u"Gesendet"_s } }).isEmpty());
        QCOMPARE(s.changesOf(old, 0).size(), 1);
        QVERIFY(!s.create(u"student"_s, { { u"surname"_s, u"Eins"_s } }).isEmpty() && !s.create(u"student"_s, { { u"surname"_s, u"Zwei"_s } }).isEmpty());
        QVERIFY(a.resetDeviceId() && a.deviceId() != old);
        QCOMPARE(s.changesOf(old, 0).size(), 1);
        const QList<Change> moved = s.changesOf(a.deviceId(), 0);
        QCOMPARE(moved.size(), 2);
        QCOMPARE(moved.at(0).fields.value(u"surname"_s).toString(), u"Eins"_s);
        QCOMPARE(moved.at(1).fields.value(u"surname"_s).toString(), u"Zwei"_s);
        QVERIFY(!s.create(u"student"_s, { { u"surname"_s, u"Drei"_s } }).isEmpty());
        QCOMPARE(s.changesOf(a.deviceId(), moved.at(1).seq).size(), 1);
        // Data of an older Qupil did not note what was sent: all stays as it is
        QVERIFY(a.setMeta(u"sent"_s, QString()) && a.resetDeviceId());
        QVERIFY(s.changesOf(a.deviceId(), 0).isEmpty());
    }

    void theSameDeletionFromAnotherIdStaysOurs()
    {
        // The laptop deleted Lena, offline. A tablet is set up from the laptop's backup: what was never sent goes
        // out from there, too, under the tablet's id. The phone wrote something before it heard of the deletion.
        // The laptop still knows that it deleted her, and brings her back (fresh check of PR #34)
        const QString path = file(u"same-deletion-x.db"_s), copy = file(u"same-deletion-z.db"_s);
        QString lena;
        Database y;
        QVERIFY(y.open(file(u"same-deletion-y.db"_s)));
        Store phone(&y);
        {
            Database x;
            QVERIFY(x.open(path));
            Store laptop(&x);
            lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"phone"_s, u"0123"_s } });
            QVERIFY(phone.applyRemote(laptop.changesSince({})) > 0);
            QVERIFY(phone.update(u"student"_s, lena, { { u"phone"_s, u"0999"_s } }));
            QTest::qWait(5);
            QVERIFY(laptop.remove(u"student"_s, lena));
        }
        QVERIFY(QFile::copy(path, copy));
        Database x, z;
        QVERIFY(x.open(path) && z.open(copy) && z.resetDeviceId());
        QVERIFY(z.deviceId() > x.deviceId());   // at the same time the greater id would win
        Store laptop(&x), tablet(&z);
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(tablet.changesOf(z.deviceId(), 0)) >= 0);
        QVERIFY(laptop.bringBackHidden().isEmpty());
        QCOMPARE(laptop.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 1);
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(phone.changesOf(y.deviceId(), 0)) > 0);
        QCOMPARE(laptop.bringBackHidden(), QStringList { u"Muster"_s });
        QCOMPARE(laptop.get(u"student"_s, lena).value(u"phone"_s).toString(), u"0999"_s);
    }

    void aLaterDeletionElsewhereIsNotOurs()
    {
        // Our deletion came back under the tablet's id; then the phone brought Lena back and deleted her again.
        // That one is the phone's: what comes late now is brought back there, not here
        const QString path = file(u"later-deletion-x.db"_s), copy = file(u"later-deletion-z.db"_s);
        QString lena;
        Database y, w;
        QVERIFY(y.open(file(u"later-deletion-y.db"_s)) && w.open(file(u"later-deletion-w.db"_s)));
        Store phone(&y), old(&w);
        {
            Database x;
            QVERIFY(x.open(path));
            Store laptop(&x);
            lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"phone"_s, u"0123"_s } });
            const QList<Change> first = laptop.changesSince({});
            QVERIFY(phone.applyRemote(first) > 0 && old.applyRemote(first) > 0);
            QVERIFY(old.update(u"student"_s, lena, { { u"phone"_s, u"0999"_s } }));
            QTest::qWait(5);
            QVERIFY(laptop.remove(u"student"_s, lena));
        }
        QVERIFY(QFile::copy(path, copy));
        Database x, z;
        QVERIFY(x.open(path) && z.open(copy) && z.resetDeviceId());
        Store laptop(&x), tablet(&z);
        const QList<Change> again = tablet.changesOf(z.deviceId(), 0);
        QVERIFY(laptop.applyRemote(again) >= 0 && phone.applyRemote(again) > 0);
        QTest::qWait(5);
        QVERIFY(phone.update(u"student"_s, lena, { { u"deleted"_s, 0 } }));
        QTest::qWait(5);
        QVERIFY(phone.remove(u"student"_s, lena));
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(phone.changesOf(y.deviceId(), 0)) > 0);
        QVERIFY(laptop.bringBackHidden().isEmpty());
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(old.changesOf(w.deviceId(), 0)) > 0);
        QVERIFY(laptop.bringBackHidden().isEmpty());
        QCOMPARE(laptop.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 1);
    }

    void threeChangesOfOneTimeEndAlikeInAnyOrder()
    {
        // The same change under two ids and another one, all of one time: whatever comes first, every device
        // ends with the same value, that of the greatest id (fresh check of PR #34)
        const auto change = [](const QString &origin, const QString &phone) {
            return Change { origin, 1, qint64(1) << 40, u"student"_s, u"s1"_s, { { u"surname"_s, u"Muster"_s }, { u"phone"_s, phone }, { u"deleted"_s, 0 } } };
        };
        const QList<Change> all { change(u"a-laptop"_s, u"0123"_s), change(u"b-phone"_s, u"0999"_s), change(u"c-tablet"_s, u"0123"_s) };
        QList<int> order { 0, 1, 2 };
        int n = 0;
        do {
            Database db;
            QVERIFY(db.open(file(u"any-order-%1.db"_s.arg(n++))));
            Store store(&db);
            for (const int one : std::as_const(order))
                QVERIFY(store.applyRemote({ all.at(one) }) >= 0);
            QCOMPARE(store.get(u"student"_s, u"s1"_s).value(u"phone"_s).toString(), u"0123"_s);
        } while (std::next_permutation(order.begin(), order.end()));
        QCOMPARE(n, 6);
    }

    void aBackupIsNotTakenOverHalfway_data()
    {
        QTest::addColumn<QString>("key");
        QTest::newRow("no id of its own") << u"device_id"_s;
        QTest::newRow("not asked before joining") << u"ask_before_joining"_s;
    }

    void aBackupIsNotTakenOverHalfway()
    {
        // What keeps an older state apart from the devices that went on must be written, or there is no take-over
        QFETCH(QString, key);
        const QString backup = file(u"halfway-%1.db"_s.arg(key)), work = file(u"halfway-work-%1"_s.arg(key));
        {
            Database db;
            QVERIFY(db.open(backup));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"CREATE TRIGGER halfway BEFORE INSERT ON meta WHEN NEW.key = '%1' BEGIN SELECT RAISE(ABORT, 'no'); END"_s.arg(key)));
        }
        QVERIFY(QDir().mkpath(work));
        const TakeOver::Outcome o = TakeOver::run(backup, work, QString());
        QVERIFY(!o.ok);
        QVERIFY(!o.error.isEmpty());
    }

    void dataWithoutAnIdAreNotOpened()
    {
        // An id that cannot be noted: no open data that refuse every save
        const QString path = file(u"no-id.db"_s);
        {
            Database db;
            QVERIFY(db.open(path) && db.setMeta(u"device_id"_s, QString()));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"CREATE TRIGGER no_id BEFORE UPDATE ON meta WHEN NEW.key = 'device_id' BEGIN SELECT RAISE(ABORT, 'no'); END"_s));
        }
        Database db;
        QString error;
        QVERIFY(!db.open(path, &error));
        QVERIFY(!error.isEmpty() && !db.isOpen());
    }

    void aValueNeverKnownToTheDeleterBringsTheStudentBack()
    {
        // Written here before the deletion and not synced, so the one who deleted him never saw it. Corrected
        // later and set back: that it was the same at the time of the deletion says nothing
        QTemporaryDir dir;
        Database a, b;
        QVERIFY(a.open(dir.filePath(u"mac.db"_s)) && b.open(dir.filePath(u"ipad.db"_s)));
        Store mac(&a), ipad(&b);
        const QString lena = mac.create(u"student"_s, { { u"forename"_s, u"Lena"_s }, { u"phone"_s, u"0123"_s } });
        QVERIFY(ipad.applyRemote(mac.changesSince({})) > 0);
        QVERIFY(ipad.update(u"student"_s, lena, { { u"phone"_s, u"0999"_s } }));
        QTest::qWait(5);
        QVERIFY(mac.remove(u"student"_s, lena));
        QTest::qWait(5);
        QVERIFY(ipad.update(u"student"_s, lena, { { u"phone"_s, u"0888"_s } }) && ipad.update(u"student"_s, lena, { { u"phone"_s, u"0999"_s } }));
        ipad.beginSync();
        QVERIFY(ipad.applyRemote(mac.changesSince({})) > 0);
        QVERIFY(!ipad.bringBackHidden().isEmpty());
        QCOMPARE(ipad.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(ipad.get(u"student"_s, lena).value(u"phone"_s).toString(), u"0999"_s);
    }

    void whatNoArchiveShowsBringsNobodyBack_data()
    {
        QTest::addColumn<bool>("rented");
        QTest::addColumn<QVariantMap>("fields");
        QTest::addColumn<QVariantMap>("then");
        QTest::addColumn<bool>("back");
        const QVariantMap none;
        QTest::newRow("the telephone number") << false << QVariantMap { { u"phone"_s, u"0999"_s } } << none << true;
        QTest::newRow("the telephone number taken out") << false << QVariantMap { { u"phone"_s, QString() } } << none << false;
        QTest::newRow("how often they perform") << false << QVariantMap { { u"recital_interval"_s, 6 } } << none << false;
        QTest::newRow("an instrument that is not rented") << false << QVariantMap { { u"rental_desc"_s, u"Viertelgeige"_s } } << none << false;
        // A rented one is written as a whole: in doubt the student comes back (known limit, OP-127)
        QTest::newRow("what is rented taken out") << true << QVariantMap { { u"rental_desc"_s, QString() } } << none << true;
        QTest::newRow("since when it is rented taken out") << true << QVariantMap { { u"rental_since"_s, QString() } } << none << true;
        QTest::newRow("another rented instrument") << true << QVariantMap { { u"rental_desc"_s, u"Halbe Geige"_s } } << none << true;
        QTest::newRow("given back") << true << QVariantMap { { u"rental"_s, 0 } } << none << false;
        QTest::newRow("given back and rented once more") << true << QVariantMap { { u"rental"_s, 0 } } << QVariantMap { { u"rental"_s, 1 } } << true;
        // Changed and changed back: what the other one knew when it deleted them cannot be told here
        QTest::newRow("the telephone number there and back") << false << QVariantMap { { u"phone"_s, u"0999"_s } } << QVariantMap { { u"phone"_s, u"0123"_s } } << true;
        QTest::newRow("the telephone number twice") << false << QVariantMap { { u"phone"_s, u"0999"_s } } << QVariantMap { { u"phone"_s, u"0888"_s } } << true;
        QTest::newRow("the telephone number taken out and another") << false << QVariantMap { { u"phone"_s, QString() } } << QVariantMap { { u"phone"_s, u"0888"_s } } << true;
    }
    void whatNoArchiveShowsBringsNobodyBack()
    {
        // The laptop deleted Lena, the iPad changes something of her afterwards, offline. On the iPad she is back
        // only for what her archive would show, as on the laptop (review round 10 of PR #33)
        QFETCH(bool, rented);
        QFETCH(QVariantMap, fields);
        QFETCH(QVariantMap, then);
        QFETCH(bool, back);
        const QString name = u"shows-%1-%2.db"_s.arg(QString::fromLatin1(QTest::currentDataTag()).simplified().replace(u' ', u'-'));
        Database a, b;
        QVERIFY(a.open(file(name.arg(u"a"_s))) && b.open(file(name.arg(u"b"_s))));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"phone"_s, u"0123"_s } });
        QVERIFY(!rented || laptop.update(u"student"_s, lena, { { u"rental"_s, 1 }, { u"rental_desc"_s, u"Viertelgeige"_s }, { u"rental_since"_s, u"2026-09-01"_s } }));
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(laptop.remove(u"student"_s, lena));
        QTest::qWait(5);
        QVERIFY(ipad.update(u"student"_s, lena, fields) && (then.isEmpty() || ipad.update(u"student"_s, lena, then)));
        ipad.beginSync();
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QCOMPARE(ipad.bringBackHidden(), back ? QStringList { u"Muster"_s } : QStringList());
        QCOMPARE(ipad.get(u"student"_s, lena).value(u"deleted"_s).toInt() == 0, back);
    }

    void aSaveTheFirstSyncWaitsForIsNotHistory()
    {
        // The first sync broke off and goes on, on its own connection, just while a note is being saved: it waits
        // for the save and must see what was written by then (review round 9 of PR #33)
        Database a, c;
        QVERIFY(a.open(file(u"waits-a.db"_s)) && c.open(file(u"waits-c.db"_s)));
        Store laptop(&a), fresh(&c);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        const QString hers = laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, lena } });
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(laptop.changesSince({})) > 0);   // here it breaks off
        QVERIFY(laptop.remove(u"membership"_s, hers) && laptop.remove(u"student"_s, lena));
        const QList<Change> rest = laptop.changesSince({});
        QSemaphore opened, saving;
        QStringList back;
        bool applied = false;
        const std::unique_ptr<QThread> sync(QThread::create([&] {
            Database own;
            const bool ok = own.open(file(u"waits-c.db"_s));
            Store store(&own);
            opened.release();
            saving.acquire();
            store.beginSync();
            applied = ok && store.applyRemote(rest) > 0;
            back = store.bringBackHidden();
        }));
        sync->start();
        opened.acquire();
        fresh.beginBatch();
        const QString note = fresh.create(u"note"_s, { { u"membership_id"_s, hers }, { u"content"_s, u"Gavotte"_s } });
        saving.release();
        QTest::qWait(300);   // the sync has asked and waits for the lock
        QVERIFY(fresh.endBatch(true) && !note.isEmpty());
        QVERIFY(sync->wait(20000));
        QVERIFY(applied);
        QCOMPARE(back, QStringList { u"Muster"_s });
        QCOMPARE(fresh.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 0);
    }

    void aLoadedBackupKnowsWhatWasDeletedHere()
    {
        // The laptop deleted Lena, then its backup is loaded: it is a new device for the others. The note
        // that was changed on the iPad before is not in her archive: she is back all the same
        Database a, b;
        QVERIFY(a.open(file(u"loaded-a.db"_s)) && b.open(file(u"loaded-b.db"_s)));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        const QString hers = laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, lena } });
        const QString note = laptop.create(u"note"_s, { { u"membership_id"_s, hers }, { u"content"_s, u"Tonleiter"_s } });
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(ipad.update(u"note"_s, note, { { u"content"_s, u"Tonleiter in Terzen"_s } }));
        QVERIFY(laptop.remove(u"note"_s, note) && laptop.remove(u"membership"_s, hers) && laptop.remove(u"student"_s, lena));
        QVERIFY(a.resetDeviceId() && a.resetDeviceId());   // loaded twice
        laptop.beginSync();
        QVERIFY(laptop.applyRemote(ipad.changesSince({})) > 0);
        QCOMPARE(laptop.bringBackHidden(), QStringList { u"Muster"_s });
        QCOMPARE(laptop.get(u"note"_s, note).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(laptop.get(u"note"_s, note).value(u"content"_s).toString(), u"Tonleiter in Terzen"_s);
    }

    void aBackupIsNotAskedForWhatCameAfterIt_data()
    {
        QTest::addColumn<bool>("laptopFirst");
        QTest::newRow("the deletion comes first") << true;
        QTest::newRow("the change comes first") << false;
    }
    void aBackupIsNotAskedForWhatCameAfterIt()
    {
        // A backup of the laptop. Then the iPad changes a note, the laptop knows of it and deletes Lena and the
        // recital: nothing is unknown. The backup is loaded on another device: both stay deleted, in whichever
        // order the changes come (check before review round 9)
        QFETCH(bool, laptopFirst);
        const QString name = laptopFirst ? u"after-1-%1.db"_s : u"after-2-%1.db"_s;
        Database a, b, c;
        QVERIFY(a.open(file(name.arg(u"a"_s))) && b.open(file(name.arg(u"b"_s))));
        Store laptop(&a), ipad(&b);
        const QString lena = laptop.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        const QString hers = laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, lena } });
        const QString note = laptop.create(u"note"_s, { { u"membership_id"_s, hers }, { u"content"_s, u"Tonleiter"_s } });
        const QString recital = laptop.create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(a.verifiedBackupTo(file(name.arg(u"c"_s))));
        QTest::qWait(5);
        QVERIFY(ipad.update(u"note"_s, note, { { u"content"_s, u"Tonleiter in Terzen"_s } }) && ipad.update(u"event"_s, recital, { { u"location"_s, u"Saal"_s } }));
        const QList<Change> changes = ipad.changesSince(laptop.versionVector());
        QVERIFY(laptop.applyRemote(changes) > 0);
        QVERIFY(laptop.remove(u"note"_s, note) && laptop.remove(u"membership"_s, hers) && laptop.remove(u"student"_s, lena) && laptop.removeWhole(u"event"_s, recital));
        QVERIFY(c.open(file(name.arg(u"c"_s))) && c.resetDeviceId());
        Store loaded(&c);
        loaded.beginSync();
        QList<Change> own;
        for (const Change &one : laptop.changesSince(loaded.versionVector()))
            if (one.origin == a.deviceId())
                own << one;
        QVERIFY(loaded.applyRemote(laptopFirst ? own : changes) > 0 && loaded.applyRemote(laptopFirst ? changes : own) >= 0);
        QVERIFY(loaded.bringBackHidden().isEmpty());
        QVERIFY(loaded.get(u"student"_s, lena).value(u"deleted"_s).toInt() != 0 && loaded.get(u"event"_s, recital).value(u"deleted"_s).toInt() != 0);
    }

    void onlyWhatIsHiddenNowComesBack()
    {
        // An interrupted sync looks again at its next end; a new device takes the past as it is; a
        // lesson that was only taken out (the student stays) comes back without a message
        MemoryFolder cloud;
        Database a, b, c;
        QVERIFY(a.open(file(u"now-a.db"_s)) && b.open(file(u"now-b.db"_s)) && c.open(file(u"now-c.db"_s)));
        Store laptop(&a), ipad(&b), fresh(&c);
        const auto student = [&laptop](const QString &name) { return laptop.create(u"student"_s, { { u"surname"_s, name } }); };
        const QString lena = student(u"Muster"_s), mika = student(u"Beispiel"_s);
        const auto join = [&laptop](const QString &s) { return laptop.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, s } }); };
        const QString lenas = join(lena), mikas = join(mika);
        ipad.beginSync();
        QVERIFY(ipad.applyRemote(laptop.changesSince({})) > 0);
        QVERIFY(ipad.bringBackHidden().isEmpty());
        const QString one = ipad.create(u"note"_s, { { u"membership_id"_s, lenas }, { u"content"_s, u"Bourrée"_s } });
        const QString two = ipad.create(u"note"_s, { { u"membership_id"_s, mikas }, { u"content"_s, u"Gavotte"_s } });
        QVERIFY(laptop.remove(u"membership"_s, lenas) && laptop.remove(u"student"_s, lena) && laptop.remove(u"membership"_s, mikas));
        const QList<Change> deletions = laptop.changesSince({});

        // A new device that gets both at once, and in two parts: nothing comes back
        fresh.beginSync();
        QVERIFY(fresh.applyRemote(deletions) > 0);
        fresh.beginSync();   // interrupted, once more
        QVERIFY(fresh.applyRemote(ipad.changesSince({})) >= 0);
        QVERIFY(fresh.bringBackHidden().isEmpty());
        QCOMPARE(fresh.get(u"student"_s, lena).value(u"deleted"_s).toInt(), 1);

        // On the iPad the connection breaks after the changes; the next sync brings nothing new
        ipad.beginSync();
        QVERIFY(ipad.applyRemote(deletions) > 0);
        {
            Store again(&b);
            again.beginSync();
            QCOMPARE(again.applyRemote(deletions), 0);
            QCOMPARE(again.bringBackHidden(), QStringList { u"Muster"_s });   // Mika was never gone
            QVERIFY(again.bringBackHidden().isEmpty());
        }
        for (const QString &m : { lenas, mikas })
            QCOMPARE(ipad.get(u"membership"_s, m).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(ipad.get(u"note"_s, one).value(u"deleted"_s).toInt() + ipad.get(u"note"_s, two).value(u"deleted"_s).toInt(), 0);
    }

    void cloudFaultsDeleteNothing()
    {
        // S5: missing, broken, foreign or newer files in the Nextcloud folder never delete or
        // replace local data. Each fault is tried on a device with data; its data afterwards is
        // exactly what it was (same inventory: rows, dates, hashes)
        MemoryFolder cloud;
        Database a, b;
        QVERIFY(a.open(file(u"s5-a.db"_s)) && b.open(file(u"s5-b.db"_s)));
        Store sa(&a), sb(&b);
        const QString lena = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        FolderSync fa(&sa, &cloud);
        FolderSync::Status status;
        const QByteArray key = fa.unlock(u"Bratsche 4/4"_s, &status);
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        FolderSync fb(&sb, &cloud);
        QCOMPARE(fb.unlock(u"Bratsche 4/4"_s, &status), key);
        QCOMPARE(fb.run(key, u"iPad"_s, nullptr), FolderSync::Status::Ok);
        QVERIFY(sb.update(u"student"_s, lena, { { u"phone"_s, u"0123"_s } }));
        QVERIFY(!sb.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s } }).isEmpty());
        const QMap<QString, QByteArray> healthy = cloud.files;

        const auto unchanged = [&](const char *fault, const std::function<void()> &breakIt) {
            cloud.files = healthy;
            cloud.offline = false;
            breakIt();
            const Inventory before = Inventory::of(b.connection());
            fb.run(key, u"iPad"_s, nullptr);   // whatever it reports
            const Inventory after = Inventory::of(b.connection());
            for (const QString &table : { u"student"_s, u"note"_s, u"membership"_s, u"piece"_s })
                QVERIFY2(before.rows.value(table) == after.rows.value(table) && before.checksums.value(table) == after.checksums.value(table),
                         qPrintable(QString::fromLatin1(fault) + u": "_s + table));
            QCOMPARE(sb.get(u"student"_s, lena).value(u"phone"_s).toString(), u"0123"_s);
        };
        // A batch file of the other device is garbage, read by a device that has not seen it yet
        {
            cloud.files = healthy;
            for (auto it = cloud.files.begin(); it != cloud.files.end(); ++it)
                if (it.key().contains(u"/changes/"_s + a.deviceId()))
                    it.value() = "not encrypted, not a batch";
            Database d;
            QVERIFY(d.open(file(u"s5-d.db"_s)));
            Store sd(&d);
            const QString own = sd.create(u"student"_s, { { u"surname"_s, u"Eigen"_s } });
            FolderSync fd(&sd, &cloud);
            FolderSync::Status st;
            QCOMPARE(fd.unlock(u"Bratsche 4/4"_s, &st), key);
            const Inventory before = Inventory::of(d.connection());
            QVERIFY(fd.run(key, u"Neues Gerät"_s, nullptr) != FolderSync::Status::Ok);   // reported, not ignored
            const Inventory after = Inventory::of(d.connection());
            QCOMPARE(after.checksums.value(u"student"_s), before.checksums.value(u"student"_s));
            QCOMPARE(sd.get(u"student"_s, own).value(u"surname"_s).toString(), u"Eigen"_s);
        }
        // The folder was emptied (key.json and everything gone)
        unchanged("folder emptied", [&] { cloud.files.clear(); });
        // key.json of another password (someone started over)
        unchanged("other password", [&] {
            MemoryFolder other;
            Database c;
            QVERIFY(c.open(file(u"s5-c.db"_s)));
            Store sc(&c);
            FolderSync fc(&sc, &other);
            FolderSync::Status st;
            const QByteArray otherKey = fc.unlock(u"ganz anders"_s, &st);
            QCOMPARE(fc.run(otherKey, u"Neu"_s, nullptr), FolderSync::Status::Ok);
            cloud.files.insert(u"Qupil/key.json"_s, other.files.value(u"Qupil/key.json"_s));
        });
        // A device file says: newer Qupil, newer data format
        unchanged("newer device", [&] {
            for (auto it = cloud.files.begin(); it != cloud.files.end(); ++it)
                if (it.key().contains(u"/devices/"_s + a.deviceId()))
                    it.value() = QByteArray(it.value().size(), '\x7f');
        });
        // The server cannot be reached
        unchanged("offline", [&] { cloud.offline = true; });
        cloud.offline = false;
    }

    static int studentsIn(const QString &path, const QString &surname)
    {
        Database db;
        if (!db.open(path))
            return -1;
        QSqlQuery q(db.connection());
        q.prepare(u"SELECT COUNT(*) FROM student WHERE surname = ? AND deleted = 0"_s);
        q.addBindValue(surname);
        return q.exec() && q.next() ? q.value(0).toInt() : -1;
    }

    void replacingLoadsTheFolderFirst()
    {
        // Review round 15: replacing a device's data by the folder's first loads the whole
        // folder into a new database; only a complete load with data may take their place
        MemoryFolder cloud;
        Database a;
        QVERIFY(a.open(file(u"fs-load-a.db"_s)));
        a.clock().setWallClock(&TestCore::fakeWall);
        Store sa(&a);
        sa.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s }, { u"forename"_s, u"Mia"_s } });
        FolderSync fa(&sa, &cloud);
        FolderSync::Status status;
        const QByteArray key = fa.unlock(u"Geige 3/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        const QString loaded = file(u"work/from-folder.db"_s);
        auto load = [&](const QByteArray &k) { return FolderSync::loadInto(loaded, &cloud, k, u"Neu"_s, u"2.0.0 (test)"_s); };

        // Set up, nothing in it yet: no data, nothing left behind, nothing written
        const QStringList setUpFiles = cloud.files.keys();
        const QSet<QString> setUpFolders = cloud.folders;
        FolderSync::Loaded r = load(key);
        QCOMPARE(cloud.files.keys(), setUpFiles);
        QCOMPARE(cloud.folders, setUpFolders);
        QCOMPARE(r.status, FolderSync::Status::Ok);
        QCOMPARE(r.applied, 0);
        QVERIFY(!r.complete());
        QVERIFY(!QFileInfo::exists(loaded));
        // An upload that broke off: a device folder without a batch
        cloud.folders.insert(u"Qupil/changes/abgebrochen"_s);
        cloud.files.insert(u"Qupil/changes/abgebrochen/notiz.txt"_s, "kein Stapel");
        QVERIFY(!load(key).complete());
        QVERIFY(!QFileInfo::exists(loaded));
        // A batch that opens but holds no changes
        const QString emptyBatch = u"leer/000000000001-000000000001.bin"_s;
        cloud.folders.insert(u"Qupil/changes/leer"_s);
        cloud.files.insert(u"Qupil/changes/"_s + emptyBatch, Crypto::seal(key, SyncFormat::encode({}), emptyBatch.toUtf8()));
        QVERIFY(!load(key).complete());
        QVERIFY(!QFileInfo::exists(loaded));
        cloud.files.remove(u"Qupil/changes/"_s + emptyBatch);
        cloud.folders.remove(u"Qupil/changes/leer"_s);

        // Only the default lists of a device that set up the folder first (pre-check round 16):
        // no students, lessons or appointments – replacing a full device by it would empty it
        {
            MemoryFolder fresh;
            Database d;
            QVERIFY(d.open(file(u"fs-load-defaults.db"_s)));
            d.clock().setWallClock(&TestCore::fakeWall);
            Store sd(&d);
            sd.create(u"instrument"_s, { { u"name"_s, u"Geige"_s }, { u"position"_s, 0 } });
            FolderSync fd(&sd, &fresh);
            const QByteArray k = fd.unlock(u"Bratsche 4/4"_s, &status);
            QCOMPARE(fd.run(k, u"iPad"_s, nullptr), FolderSync::Status::Ok);
            const FolderSync::Loaded onlyDefaults = FolderSync::loadInto(loaded, &fresh, k, u"Neu"_s, u"2.0.0 (test)"_s);
            QCOMPARE(onlyDefaults.status, FolderSync::Status::Ok);
            QVERIFY(onlyDefaults.applied > 0);
            QVERIFY(!onlyDefaults.complete());
            QVERIFY(!QFileInfo::exists(loaded));
        }

        // The device's data in the folder: loaded completely, exactly what will replace
        QCOMPARE(fa.run(key, u"Laptop"_s, nullptr), FolderSync::Status::Ok);
        // Loading only reads: no changes and no device file of its own in the folder (also
        // when nothing is swapped in afterwards – the sync after the swap writes them)
        const QStringList filesBefore = cloud.files.keys();
        const QSet<QString> foldersBefore = cloud.folders;
        // What an earlier attempt left behind is never part of the load
        {
            QDir().mkpath(QFileInfo(loaded).path());
            Database old;
            QVERIFY(old.open(loaded));
            Store so(&old);
            so.create(u"student"_s, { { u"surname"_s, u"Übrig"_s }, { u"forename"_s, u"Alt"_s } });
        }
        r = load(key);
        QVERIFY(r.complete());
        QCOMPARE(studentsIn(loaded, u"Übrig"_s), 0);
        QCOMPARE(cloud.files.keys(), filesBefore);
        QCOMPARE(cloud.folders, foldersBefore);
        QCOMPARE(studentsIn(loaded, u"Beispiel"_s), 1);
        QFile::remove(loaded);

        // A later batch that is broken, or from a newer Qupil: nothing is kept
        const QString origin = a.deviceId();
        const QString broken = origin + u"/999999999990-999999999999.bin"_s;
        cloud.files.insert(u"Qupil/changes/"_s + broken, "kaputt");
        r = load(key);
        QVERIFY(!r.complete());
        QVERIFY(!QFileInfo::exists(loaded));
        cloud.files.insert(u"Qupil/changes/"_s + broken, Crypto::seal(key, SyncFormat::encodeV3({}), broken.toUtf8()));
        r = load(key);
        QCOMPARE(r.status, FolderSync::Status::Outdated);
        QVERIFY(!QFileInfo::exists(loaded));
        cloud.files.remove(u"Qupil/changes/"_s + broken);

        // Another password meanwhile (another device started over): nothing is kept
        QVERIFY(!load(QByteArray(key.size(), 'x')).complete());
        QVERIFY(!QFileInfo::exists(loaded));
        // The server cannot be reached
        cloud.offline = true;
        QVERIFY(!load(key).complete());
        QVERIFY(!QFileInfo::exists(loaded));
        cloud.offline = false;
        // Started over: empty again
        const QByteArray newKey = fa.startOver(u"Geige 4/4"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        QVERIFY(!load(newKey).complete());
        QVERIFY(!QFileInfo::exists(loaded));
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

        // The folder was deleted on the server: B needs the password again
        for (const QString &f : cloud.files.keys())
            if (f.startsWith(u"Qupil/"_s))
                cloud.files.remove(f);
        QCOMPARE(fb.run(keyB2, u"iPad"_s, nullptr), FolderSync::Status::NoPassword);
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

        // Deleted on the laptop while the iPad had a note of hers: she is there again on both (OP-103)
        {
            Database db;
            QVERIFY(db.open(file(u"w-ipad.db"_s)));
            Store s(&db);
            const QString m = s.create(u"membership"_s, { { u"student_id"_s, laptopLena } });
            QVERIFY(!s.create(u"note"_s, { { u"membership_id"_s, m }, { u"content"_s, u"Bourrée"_s } }).isEmpty());
        }
        QVERIFY(laptopStore.remove(u"student"_s, laptopLena));
        served = run(u"w-ipad.db"_s, ipad, paired, [&](FrameChannel *ch) {
            stats = {};
            clientStatus = sync(ch, &laptopStore, laptop, seenByLaptop, &stats);
        });
        QCOMPARE(clientStatus, Status::Ok);
        QCOMPARE(served.stats.broughtBack, QStringList { u"Lena Muster"_s });
        QCOMPARE(laptopStore.get(u"student"_s, laptopLena).value(u"deleted"_s).toInt(), 0);
        QVERIFY(stats.broughtBack.isEmpty());   // it was told where it happened, once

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

        // Replacing the data here by the iPad's (pre-check round 16): first loaded completely
        // into a new database, which then is exactly what replaces them
        const QString loaded = file(u"work/from-peer.db"_s);
        Loaded fromIpad;
        run(u"w-ipad.db"_s, ipad, paired, [&](FrameChannel *ch) {
            fromIpad = loadInto(loaded, ch, laptop, seenByLaptop);
        });
        QVERIFY(fromIpad.complete());
        {
            Database db;
            QVERIFY(db.open(loaded));
            Store s(&db);
            QCOMPARE(s.select(u"lesson"_s).size(), 1);
        }
        QFile::remove(loaded);
        // Refused by the iPad (paused there): nothing kept
        run(u"w-ipad.db"_s, ipad, paused, [&](FrameChannel *ch) {
            fromIpad = loadInto(loaded, ch, laptop, seenByLaptop);
        });
        QCOMPARE(fromIpad.status, Status::Refused);
        QVERIFY(!fromIpad.complete());
        QVERIFY(!QFileInfo::exists(loaded));
        // A device with only the default lists: no data, nothing kept
        {
            Database db;
            QVERIFY(db.open(file(u"w-fresh.db"_s)));
            Store s(&db);
            s.create(u"instrument"_s, { { u"name"_s, u"Geige"_s }, { u"position"_s, 0 } });
        }
        run(u"w-fresh.db"_s, ipad, paired, [&](FrameChannel *ch) {
            fromIpad = loadInto(loaded, ch, laptop, seenByLaptop);
        });
        QCOMPARE(fromIpad.status, Status::Ok);
        QVERIFY(fromIpad.applied > 0);
        QVERIFY(!fromIpad.complete());
        QVERIFY(!QFileInfo::exists(loaded));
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
        QVERIFY(!v8.contains(u"schema INTEGER NOT NULL DEFAULT -1"_s));

        const QString v9 = Schema::createStatements(9).join(u'\n');
        QVERIFY(v9.contains(u"internal_content TEXT NOT NULL DEFAULT ''"_s));
        QVERIFY(v9.contains(u"format_version INTEGER NOT NULL DEFAULT 0"_s));
        QVERIFY(v9.contains(u"schema INTEGER NOT NULL DEFAULT -1"_s));
        // The archive fields are normal fields of schema 9 (roadmap phase 2)
        QVERIFY(!Schema::entity(u"student_archive"_s)->hasField(u"internal_content"_s, 8));
        QVERIFY(!Schema::entity(u"student_archive"_s)->hasField(u"format_version"_s, 8));
        QVERIFY(Schema::entity(u"student_archive"_s)->hasField(u"internal_content"_s, 9));
        QVERIFY(Schema::entity(u"student_archive"_s)->hasField(u"format_version"_s, 9));
        // The task model exists only in schema 9 (the isolated test-mode database): its tables
        // and its fields on existing tables (docs/tasks-model.md)
        for (const QString &table : kPracticeTables) {
            QVERIFY2(!v8.contains(u"CREATE TABLE %1 "_s.arg(table)), qPrintable(table));
            QVERIFY2(v9.contains(u"CREATE TABLE %1 "_s.arg(table)), qPrintable(table));
            QVERIFY(!Schema::entity(table, 8));
            QVERIFY(Schema::entity(table, 9));
        }
        // The student's practice days and the switch for them (decision 24.12.2026)
        const EntityDef *coupling8 = Schema::entity(u"coupling"_s, 8);
        const EntityDef *coupling9 = Schema::entity(u"coupling"_s, 9);
        for (const QString &field : { u"allow_days"_s, u"practice_days"_s }) {
            QVERIFY2(!v8.contains(field) && v9.contains(field), qPrintable(field));
            QVERIFY(!coupling8->hasField(field, 8));
            QVERIFY(coupling9->hasField(field, 9));
        }
        QVERIFY(v9.contains(u"allow_days INTEGER NOT NULL DEFAULT 1"_s));
        QVERIFY(!v8.contains(u"card_id TEXT"_s));
        QVERIFY(!v8.contains(u"visibility INTEGER"_s));
        QVERIFY(v9.contains(u"card_id TEXT NOT NULL DEFAULT ''"_s));
        QVERIFY(v9.contains(u"visibility INTEGER NOT NULL DEFAULT 0"_s));
        QVERIFY(!Schema::entity(u"membership"_s, 8)->hasField(u"card_id"_s, 8));
        QVERIFY(!Schema::entity(u"note"_s, 8)->hasField(u"visibility"_s, 8));
        QVERIFY(!Schema::entity(u"practice_lesson"_s, 9));   // the prototype's table is gone

        Database db;
        QVERIFY(db.open(file(u"v8-new.db"_s)));
        QCOMPARE(db.schemaVersion(), 8);
        QVERIFY(!hasColumn(db, u"student_archive"_s, u"internal_content"_s));
        QVERIFY(!hasColumn(db, u"student_archive"_s, u"format_version"_s));
        QVERIFY(!hasColumn(db, u"change_log"_s, u"schema"_s));
        const QStringList tables = db.connection().tables();
        for (const QString &table : kPracticeTables)
            QVERIFY2(!tables.contains(table), qPrintable(table));
        QVERIFY(!hasColumn(db, u"membership"_s, u"card_id"_s));
        QVERIFY(!hasColumn(db, u"note"_s, u"visibility"_s));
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
        QVERIFY(hasColumn(db, u"change_log"_s, u"schema"_s));
        for (const QString &table : kPracticeTables)
            QVERIFY2(db.connection().tables().contains(table), qPrintable(table));
        QVERIFY(hasColumn(db, u"membership"_s, u"card_id"_s));
        QVERIFY(hasColumn(db, u"note"_s, u"visibility"_s));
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

    void wrongDefinitionsInNewV9TablesAreRejected()
    {
        // Review (SubQ Savant): the new tables of schema 9 are checked as exactly as the new
        // fields of existing tables (type, default, NOT NULL), not only by column name
        const QStringList wrong { u"public_state INTEGER NOT NULL DEFAULT 0"_s, u"public_state TEXT NOT NULL DEFAULT 'x'"_s,
                                  u"public_state TEXT DEFAULT ''"_s };
        // Fix round (both reviewers): id and deleted are checked exactly as well
        const QList<QPair<QString, QString>> structural { { u"deleted INTEGER NOT NULL DEFAULT 0"_s, u"deleted INTEGER NOT NULL DEFAULT 1"_s },
                                                          { u"id TEXT PRIMARY KEY NOT NULL"_s, u"id INTEGER PRIMARY KEY NOT NULL"_s } };
        for (int i = 0; i < structural.size(); ++i) {
            const QString path = file(u"v9-wrong-structure-%1.db"_s.arg(i));
            {
                Database db;
                QString error;
                QVERIFY2(DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(error));
                QSqlQuery q(db.connection());
                QVERIFY(q.exec(u"SELECT sql FROM sqlite_master WHERE type = 'table' AND name = 'lesson_close'"_s) && q.next());
                QString create = q.value(0).toString();
                QVERIFY(create.contains(structural.at(i).first));
                create.replace(structural.at(i).first, structural.at(i).second);
                q.finish();
                QVERIFY(q.exec(u"DROP TABLE lesson_close"_s));
                QVERIFY(q.exec(create));
            }
            Database db;
            QString error;
            QVERIFY2(!DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(u"structure %1"_s.arg(i)));
        }
        for (int i = 0; i < wrong.size(); ++i) {
            const QString path = file(u"v9-wrong-table-%1.db"_s.arg(i));
            {
                Database db;
                QString error;
                QVERIFY2(DatabaseTestAccess::openV9(db, path, true, &error), qPrintable(error));
                QSqlQuery q(db.connection());
                QVERIFY(q.exec(u"SELECT sql FROM sqlite_master WHERE type = 'table' AND name = 'lesson_close'"_s) && q.next());
                QString create = q.value(0).toString();
                QVERIFY(create.contains(u"public_state TEXT NOT NULL DEFAULT ''"_s));
                create.replace(u"public_state TEXT NOT NULL DEFAULT ''"_s, wrong.at(i));
                q.finish();
                QVERIFY(q.exec(u"DROP TABLE lesson_close"_s));
                QVERIFY(q.exec(create));
            }
            Database db;
            QString error;
            QVERIFY(!DatabaseTestAccess::openV9(db, path, true, &error));
            QVERIFY(error.contains(u"lesson_close.public_state"_s));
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

    void v9CompactionIsRejected()
    {
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(db, file(u"v9-compact.db"_s), true, &error), qPrintable(error));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        const QStringList before = changeLogSnapshot(db);

        QVERIFY(!db.compactChangeLog(&error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(changeLogSnapshot(db), before);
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

    void contradictoryV8WithAnyV9FieldIsRejected()
    {
        // A schema-8 database that already has a field of schema 9 (the task model, the archive)
        // contradicts its version: it is never opened, migrated or changed
        for (const auto &[table, column] : { std::pair { u"membership"_s, u"card_id TEXT NOT NULL DEFAULT ''"_s },
                                             std::pair { u"note"_s, u"visibility INTEGER NOT NULL DEFAULT 0"_s },
                                             std::pair { u"student_archive"_s, u"internal_content TEXT NOT NULL DEFAULT ''"_s },
                                             std::pair { u"student_archive"_s, u"format_version INTEGER NOT NULL DEFAULT 0"_s } }) {
            const QString path = file(u"v8-with-%1.db"_s.arg(column.section(u' ', 0, 0)));
            {
                Database db;
                QVERIFY(db.open(path));
                QSqlQuery q(db.connection());
                QVERIFY(q.exec(u"PRAGMA journal_mode = DELETE"_s));
                QVERIFY(q.exec(u"ALTER TABLE %1 ADD COLUMN %2"_s.arg(table, column)));
            }
            const QByteArray before = contents(path);
            Database db;
            QString error;
            QVERIFY2(!db.open(path, &error), qPrintable(column));
            QVERIFY(!error.isEmpty());
            QCOMPARE(contents(path), before);
        }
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

    void compactionKeepsASchemaChangeOut()
    {
        // A change to schema 9 from another connection in the middle of the compaction: it has to
        // wait until the compaction is through, and then finds a whole log. After it nothing is
        // compacted any more
        const QString path = file(u"v8-compact-race.db"_s);
        Database db;
        QVERIFY(db.open(path));
        Store store(&db);
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
        QVERIFY(!store.create(u"student"_s, { { u"surname"_s, u"Beispiel"_s } }).isEmpty());
        const QStringList changesBefore = changeLogSnapshot(db);
        QVERIFY(!changesBefore.isEmpty());

        const auto toSchema9 = [&](QString *why) {
            const QString connection = u"qupil-race-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
            bool ok = false;
            {
                QSqlDatabase other = QSqlDatabase::addDatabase(u"QSQLITE"_s, connection);
                other.setDatabaseName(path);
                if (other.open()) {
                    QSqlQuery q(other);
                    ok = q.exec(u"PRAGMA busy_timeout = 100"_s)
                         && q.exec(u"ALTER TABLE change_log ADD COLUMN schema INTEGER NOT NULL DEFAULT -1"_s)
                         && q.exec(u"UPDATE change_log SET schema = seq + 3"_s)
                         && q.exec(u"UPDATE meta SET value = '9' WHERE key = 'schema_version'"_s);
                    *why = q.lastError().text();
                    other.close();
                }
            }
            QSqlDatabase::removeDatabase(connection);
            return ok;
        };
        QString why, error;
        bool cameIn = true;
        DatabaseTestAccess::setCompactCheckHook(db, [&]() {
            cameIn = toSchema9(&why);
            return true;
        });
        const bool compacted = db.compactChangeLog(&error);
        QVERIFY(!cameIn);
        QVERIFY2(compacted, qPrintable(error));
        QVERIFY2(why.contains(u"locked"_s), qPrintable(why));
        QVERIFY(!hasColumn(db, u"change_log"_s, u"schema"_s));
        QCOMPARE(changeLogSnapshot(db), changesBefore);
        QCOMPARE(db.meta(u"schema_version"_s), u"8"_s);

        // Now it comes in, and the next compaction leaves the log alone
        QVERIFY2(toSchema9(&why), qPrintable(why));
        const QStringList schemas = changeLogSchemaSnapshot(db.connection());
        QVERIFY(!schemas.isEmpty());
        QVERIFY(!db.compactChangeLog(&error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(changeLogSchemaSnapshot(db.connection()), schemas);
        QCOMPARE(changeLogSnapshot(db), changesBefore);
    }

    void unreadableDatabaseIsKeptWithItsWal()
    {
        // F1 (S1): an unreadable database is moved to the backups together with its WAL and
        // shared memory, byte for byte; the data may be in the WAL alone
        const QString path = file(u"unreadable.db"_s);
        const QString keep = file(u"unreadable-kept.db"_s);
        const QByteArray mainData = "not a database";
        const QByteArray walData = "the changes of the last hour";
        for (const auto &[name, data] : { std::pair { path, mainData }, std::pair { path + u"-wal"_s, walData } }) {
            QFile f(name);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(data), data.size());
        }
        QVERIFY(Qupil::TakeOver::keepDatabaseFiles(path, keep));
        QCOMPARE(contents(keep), mainData);
        QCOMPARE(contents(keep + u"-wal"_s), walData);
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(!QFileInfo::exists(path + u"-wal"_s));

        // Only a WAL, no main file: the WAL is kept as well
        const QString walOnly = file(u"wal-only.db"_s);
        {
            QFile f(walOnly + u"-wal"_s);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(walData), walData.size());
        }
        QVERIFY(Qupil::TakeOver::keepDatabaseFiles(walOnly, file(u"wal-only-kept.db"_s)));
        QCOMPARE(contents(file(u"wal-only-kept.db"_s) + u"-wal"_s), walData);

        // A file that cannot be moved (the target is taken by a folder): reported, nothing lost
        const QString blocked = file(u"blocked.db"_s);
        {
            QFile f(blocked);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(mainData), mainData.size());
        }
        QVERIFY(QDir().mkpath(file(u"blocked-kept.db"_s)));
        QVERIFY(!Qupil::TakeOver::keepDatabaseFiles(blocked, file(u"blocked-kept.db"_s)));
        QCOMPARE(contents(blocked), mainData);

        // The second file fails after the main file was moved: the main file comes back, so
        // the database and its WAL are never split between two places
        const QString split = file(u"split.db"_s);
        for (const auto &[name, data] : { std::pair { split, mainData }, std::pair { split + u"-wal"_s, walData } }) {
            QFile f(name);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(data), data.size());
        }
        QVERIFY(QDir().mkpath(file(u"split-kept.db-wal"_s)));
        QVERIFY(!Qupil::TakeOver::keepDatabaseFiles(split, file(u"split-kept.db"_s)));
        QCOMPARE(contents(split), mainData);
        QCOMPARE(contents(split + u"-wal"_s), walData);
        QVERIFY(!QFileInfo(file(u"split-kept.db"_s)).isFile());
    }

    void holdsDataDecidesBackups()
    {
        // S1: whether data is backed up before it is replaced is not "no students, lessons or
        // events" (isEmpty): archive entries alone are data to keep
        Database db;
        QVERIFY(db.open(file(u"holds-data.db"_s)));
        QVERIFY(db.isEmpty());
        QVERIFY(!db.holdsData());   // a new, unused file
        Store s(&db);
        QVERIFY(!s.create(u"student_archive"_s, { { u"forename"_s, u"Ida"_s }, { u"content"_s, u"<p>Archiv</p>"_s } }).isEmpty());
        QVERIFY(db.isEmpty());
        QVERIFY(db.holdsData());
    }

    void swapIsAllOrNothing()
    {
        // S1: replacing the data moves it aside first; if the new data cannot be moved in or
        // opened, the data from before comes back byte for byte, with its WAL
        const QByteArray oldMain = "the data from before";
        const QByteArray oldWal = "and its last changes";
        const QByteArray newMain = "the new data";
        const auto write = [](const QString &name, const QByteArray &data) {
            QFile f(name);
            return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
        };
        const QString live = file(u"swap/live.db"_s);
        const QString replacement = file(u"swap/work/import.db"_s);
        const QString held = file(u"swap/work/previous.db"_s);
        QVERIFY(QDir().mkpath(file(u"swap/work"_s)));
        const auto reset = [&] {
            for (const QString &f : { live, replacement, held })
                Qupil::TakeOver::removeDatabaseFiles(f);
            return write(live, oldMain) && write(live + u"-wal"_s, oldWal) && write(replacement, newMain);
        };
        using Qupil::TakeOver::Swap;

        // The new data does not open: everything as before, the new data back in its place
        QVERIFY(reset());
        QCOMPARE(Qupil::TakeOver::swapInto(live, replacement, held, [] { return false; }), Swap::Restored);
        QCOMPARE(contents(live), oldMain);
        QCOMPARE(contents(live + u"-wal"_s), oldWal);
        QCOMPARE(contents(replacement), newMain);
        QVERIFY(!QFileInfo::exists(held));

        // The new data is not there (cannot be moved in): everything as before
        QVERIFY(reset());
        QVERIFY(QFile::remove(replacement));
        QCOMPARE(Qupil::TakeOver::swapInto(live, replacement, held, [] { return true; }), Swap::Restored);
        QCOMPARE(contents(live), oldMain);
        QCOMPARE(contents(live + u"-wal"_s), oldWal);

        // An empty new file that does not open: removed, the data from before back
        QVERIFY(reset());
        QCOMPARE(Qupil::TakeOver::swapInto(live, QString(), held, [&live, &write] { return write(live, "") && false; }), Swap::Restored);
        QCOMPARE(contents(live), oldMain);

        // The data from before cannot even be moved aside: nothing happens
        QVERIFY(reset());
        QVERIFY(QDir().mkpath(held));   // the place is taken by a folder
        QCOMPARE(Qupil::TakeOver::swapInto(live, replacement, held, [] { return true; }), Swap::Restored);
        QCOMPARE(contents(live), oldMain);
        QCOMPARE(contents(replacement), newMain);
        QVERIFY(QDir(held).removeRecursively());

        // The new data does not open and cannot even go back to its place (taken meanwhile):
        // it is put aside, never deleted, and the data from before comes back
        QVERIFY(reset());
        const QString aside = file(u"swap/not-applied.db"_s);
        QCOMPARE(Qupil::TakeOver::swapInto(live, replacement, held, [&replacement] { return QDir().mkpath(replacement) && false; }, aside),
                 Swap::Restored);
        QCOMPARE(contents(live), oldMain);
        QCOMPARE(contents(live + u"-wal"_s), oldWal);
        QCOMPARE(contents(aside), newMain);
        QVERIFY(QDir(replacement).removeRecursively());
        Qupil::TakeOver::removeDatabaseFiles(aside);

        // It works: the new data in place, the data from before held for the caller
        QVERIFY(reset());
        QCOMPARE(Qupil::TakeOver::swapInto(live, replacement, held, [] { return true; }), Swap::Swapped);
        QCOMPARE(contents(live), newMain);
        QVERIFY(!QFileInfo::exists(live + u"-wal"_s));
        QCOMPARE(contents(held), oldMain);
        QCOMPARE(contents(held + u"-wal"_s), oldWal);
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
