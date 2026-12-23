// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Test mode: the isolated sample database survives leaving test mode and restarting,
// practice tasks persist with stable ids, resetting replaces only the sample data, and
// damaged/incompatible sample databases are kept until the user explicitly resets them.
// Invented data only.

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

#include <functional>

#include "AppController.h"
#include <QSignalSpy>
#include <QThread>
#include <atomic>
#include "BackgroundWork.h"
#include "FileExport.h"
#include "FileImport.h"
#include "Clock.h"
#include "DataService.h"
#include "Database.h"
#include "Schema.h"
#include "Store.h"
#include "TakeOver.h"

using namespace Qt::StringLiterals;
using namespace Qupil;

namespace {

bool waitUntil(const std::function<bool()> &condition, int timeoutMs = 20000)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QTest::qWait(20);
    }
    return condition();
}

struct ProductiveData
{
    QString dir;
    QString studentId;
    QString lessonId;
    QString membershipId;
    bool ok = false;
};

ProductiveData makeProductive(const QString &dir)
{
    ProductiveData out;
    out.dir = dir;
    QDir().mkpath(dir);
    Database db;
    if (!db.open(QDir(dir).filePath(u"qupil.db"_s)))
        return out;
    Store store(&db);
    out.studentId = store.create(u"student"_s, { { u"forename"_s, u"Produktiv"_s }, { u"surname"_s, u"Test"_s } });
    out.lessonId = store.create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 },
                                              { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s } });
    out.membershipId = store.create(u"membership"_s, { { u"lesson_id"_s, out.lessonId },
                                                       { u"student_id"_s, out.studentId },
                                                       { u"start_date"_s, u"2026-09-01"_s } });
    out.ok = !out.studentId.isEmpty() && !out.lessonId.isEmpty() && !out.membershipId.isEmpty();
    return out;
}

bool findDemoStudent(DataService &data, QString *studentId, QString *membershipId)
{
    for (const QVariant &v : data.students()) {
        const QString id = v.toMap().value(u"id"_s).toString();
        const QVariantList memberships = data.student(id).value(u"memberships"_s).toList();
        for (const QVariant &m : memberships) {
            const QVariantMap ms = m.toMap();
            if (ms.value(u"active"_s).toBool()) {
                *studentId = id;
                *membershipId = ms.value(u"id"_s).toString();
                return true;
            }
        }
    }
    return false;
}

QStringList tableNames(Database &db)
{
    QStringList names;
    QSqlQuery q(db.connection());
    if (q.exec(u"SELECT name FROM sqlite_master WHERE type = 'table' ORDER BY name"_s))
        while (q.next())
            names << q.value(0).toString();
    return names;
}

QByteArray readAll(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll();
}

} // namespace

class TestTestMode : public QObject
{
    Q_OBJECT

private slots:
    void cleanup()
    {
        // A test that failed half way must not leave the next one waiting
        FileImport::deferForTests(false);
        FileExport::deferForTests(false);
        failWorkerStartForTests() = false;
        hangWorkerStartForTests() = false;
        refuseWorkerStartForTests() = false;
        QVERIFY(waitUntil([] { return runningWorkers() == 0; }));
        QCoreApplication::processEvents();   // what they still had to say goes to nobody
    }

    void initTestCase()
    {
        QCoreApplication::setOrganizationName(u"QupilTestModeTest"_s);
        QCoreApplication::setOrganizationDomain(u"test.qupil.de"_s);
        QCoreApplication::setApplicationName(u"QupilTestModeTest"_s);
    }

    // Acceptance A/B/C/E: edit/save/reopen, real restart, leave/re-enter, productive data untouched
    void persistenceAcrossLeaveAndRestart()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const ProductiveData productive = makeProductive(temp.path());
        QVERIFY(productive.ok);

        const QString productivePath = QDir(temp.path()).filePath(u"qupil.db"_s);
        const QString testPath = QDir(temp.path()).filePath(u"testmode/qupil.db"_s);

        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        QCOMPARE(app->databasePath(), productivePath);
        QVERIFY(!app->testMode());
        auto data = std::make_unique<DataService>(app->store(), nullptr);
        QVERIFY(!data->practiceTasksAvailable());

        // Normal notes keep working in the productive database.
        const QString today = Clock::today().toString(Qt::ISODate);
        QVERIFY(!data->addNote(productive.membershipId, today, u"Produktive Notiz"_s, false).isEmpty());
        const auto productiveNotes = data->notes(productive.membershipId);
        QCOMPARE(productiveNotes.size(), 1);
        QVERIFY(data->plainText(productiveNotes.first().toMap().value(u"content"_s).toString()).contains(u"Produktive Notiz"_s));

        // First activation creates the isolated schema-9 sample database.
        app->setTestMode(true);
        QVERIFY(waitUntil([&] {
            return app->testMode() && !app->busy() && app->database()->isOpen()
                   && app->database()->path() == testPath && app->database()->schemaVersion() == 9;
        }));
        QVERIFY(app->testModeError().isEmpty());
        QVERIFY(data->practiceTasksAvailable());
        QVERIFY(tableNames(*app->database()).contains(u"practice_task"_s));
        QVERIFY(tableNames(*app->database()).contains(u"task_point"_s));

        QString studentId, membershipId;
        QVERIFY2(findDemoStudent(*data, &studentId, &membershipId), "sample student with an active lesson");
        QVERIFY(data->practiceTasks(membershipId).isEmpty());

        // Create a task with several points.
        const QVariantList firstPoints {
            QVariantMap { { u"id"_s, QString() }, { u"text"_s, u"Bogen locker"_s }, { u"done"_s, false }, { u"priv"_s, false } },
            QVariantMap { { u"id"_s, QString() }, { u"text"_s, u"Metronom 60"_s }, { u"done"_s, true }, { u"priv"_s, false } },
        };
        const QString taskId = data->savePracticeTask(studentId, membershipId, QString(), u"UI-Test Aufgabe"_s, firstPoints);
        QVERIFY(!taskId.isEmpty());

        QVariantList list = data->practiceTasks(membershipId);
        QCOMPARE(list.size(), 1);
        QVariantMap task = list.first().toMap();
        QCOMPARE(task.value(u"id"_s).toString(), taskId);
        QCOMPARE(task.value(u"title"_s).toString(), u"UI-Test Aufgabe"_s);
        QVariantList savedPoints = task.value(u"points"_s).toList();
        QCOMPARE(savedPoints.size(), 2);
        QCOMPARE(savedPoints.at(0).toMap().value(u"text"_s).toString(), u"Bogen locker"_s);
        QCOMPARE(savedPoints.at(1).toMap().value(u"text"_s).toString(), u"Metronom 60"_s);
        const QString pointA = savedPoints.at(0).toMap().value(u"id"_s).toString();
        const QString pointB = savedPoints.at(1).toMap().value(u"id"_s).toString();
        QVERIFY(!pointA.isEmpty() && !pointB.isEmpty() && pointA != pointB);
        QCOMPARE(savedPoints.at(0).toMap().value(u"done"_s).toBool(), false);
        QCOMPARE(savedPoints.at(1).toMap().value(u"done"_s).toBool(), true);

        // Saving the same draft again does not duplicate anything and keeps every id.
        QCOMPARE(data->savePracticeTask(studentId, membershipId, taskId, u"UI-Test Aufgabe"_s, savedPoints), taskId);
        list = data->practiceTasks(membershipId);
        QCOMPARE(list.size(), 1);
        savedPoints = list.first().toMap().value(u"points"_s).toList();
        QCOMPARE(savedPoints.size(), 2);
        QCOMPARE(savedPoints.at(0).toMap().value(u"id"_s).toString(), pointA);
        QCOMPARE(savedPoints.at(1).toMap().value(u"id"_s).toString(), pointB);

        // Edit title, point text, check marks and add a third point.
        const QVariantList editedPoints {
            QVariantMap { { u"id"_s, pointA }, { u"text"_s, u"Bogen ganz locker"_s }, { u"done"_s, true }, { u"priv"_s, false } },
            QVariantMap { { u"id"_s, pointB }, { u"text"_s, u"Metronom 66"_s }, { u"done"_s, false }, { u"priv"_s, true } },
            QVariantMap { { u"id"_s, QString() }, { u"text"_s, u"Tonleiter G-Dur"_s }, { u"done"_s, false }, { u"priv"_s, false } },
        };
        QCOMPARE(data->savePracticeTask(studentId, membershipId, taskId, u"UI-Test Aufgabe neu"_s, editedPoints), taskId);
        list = data->practiceTasks(membershipId);
        QCOMPARE(list.size(), 1);
        task = list.first().toMap();
        QCOMPARE(task.value(u"id"_s).toString(), taskId);
        QCOMPARE(task.value(u"title"_s).toString(), u"UI-Test Aufgabe neu"_s);
        savedPoints = task.value(u"points"_s).toList();
        QCOMPARE(savedPoints.size(), 3);
        QCOMPARE(savedPoints.at(0).toMap().value(u"id"_s).toString(), pointA);
        QCOMPARE(savedPoints.at(0).toMap().value(u"text"_s).toString(), u"Bogen ganz locker"_s);
        QCOMPARE(savedPoints.at(0).toMap().value(u"done"_s).toBool(), true);
        QCOMPARE(savedPoints.at(1).toMap().value(u"id"_s).toString(), pointB);
        QCOMPARE(savedPoints.at(1).toMap().value(u"text"_s).toString(), u"Metronom 66"_s);
        QCOMPARE(savedPoints.at(1).toMap().value(u"done"_s).toBool(), false);
        QCOMPARE(savedPoints.at(1).toMap().value(u"priv"_s).toBool(), true);
        const QString pointC = savedPoints.at(2).toMap().value(u"id"_s).toString();
        QVERIFY(!pointC.isEmpty() && pointC != pointA && pointC != pointB);
        QCOMPARE(savedPoints.at(2).toMap().value(u"text"_s).toString(), u"Tonleiter G-Dur"_s);

        // First save as a note in the isolated sample database, too: normal notes stay usable.
        QVERIFY(!data->addNote(membershipId, today, u"Testmodus-Notiz"_s, false).isEmpty());

        // Leave test mode: first every open window is told to close, while the sample data is still
        // open (review round 11, B1); then the productive database is back and unchanged.
        bool closingWhileSampleOpen = false;
        const int generationBefore = app->dataGeneration();
        int generationSeen = -1;
        const auto closingSeen = QObject::connect(app.get(), &AppController::dataClosing, [&] {
            closingWhileSampleOpen = app->testMode() && app->database()->isOpen() && app->databasePath() != productivePath;
            generationSeen = app->dataGeneration();   // already counted when the windows hear it
        });
        app->setTestMode(false);
        QObject::disconnect(closingSeen);
        QVERIFY(closingWhileSampleOpen);
        QCOMPARE(generationSeen, generationBefore + 1);
        QVERIFY(!app->testMode());
        QVERIFY(app->database()->isOpen());
        QCOMPARE(app->databasePath(), productivePath);
        QVERIFY(!data->practiceTasksAvailable());
        QCOMPARE(data->notes(productive.membershipId).size(), 1);
        QVERIFY(data->plainText(data->notes(productive.membershipId).first().toMap().value(u"content"_s).toString())
                    .contains(u"Produktive Notiz"_s));
        // A window still holding the sample lesson cannot add a note to the real data, not even
        // one that nobody sees (pre-check before round 12)
        const int realNotes = int(app->store()->select(u"note"_s, u"1 = 1"_s, {}, u"id"_s).size());
        QVERIFY(data->addNote(membershipId, today, u"Alte Testmodus-Notiz"_s, false).isEmpty());
        QVERIFY(data->addNote(QString(), today, u"Notiz ohne Stunde"_s, false).isEmpty());
        QCOMPARE(int(app->store()->select(u"note"_s, u"1 = 1"_s, {}, u"id"_s).size()), realNotes);
        const QStringList productiveTables = tableNames(*app->database());
        QVERIFY(!productiveTables.contains(u"practice_task"_s));
        QVERIFY(!productiveTables.contains(u"task_point"_s));
        QCOMPARE(app->database()->schemaVersion(), 8);
        QVERIFY(QFileInfo::exists(testPath));
        QCOMPARE(Database::schemaVersionOf(testPath), 9);

        // Reactivate without restart: the saved sample data and task are there again.
        app->setTestMode(true);
        QVERIFY(app->testMode());
        QVERIFY(!app->busy());
        QVERIFY(app->testModeError().isEmpty());
        QCOMPARE(app->databasePath(), testPath);
        QVERIFY(data->practiceTasksAvailable());
        QVariantList tasks = data->practiceTasks(membershipId);
        QCOMPARE(tasks.size(), 1);
        QCOMPARE(tasks.first().toMap().value(u"id"_s).toString(), taskId);
        QCOMPARE(tasks.first().toMap().value(u"title"_s).toString(), u"UI-Test Aufgabe neu"_s);
        QVariantList persistedPoints = tasks.first().toMap().value(u"points"_s).toList();
        QCOMPARE(persistedPoints.size(), 3);
        QCOMPARE(persistedPoints.at(0).toMap().value(u"id"_s).toString(), pointA);
        QCOMPARE(persistedPoints.at(1).toMap().value(u"id"_s).toString(), pointB);
        QCOMPARE(persistedPoints.at(2).toMap().value(u"id"_s).toString(), pointC);
        QCOMPARE(persistedPoints.at(0).toMap().value(u"done"_s).toBool(), true);
        QCOMPARE(persistedPoints.at(1).toMap().value(u"done"_s).toBool(), false);

        // Real restart: test mode is off, productive data is there, the test database is on disk.
        data.reset();
        app.reset();
        app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        QVERIFY(!app->testMode());
        QCOMPARE(app->databasePath(), productivePath);
        data = std::make_unique<DataService>(app->store(), nullptr);
        QVERIFY(data->student(productive.studentId).value(u"name"_s).toString().contains(u"Produktiv"_s));
        QCOMPARE(data->notes(productive.membershipId).size(), 1);
        QVERIFY(QFileInfo::exists(testPath));
        QCOMPARE(Database::schemaVersionOf(testPath), 9);

        app->setTestMode(true);
        QVERIFY(app->testMode());
        QVERIFY(!app->busy());
        QVERIFY(app->testModeError().isEmpty());
        QCOMPARE(app->databasePath(), testPath);
        tasks = data->practiceTasks(membershipId);
        QCOMPARE(tasks.size(), 1);
        QCOMPARE(tasks.first().toMap().value(u"id"_s).toString(), taskId);
        persistedPoints = tasks.first().toMap().value(u"points"_s).toList();
        QCOMPARE(persistedPoints.size(), 3);
        QCOMPARE(persistedPoints.at(0).toMap().value(u"id"_s).toString(), pointA);
        QCOMPARE(persistedPoints.at(1).toMap().value(u"id"_s).toString(), pointB);
        QCOMPARE(persistedPoints.at(2).toMap().value(u"id"_s).toString(), pointC);
        QCOMPARE(persistedPoints.at(0).toMap().value(u"done"_s).toBool(), true);
        QCOMPARE(persistedPoints.at(1).toMap().value(u"done"_s).toBool(), false);

        // Reset (acceptance D): only the sample database is replaced, test mode stays on.
        app->resetTestData();
        QVERIFY(waitUntil([&] {
            return app->testMode() && !app->busy() && app->database()->isOpen()
                   && app->database()->path() == testPath && app->database()->schemaVersion() == 9;
        }));
        QVERIFY(app->testModeError().isEmpty());
        QVERIFY(data->practiceTasksAvailable());
        QVERIFY(data->practiceTasks(membershipId).isEmpty());
        QVERIFY(app->store()->select(u"practice_task"_s).isEmpty());
        QString freshStudent, freshMembership;
        QVERIFY(findDemoStudent(*data, &freshStudent, &freshMembership));
        QVERIFY(data->student(freshStudent).value(u"name"_s).toString().size() > 0);

        // Productive data is still untouched after all of this.
        app->setTestMode(false);
        QVERIFY(!app->testMode());
        QVERIFY(data->student(productive.studentId).value(u"name"_s).toString().contains(u"Produktiv"_s));
        QCOMPARE(data->notes(productive.membershipId).size(), 1);
        QVERIFY(data->plainText(data->notes(productive.membershipId).first().toMap().value(u"content"_s).toString())
                    .contains(u"Produktive Notiz"_s));
        QCOMPARE(readAll(testPath).size() > 0, true);
    }

    // Acceptance D/E: a damaged sample database is not deleted; explicit reset replaces it.
    void damagedTestDatabaseIsKeptUntilReset()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const ProductiveData productive = makeProductive(temp.path());
        QVERIFY(productive.ok);
        const QString testPath = QDir(temp.path()).filePath(u"testmode/qupil.db"_s);
        QDir().mkpath(QDir(temp.path()).filePath(u"testmode"_s));
        const QByteArray garbage("this is not a sqlite database");
        {
            QFile f(testPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(garbage), garbage.size());
        }

        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        DataService data(app->store(), nullptr);

        app->setTestMode(true);
        QVERIFY(!app->testMode());
        QVERIFY(!app->testModeError().isEmpty());
        QCOMPARE(app->databasePath(), QDir(temp.path()).filePath(u"qupil.db"_s));
        QVERIFY(QFileInfo::exists(testPath));
        QCOMPARE(readAll(testPath), garbage);
        QVERIFY(data.student(productive.studentId).value(u"name"_s).toString().contains(u"Produktiv"_s));

        // Dismissing the error changes nothing: still the damaged file, still normal mode.
        app->clearTestModeError();
        QVERIFY(app->testModeError().isEmpty());
        QVERIFY(!app->testMode());
        QVERIFY(QFileInfo::exists(testPath));
        QCOMPARE(readAll(testPath), garbage);

        // Deliberate reset regenerates the sample data and stays in test mode.
        app->resetTestData();
        QVERIFY(waitUntil([&] {
            return app->testMode() && !app->busy() && app->database()->isOpen()
                   && app->database()->path() == testPath && app->database()->schemaVersion() == 9;
        }));
        QVERIFY(app->testModeError().isEmpty());
        QVERIFY(data.practiceTasksAvailable());
        QVERIFY(readAll(testPath) != garbage);
        QCOMPARE(Database::schemaVersionOf(testPath), 9);

        // An empty file is damaged as well and is not silently replaced.
        app->setTestMode(false);
        QFile::remove(testPath);
        {
            QFile f(testPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        app->setTestMode(true);
        QVERIFY(!app->testMode());
        QVERIFY(!app->testModeError().isEmpty());
        QVERIFY(QFileInfo::exists(testPath));
        QCOMPARE(QFileInfo(testPath).size(), 0);
        app->clearTestModeError();
        QVERIFY(data.student(productive.studentId).value(u"name"_s).toString().contains(u"Produktiv"_s));
    }


    // Sorting: the teacher's list order is the priority order; moving keeps ids and states.
    void practiceTaskOrderMovesAndPersists()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const ProductiveData productive = makeProductive(temp.path());
        QVERIFY(productive.ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        auto data = std::make_unique<DataService>(app->store(), nullptr);

        app->setTestMode(true);
        QVERIFY(waitUntil([&] {
            return app->testMode() && !app->busy() && app->database()->isOpen()
                   && app->database()->schemaVersion() == 9 && data->practiceTasksAvailable();
        }));
        QString studentId, membershipId;
        QVERIFY(findDemoStudent(*data, &studentId, &membershipId));
        QVERIFY(data->practiceTasks(membershipId).isEmpty());

        const QVariantList firstPoints {
            QVariantMap { { u"text"_s, u"Erster Punkt"_s }, { u"done"_s, true } },
            QVariantMap { { u"text"_s, u"Zweiter Punkt"_s }, { u"done"_s, false } },
        };
        const QString firstId = data->savePracticeTask(studentId, membershipId, QString(), u"Erste Aufgabe"_s, firstPoints);
        QVERIFY(!firstId.isEmpty());
        const QString secondId = data->savePracticeTask(studentId, membershipId, QString(), u"Wichtigste Aufgabe"_s,
                                                        { QVariantMap { { u"text"_s, u"Wichtig"_s }, { u"done"_s, false } } });
        QVERIFY(!secondId.isEmpty());
        const QVariantList before = data->practiceTasks(membershipId);
        QCOMPARE(before.size(), 2);
        QCOMPARE(before.at(0).toMap().value(u"id"_s).toString(), firstId);   // new tasks start at the end
        QCOMPARE(before.at(1).toMap().value(u"id"_s).toString(), secondId);
        const QStringList firstPointIds {
            before.at(0).toMap().value(u"points"_s).toList().at(0).toMap().value(u"id"_s).toString(),
            before.at(0).toMap().value(u"points"_s).toList().at(1).toMap().value(u"id"_s).toString(),
        };
        QCOMPARE(before.at(0).toMap().value(u"points"_s).toList().at(0).toMap().value(u"done"_s).toBool(), true);

        // What matters most is moved to the top; no id, text or check mark changes.
        QVERIFY(data->movePracticeTask(membershipId, secondId, -1));
        QVariantList after = data->practiceTasks(membershipId);
        QCOMPARE(after.size(), 2);
        QCOMPARE(after.at(0).toMap().value(u"id"_s).toString(), secondId);
        QCOMPARE(after.at(1).toMap().value(u"id"_s).toString(), firstId);
        const QVariantList preservedPoints = after.at(1).toMap().value(u"points"_s).toList();
        QCOMPARE(preservedPoints.size(), 2);
        QCOMPARE(preservedPoints.at(0).toMap().value(u"id"_s).toString(), firstPointIds.at(0));
        QCOMPARE(preservedPoints.at(1).toMap().value(u"id"_s).toString(), firstPointIds.at(1));
        QCOMPARE(preservedPoints.at(0).toMap().value(u"done"_s).toBool(), true);

        // The top cannot move further up; the other one moves down by one step.
        QVERIFY(!data->movePracticeTask(membershipId, secondId, -1));
        QVERIFY(data->movePracticeTask(membershipId, secondId, 1));
        after = data->practiceTasks(membershipId);
        QCOMPARE(after.at(0).toMap().value(u"id"_s).toString(), firstId);
        QCOMPARE(after.at(1).toMap().value(u"id"_s).toString(), secondId);
        QVERIFY(data->movePracticeTask(membershipId, secondId, -1));
        QCOMPARE(data->practiceTasks(membershipId).at(0).toMap().value(u"id"_s).toString(), secondId);

        // Order survives leaving and re-entering test mode.
        app->setTestMode(false);
        app->setTestMode(true);
        QVERIFY(app->testMode());
        QVERIFY(!app->busy());
        const QVariantList reopened = data->practiceTasks(membershipId);
        QCOMPARE(reopened.size(), 2);
        QCOMPARE(reopened.at(0).toMap().value(u"id"_s).toString(), secondId);
        QCOMPARE(reopened.at(1).toMap().value(u"id"_s).toString(), firstId);
        QCOMPARE(reopened.at(1).toMap().value(u"points"_s).toList().at(0).toMap().value(u"id"_s).toString(),
                 firstPointIds.at(0));
        QCOMPARE(reopened.at(1).toMap().value(u"points"_s).toList().at(1).toMap().value(u"id"_s).toString(),
                 firstPointIds.at(1));
    }

    // Finishing a lesson documents the current task/point state as an immutable history entry.
    void practiceLessonCompletionSnapshotsAndPersists()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const ProductiveData productive = makeProductive(temp.path());
        QVERIFY(productive.ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        auto data = std::make_unique<DataService>(app->store(), nullptr);

        app->setTestMode(true);
        QVERIFY(waitUntil([&] {
            return app->testMode() && !app->busy() && app->database()->isOpen()
                   && app->database()->schemaVersion() == 9 && data->practiceTasksAvailable();
        }));
        QString studentId, membershipId;
        QVERIFY(findDemoStudent(*data, &studentId, &membershipId));
        QVERIFY(data->practiceLessons(membershipId).isEmpty());

        // A lesson without tasks can be finished as well: an empty documented entry.
        const QString emptyLessonId = data->completePracticeLesson(studentId, membershipId, u"2026-12-14"_s);
        QVERIFY(!emptyLessonId.isEmpty());
        QVariantList lessons = data->practiceLessons(membershipId);
        QCOMPARE(lessons.size(), 1);
        QCOMPARE(lessons.first().toMap().value(u"date"_s).toString(), u"2026-12-14"_s);
        QVERIFY(lessons.first().toMap().value(u"tasks"_s).toList().isEmpty());

        // Two tasks with points in a known order.
        const QString firstId = data->savePracticeTask(
            studentId, membershipId, QString(), u"Erste Aufgabe"_s,
            { QVariantMap { { u"text"_s, u"Punkt A"_s }, { u"done"_s, true }, { u"priv"_s, false } },
              QVariantMap { { u"text"_s, u"Punkt B"_s }, { u"done"_s, false }, { u"priv"_s, true } } });
        QVERIFY(!firstId.isEmpty());
        const QString secondId = data->savePracticeTask(
            studentId, membershipId, QString(), u"Zweite Aufgabe"_s,
            { QVariantMap { { u"text"_s, u"Punkt C"_s }, { u"done"_s, false }, { u"priv"_s, false } } });
        QVERIFY(!secondId.isEmpty());

        // Those writes stay private: productive databases cannot reach the history.
        QVERIFY(data->completePracticeLesson(productive.studentId, productive.membershipId, u"2026-12-15"_s).isEmpty());
        QVERIFY(data->practiceLessons(productive.membershipId).isEmpty());

        // Invalid date and foreign membership/student are refused.
        QVERIFY(data->completePracticeLesson(studentId, membershipId, u"not-a-date"_s).isEmpty());
        QVERIFY(data->completePracticeLesson(studentId, productive.membershipId, u"2026-12-15"_s).isEmpty());
        QVERIFY(data->completePracticeLesson(productive.studentId, membershipId, u"2026-12-15"_s).isEmpty());
        QCOMPARE(data->practiceLessons(membershipId).size(), 1);

        const QString dayOneId = data->completePracticeLesson(studentId, membershipId, u"2026-12-15"_s);
        QVERIFY(!dayOneId.isEmpty());
        // Repeating the same day is idempotent: same entry, no duplicate.
        QCOMPARE(data->completePracticeLesson(studentId, membershipId, u"2026-12-15"_s), dayOneId);
        lessons = data->practiceLessons(membershipId);
        QCOMPARE(lessons.size(), 2);
        QCOMPARE(lessons.at(0).toMap().value(u"date"_s).toString(), u"2026-12-15"_s);
        QCOMPARE(lessons.at(1).toMap().value(u"date"_s).toString(), u"2026-12-14"_s);
        const QVariantMap entry = lessons.at(0).toMap();
        QCOMPARE(entry.value(u"id"_s).toString(), dayOneId);
        QCOMPARE(entry.value(u"student_id"_s).toString(), studentId);
        QCOMPARE(entry.value(u"membership_id"_s).toString(), membershipId);
        QVERIFY(!entry.value(u"completed_at"_s).toString().isEmpty());
        QVariantList snapshot = entry.value(u"tasks"_s).toList();
        QCOMPARE(snapshot.size(), 2);
        QVariantMap snapFirst = snapshot.at(0).toMap();
        QCOMPARE(snapFirst.value(u"title"_s).toString(), u"Erste Aufgabe"_s);
        QCOMPARE(snapFirst.value(u"position"_s).toInt(), 0);
        QVariantList snapPoints = snapFirst.value(u"points"_s).toList();
        QCOMPARE(snapPoints.size(), 2);
        QCOMPARE(snapPoints.at(0).toMap().value(u"text"_s).toString(), u"Punkt A"_s);
        QCOMPARE(snapPoints.at(0).toMap().value(u"done"_s).toBool(), true);
        QCOMPARE(snapPoints.at(0).toMap().value(u"priv"_s).toBool(), false);
        QCOMPARE(snapPoints.at(1).toMap().value(u"text"_s).toString(), u"Punkt B"_s);
        QCOMPARE(snapPoints.at(1).toMap().value(u"done"_s).toBool(), false);
        QCOMPARE(snapPoints.at(1).toMap().value(u"priv"_s).toBool(), true);
        QCOMPARE(snapshot.at(1).toMap().value(u"title"_s).toString(), u"Zweite Aufgabe"_s);
        QCOMPARE(snapshot.at(1).toMap().value(u"points"_s).toList().first().toMap().value(u"text"_s).toString(),
                 u"Punkt C"_s);

        // A second day gets its own entry; newest first.
        const QString dayTwoId = data->completePracticeLesson(studentId, membershipId, u"2026-12-16"_s);
        QVERIFY(!dayTwoId.isEmpty() && dayTwoId != dayOneId);
        lessons = data->practiceLessons(membershipId);
        QCOMPARE(lessons.size(), 3);
        QCOMPARE(lessons.at(0).toMap().value(u"date"_s).toString(), u"2026-12-16"_s);

        // Later edits to the current tasks must not change a documented entry.
        const QVariantList current = data->practiceTasks(membershipId);
        const QVariantMap keptTask = current.at(0).toMap();
        const QVariantList keptPoints = keptTask.value(u"points"_s).toList();
        const QVariantList editedPoints {
            QVariantMap { { u"id"_s, keptPoints.at(0).toMap().value(u"id"_s) },
                          { u"text"_s, u"Punkt A geändert"_s }, { u"done"_s, false }, { u"priv"_s, false } },
            QVariantMap { { u"id"_s, keptPoints.at(1).toMap().value(u"id"_s) },
                          { u"text"_s, u"Punkt B geändert"_s }, { u"done"_s, true }, { u"priv"_s, false } },
        };
        QCOMPARE(data->savePracticeTask(studentId, membershipId, firstId, u"Erste Aufgabe geändert"_s, editedPoints),
                 firstId);
        QVERIFY(data->deletePracticeTask(membershipId, secondId));
        const QString thirdId = data->savePracticeTask(
            studentId, membershipId, QString(), u"Dritte Aufgabe"_s,
            { QVariantMap { { u"text"_s, u"Punkt D"_s }, { u"done"_s, true }, { u"priv"_s, false } } });
        QVERIFY(!thirdId.isEmpty());
        QVERIFY(data->movePracticeTask(membershipId, thirdId, -1));

        lessons = data->practiceLessons(membershipId);
        QCOMPARE(lessons.size(), 3);
        QCOMPARE(lessons.at(0).toMap().value(u"id"_s).toString(), dayTwoId);
        QCOMPARE(lessons.at(1).toMap().value(u"date"_s).toString(), u"2026-12-15"_s);
        QCOMPARE(lessons.at(1).toMap().value(u"tasks"_s).toList(), snapshot);
        QCOMPARE(lessons.at(2).toMap().value(u"id"_s).toString(), emptyLessonId);

        // A new completion documents the changed current state.
        const QString dayThreeId = data->completePracticeLesson(studentId, membershipId, u"2026-12-17"_s);
        QVERIFY(!dayThreeId.isEmpty());
        const QVariantList newest = data->practiceLessons(membershipId).at(0).toMap().value(u"tasks"_s).toList();
        QCOMPARE(newest.size(), 2);
        QCOMPARE(newest.at(0).toMap().value(u"title"_s).toString(), u"Dritte Aufgabe"_s);
        QCOMPARE(newest.at(1).toMap().value(u"title"_s).toString(), u"Erste Aufgabe geändert"_s);

        // History survives leaving and re-entering test mode.
        app->setTestMode(false);
        app->setTestMode(true);
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy() && data->practiceTasksAvailable(); }));
        lessons = data->practiceLessons(membershipId);
        QCOMPARE(lessons.size(), 4);
        QCOMPARE(lessons.at(0).toMap().value(u"id"_s).toString(), dayThreeId);
        QCOMPARE(lessons.at(2).toMap().value(u"id"_s).toString(), dayOneId);
        QCOMPARE(lessons.at(2).toMap().value(u"tasks"_s).toList(), snapshot);

        // Reset removes the documented entries together with the rest of the sample data.
        app->resetTestData();
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy() && data->practiceTasksAvailable(); }));
        QVERIFY(data->practiceLessons(membershipId).isEmpty());
        QVERIFY(app->store()->select(u"practice_lesson"_s).isEmpty());
    }

    // Incompatible schema-9 file without the additive task tables is rejected, not replaced.
    void filePickedAfterTheDataClosedOpensNothing()
    {
        // Review round 12: a file asked for while one database was open and answered after it
        // closed (test mode on or off meanwhile) opens nothing; the caller stops waiting
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        FileImport::deferForTests(true);
        QSignalSpy picked(app.get(), &AppController::filePicked);
        app->pickFile(u"csv"_s);
        QCOMPARE(picked.count(), 0);
        app->setTestMode(true);
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy() && app->database()->isOpen(); }));
        const QString file = QDir(temp.path()).filePath(u"erfunden.csv"_s);
        FileImport::finishForTests(file, u"erfunden.csv"_s);
        QCOMPARE(picked.count(), 1);
        QVERIFY(picked.at(0).at(1).toUrl().isEmpty());
        QVERIFY(picked.at(0).at(2).toString().isEmpty());
        // Asked and answered with the same data open: it comes through
        app->pickFile(u"csv"_s);
        FileImport::finishForTests(file, u"erfunden.csv"_s);
        QCOMPARE(picked.count(), 2);
        QCOMPARE(picked.at(1).at(1).toUrl(), QUrl::fromLocalFile(file));
        FileImport::deferForTests(false);
    }

    void workInTheBackgroundHoldsTheData()
    {
        // Pre-check before round 13: while work of the practice book runs in the background,
        // the open data is not switched; its result is written into the data it began with
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        const QString realPath = app->databasePath();
        std::atomic<bool> release { false };
        QString writtenInto;
        inWorker<int>(app.get(), app.get(), [&release] {
            while (!release)
                QThread::msleep(5);
            return 1;
        }, [&](int) { writtenInto = app->databasePath(); });
        QVERIFY(!app->setTestMode(true));   // refused while the work runs, and it says so
        QVERIFY(!app->testMode());
        release = true;
        QVERIFY(waitUntil([&] { return !writtenInto.isEmpty(); }));
        QCOMPARE(writtenInto, realPath);
        QVERIFY(app->setTestMode(true));   // afterwards it works
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy(); }));
    }

    void workForDataIsDroppedAfterASwitch()
    {
        // Review round 13: work that does not hold the data (unlocking the Nextcloud, pairing over
        // Wi-Fi) writes nothing when the data was switched meanwhile; without a switch it does
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        std::atomic<bool> release { false };
        bool written = false, dropped = false;
        QVERIFY(inWorkerForData<int>(app.get(), app.get(), [&release] {
            while (!release)
                QThread::msleep(5);
            return 1;
        }, [&](int) { written = true; }, [&] { dropped = true; }));
        QVERIFY(app->setTestMode(true));   // not held: the switch goes ahead
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy(); }));
        release = true;
        QVERIFY(waitUntil([&] { return written || dropped; }));
        QVERIFY(dropped);
        QVERIFY(!written);
        written = dropped = false;
        QVERIFY(inWorkerForData<int>(app.get(), app.get(), [] { return 2; }, [&](int) { written = true; }, [&] { dropped = true; }));
        QVERIFY(waitUntil([&] { return written || dropped; }));
        QVERIFY(written);
    }

    void workThatCannotStartSaysSo()
    {
        // Pre-check round 13 (DeepSeek 2): a worker that cannot start says so and holds nothing
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        failWorkerStartForTests() = true;
        bool done = false;
        const bool started = inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) { done = true; });
        const bool startedForData = inWorkerForData<int>(app.get(), app.get(), [] { return 1; }, [&](int) { done = true; }, [] {});
        failWorkerStartForTests() = false;
        QVERIFY(!started);
        QVERIFY(!startedForData);
        QVERIFY(!app->syncRunning());
        QTest::qWait(50);
        QVERIFY(!done);
    }

    void backupSavedAfterASwitchMarksNothing()
    {
        // Review round 13: "Save to Files" (iOS) answering after the data was switched does not
        // mark the other data as backed up
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        FileExport::deferForTests(true);
        QSignalSpy exported(app.get(), &AppController::backupExported);
        app->exportBackup();
        QCOMPARE(exported.count(), 0);
        app->setTestMode(true);
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy() && app->database()->isOpen(); }));
        const QString before = app->database()->meta(u"last_backup"_s);
        FileExport::finishForTests(true, u"erfunden.db"_s);
        FileExport::deferForTests(false);
        QCOMPARE(exported.count(), 1);
        QVERIFY(!exported.at(0).at(0).toMap().value(u"ok"_s).toBool());
        QCOMPARE(app->database()->meta(u"last_backup"_s), before);
    }

    static int studentsIn(const QString &path, const QString &forename)
    {
        const QString name = u"count-"_s + QString::number(quintptr(&path)) + forename;
        int n = -1;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, name);
            db.setDatabaseName(path);
            db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
            if (db.open()) {
                QSqlQuery q(db);
                q.prepare(u"SELECT COUNT(*) FROM student WHERE forename = ? AND deleted = 0"_s);
                q.addBindValue(forename);
                if (q.exec() && q.next())
                    n = q.value(0).toInt();
            }
        }
        QSqlDatabase::removeDatabase(name);
        return n;
    }

    static bool makeLoaded(const QString &path)
    {
        QDir().mkpath(QFileInfo(path).path());
        Database db;
        if (!db.open(path))
            return false;
        Store store(&db);
        return !store.create(u"student"_s, { { u"forename"_s, u"Geladen"_s }, { u"surname"_s, u"Ordner"_s } }).isEmpty();
    }

    void heldWorkSwapsInTheLoadedData()
    {
        // Review rounds 14 and 15: the folder's data, loaded completely, take the place of the
        // device's data only from the work that holds them – exactly its own hold
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        const QString live = app->databasePath();
        const QString loaded = QDir(temp.path()).filePath(u"work/from-folder.db"_s);
        QVERIFY(makeLoaded(loaded));

        // Without a hold: refused, the data stay
        QVERIFY(!app->replaceWithLoadedFromHeldWork(loaded, app->beginReplace(AppController::ReplaceBy::Wifi)));
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 1);
        QVERIFY(!QFileInfo::exists(loaded));   // nothing left behind

        // Beside another hold: refused, the data stay
        QVERIFY(makeLoaded(loaded));
        app->beginSync();
        bool besideFinished = false, refusedBesideAnother = false;
        QVERIFY(inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
            refusedBesideAnother = !app->replaceWithLoadedFromHeldWork(loaded, app->beginReplace(AppController::ReplaceBy::Wifi));
            besideFinished = true;
        }));
        QVERIFY(waitUntil([&] { return besideFinished; }));
        app->endSync();
        QVERIFY(refusedBesideAnother);
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 1);
        QVERIFY(!QFileInfo::exists(loaded));

        // A file that is no database: refused, the data from before stay open
        const QString junk = QDir(temp.path()).filePath(u"work/junk.db"_s);
        {
            QFile f(junk);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("kein SQLite");
        }
        bool junkFinished = false, junkRefused = false;
        QVERIFY(inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
            junkRefused = !app->replaceWithLoadedFromHeldWork(junk, app->beginReplace(AppController::ReplaceBy::Wifi));
            junkFinished = true;
        }));
        QVERIFY(waitUntil([&] { return junkFinished; }));
        QVERIFY(junkRefused);
        QVERIFY(!QFileInfo::exists(junk));
        QCOMPARE(app->phase(), AppController::Ready);
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 1);

        // No file named: never an empty database in place of the data (pre-check round 16)
        bool noneFinished = false, noneRefused = false;
        QVERIFY(inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
            noneRefused = !app->replaceWithLoadedFromHeldWork(QString(), app->beginReplace(AppController::ReplaceBy::Wifi));
            noneFinished = true;
        }));
        QVERIFY(waitUntil([&] { return noneFinished; }));
        QVERIFY(noneRefused);
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 1);

        // While it loaded, the data changed here, a sync brought another device's change, or the
        // decision was taken back: nothing is replaced, nothing ends up only in the safety copy
        auto refusedAfter = [&](const std::function<void()> &meanwhile) {
            if (!makeLoaded(loaded))
                return false;
            const AppController::ReplaceTicket ticket = app->beginReplace(AppController::ReplaceBy::Wifi);
            meanwhile();
            bool finished = false, refused = false;
            if (!inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
                    refused = !app->replaceWithLoadedFromHeldWork(loaded, ticket);
                    finished = true;
                }))
                return false;
            return waitUntil([&] { return finished; }) && refused && !QFileInfo::exists(loaded);
        };
        QVERIFY(refusedAfter([&] {
            Database other;   // a second connection to the open data, as an edit in the app
            QVERIFY(other.open(live));
            Store s(&other);
            QVERIFY(!s.create(u"student"_s, { { u"forename"_s, u"Inzwischen"_s }, { u"surname"_s, u"Test"_s } }).isEmpty());
        }));
        QCOMPARE(studentsIn(live, u"Inzwischen"_s), 1);
        QVERIFY(refusedAfter([&] {
            Database other;   // as a sync with another device
            QVERIFY(other.open(live));
            Store s(&other);
            Change c;
            c.origin = u"anderes-geraet"_s;
            c.seq = 1;
            c.time = 1;
            c.entity = u"student"_s;
            c.rowId = u"von-woanders"_s;
            c.fields = { { u"forename"_s, u"Woanders"_s }, { u"surname"_s, u"Test"_s } };
            c.schema = Schema::Version;
            QCOMPARE(s.applyRemote({ c }), 1);
        }));
        QCOMPARE(studentsIn(live, u"Woanders"_s), 1);
        QVERIFY(refusedAfter([&] { app->cancelReplace(AppController::ReplaceBy::Wifi); }));
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 1);

        // From its own hold: the loaded data are the data now, with a safety copy before
        QVERIFY(makeLoaded(loaded));
        bool finished = false, plainRefused = false, replaced = false;
        QVERIFY(inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
            plainRefused = !app->replaceWithEmpty();   // not past the hold from outside
            replaced = app->replaceWithLoadedFromHeldWork(loaded, app->beginReplace(AppController::ReplaceBy::Wifi));
            finished = true;
        }));
        QVERIFY(waitUntil([&] { return finished; }));
        QVERIFY(plainRefused);
        QVERIFY(replaced);
        QCOMPARE(studentsIn(live, u"Geladen"_s), 1);
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 0);
        QVERIFY(!app->awaitingSync());   // already the folder's
        QVERIFY(!QFileInfo::exists(loaded));
        QVERIFY(!QDir(QDir(temp.path()).filePath(u"backups"_s)).entryList({ u"before-sync*"_s }, QDir::Files).isEmpty());
        QVERIFY(!app->syncRunning());
    }

    void replaceOnlyFromTheWorkThatHolds()
    {
        // OP-70: one hold is not enough, it must be the caller's own – here somebody else's
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        const QString live = app->databasePath();
        const QString loaded = QDir(temp.path()).filePath(u"work/from-folder.db"_s);
        QVERIFY(makeLoaded(loaded));
        app->beginSync();   // a sync of somebody else
        QVERIFY(!app->replaceWithLoadedFromHeldWork(loaded, app->beginReplace(AppController::ReplaceBy::Wifi)));
        app->endSync();
        QCOMPARE(studentsIn(live, u"Produktiv"_s), 1);
    }

    void replaceBesideOtherWorkSaysSo()
    {
        // The data are loaded, but another sync holds them just then: nothing is replaced, and
        // the caller hears that something was going on ("Failed" has a message of its own already)
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        const QString loaded = QDir(temp.path()).filePath(u"work/from-folder.db"_s);
        QVERIFY(makeLoaded(loaded));
        QSignalSpy told(app.get(), &AppController::takeOverFailed);
        bool finished = false;
        AppController::Replaced result = AppController::Replaced::Yes;
        QVERIFY(inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
            app->beginSync();   // the sync of another device
            result = app->replaceWithLoaded(loaded, app->beginReplace(AppController::ReplaceBy::Wifi));
            app->endSync();
            finished = true;
        }));
        QVERIFY(waitUntil([&] { return finished; }));
        QCOMPARE(told.count(), 0);
        QVERIFY(result == AppController::Replaced::Changed);
        QCOMPARE(studentsIn(app->databasePath(), u"Produktiv"_s), 1);
    }

    void replaceRefusedInTheTestMode()
    {
        // OP-77: never the sample data, whoever asks
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QVERIFY(app->setTestMode(true));
        QVERIFY(waitUntil([&] { return app->testMode() && !app->busy(); }));
        const QString loaded = QDir(temp.path()).filePath(u"work/from-folder.db"_s);
        QVERIFY(makeLoaded(loaded));
        bool finished = false, refused = false;
        QVERIFY(inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) {
            refused = !app->replaceWithLoadedFromHeldWork(loaded, app->beginReplace(AppController::ReplaceBy::Wifi));
            finished = true;
        }));
        QVERIFY(waitUntil([&] { return finished; }));
        QVERIFY(refused);
        QCOMPARE(studentsIn(app->databasePath(), u"Geladen"_s), 0);
    }

    void aWorkerThatNeverRunsHoldsNothing()
    {
        // OP-64: the thread seems to run, but the work never begins – the data are let go and a
        // late start does not do the work after all
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        hangWorkerStartForTests() = true;
        bool done = false;
        QVERIFY(!inWorker<int>(app.get(), app.get(), [] { return 1; }, [&](int) { done = true; }));
        hangWorkerStartForTests() = false;
        QVERIFY(!app->syncRunning());
        QVERIFY(!done);
    }

    void aThreadThatCannotStartIsToldAtOnce()
    {
        // No thread left: the start says so itself, the window does not stand still meanwhile
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        refuseWorkerStartForTests() = true;
        QElapsedTimer took;
        took.start();
        QVERIFY(!inWorker<int>(app.get(), app.get(), [] { return 1; }, [](int) {}));
        refuseWorkerStartForTests() = false;
        QVERIFY2(took.elapsed() < 2000, qPrintable(QString::number(took.elapsed())));
        QVERIFY(!app->syncRunning());
    }

    void preparationsFromBeforeTheUpdateAreRecognized()
    {
        // "Vorbereiten" of the version before (phase 3) wrote the marks, but not that the lesson
        // is only prepared. Those are taken for preparations once, when the sample data open for
        // the first time with this version; a lesson saved in the window without a note later on
        // is not, nor one with a note or a closed one
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QVERIFY(makeProductive(temp.path()).ok);
        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        auto data = std::make_unique<DataService>(app->store(), nullptr);
        const auto ready = [&] { return app->testMode() && !app->busy() && app->database()->isOpen(); };
        const auto again = [&] {
            app->setTestMode(false);
            if (!waitUntil([&] { return !app->testMode() && !app->busy(); }))
                return false;
            app->setTestMode(true);
            return waitUntil(ready);
        };
        app->setTestMode(true);
        QVERIFY(waitUntil(ready));
        QString student, m;
        QVERIFY(findDemoStudent(*data, &student, &m));
        const QString task = data->savePracticeTask(student, m, {}, u"Menuett"_s, {});
        QVERIFY(!task.isEmpty());
        const auto preparation = [&](const QString &entry) {
            return app->store()->get(u"lesson_entry"_s, entry).value(u"preparation"_s).toString();
        };
        const QString later = Clock::today().addDays(28).toString(Qt::ISODate);
        const QString evenLater = Clock::today().addDays(35).toString(Qt::ISODate);
        QVERIFY(data->savePracticePreparation(m, later, { task }, QString()));
        QVERIFY(data->savePracticePreparation(m, evenLater, { task }, QString()));
        const QString old = data->practiceLesson(m, later).value(u"entry_id"_s).toString();
        const QString noted = data->practiceLesson(m, evenLater).value(u"entry_id"_s).toString();
        const QString note = data->addNote(m, evenLater, u"Notiz"_s, false);
        // As the version before left them
        QVERIFY(app->store()->update(u"lesson_entry"_s, old, { { u"preparation"_s, QString() } }));
        QVERIFY(app->store()->update(u"lesson_entry"_s, noted, { { u"preparation"_s, QString() }, { u"note_id"_s, note },
                                                                         { u"dran"_s, u"[\"%1\"]"_s.arg(task) } }));
        // Today or before, without a note, a tick or a closing: it may have been held and saved
        // (a task added or paused). Not told apart, so left a lesson (review round 2, all three)
        QHash<QString, QString> begun;
        for (const int back : { 0, 1, 21 }) {
            const QString on = Clock::today().addDays(-back).toString(Qt::ISODate);
            begun.insert(on, app->store()->create(u"lesson_entry"_s, { { u"card_id"_s, app->store()->get(u"lesson_entry"_s, old).value(u"card_id"_s) },
                                                                       { u"date"_s, on }, { u"state"_s, 0 }, { u"preparation"_s, QString() },
                                                                       { u"dran"_s, u"[\"%1\"]"_s.arg(task) } }));
        }
        // Prepared, then ticked in the lesson window without a note: a lesson that was held
        const QString heldOn = Clock::today().addDays(-7).toString(Qt::ISODate);
        const QString held = app->store()->create(u"lesson_entry"_s, { { u"card_id"_s, app->store()->get(u"lesson_entry"_s, old).value(u"card_id"_s) },
                                                                       { u"date"_s, heldOn }, { u"state"_s, 0 }, { u"preparation"_s, QString() },
                                                                       { u"dran"_s, u"[\"%1\"]"_s.arg(task) } });
        QVERIFY(!app->store()->create(u"task_point"_s, { { u"task_id"_s, task }, { u"text"_s, u"Takt 1"_s }, { u"done_on"_s, heldOn } }).isEmpty());
        // The same with a task finished there, and no point
        const QString doneOn = Clock::today().addDays(-14).toString(Qt::ISODate);
        const QString finished = app->store()->create(u"lesson_entry"_s, { { u"card_id"_s, app->store()->get(u"lesson_entry"_s, old).value(u"card_id"_s) },
                                                                           { u"date"_s, doneOn }, { u"state"_s, 0 }, { u"preparation"_s, QString() },
                                                                           { u"dran"_s, u"[\"%1\"]"_s.arg(task) } });
        const QString scale = data->savePracticeTask(student, m, {}, u"Tonleiter"_s, {});
        QVERIFY(app->store()->update(u"practice_task"_s, scale, { { u"state"_s, 2 }, { u"finished"_s, doneOn } }));
        QVERIFY(app->database()->setMeta(u"preparations_marked"_s, QString()));
        QCOMPARE(data->practicePreparations(m).size(), 0);
        QVERIFY(again());
        QCOMPARE(preparation(old), u"prepared"_s);
        QCOMPARE(preparation(noted), QString());
        QCOMPARE(preparation(held), QString());
        QCOMPARE(preparation(finished), QString());
        QCOMPARE(data->practicePreparations(m).size(), 1);
        for (const QString &on : begun.keys()) {
            QVERIFY(data->discardPreparation(m, on, QString()));
            const QVariantMap row = app->store()->get(u"lesson_entry"_s, begun.value(on));
            const QStringList kept { row.value(u"preparation"_s).toString(), row.value(u"state"_s).toString(), row.value(u"date"_s).toString() };
            QCOMPARE(kept, (QStringList { QString(), u"0"_s, on }));
        }
        // Only once: saved in the lesson window without a note, it stays a lesson written down
        QVERIFY(!data->savePracticeLesson(student, m, later, { { u"tasks"_s, QVariantList() }, { u"due"_s, QStringList { task } },
                                                               { u"baseDue"_s, QStringList { task } } }, {}, false).isEmpty());
        QCOMPARE(preparation(old), QString());
        QVERIFY(again());
        const QString afterwards = preparation(old);
        QCOMPARE(afterwards, QString());
    }

    void incompatibleTestDatabaseIsRejected()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const ProductiveData productive = makeProductive(temp.path());
        QVERIFY(productive.ok);
        const QString testPath = QDir(temp.path()).filePath(u"testmode/qupil.db"_s);
        QDir().mkpath(QDir(temp.path()).filePath(u"testmode"_s));
        {
            Database raw;
            QVERIFY(raw.open(testPath));
            QCOMPARE(raw.schemaVersion(), 8);
            QSqlQuery q(raw.connection());
            QVERIFY(q.exec(u"ALTER TABLE student_archive ADD COLUMN internal_content TEXT NOT NULL DEFAULT ''"_s));
            QVERIFY(q.exec(u"ALTER TABLE student_archive ADD COLUMN format_version INTEGER NOT NULL DEFAULT 0"_s));
            QVERIFY(q.exec(u"ALTER TABLE change_log ADD COLUMN schema INTEGER NOT NULL DEFAULT -1"_s));
            QVERIFY(q.exec(u"UPDATE meta SET value = '9' WHERE key = 'schema_version'"_s));
        }
        QCOMPARE(Database::schemaVersionOf(testPath), 9);
        const QByteArray before = readAll(testPath);

        auto app = std::make_unique<AppController>(temp.path(), nullptr);
        QCOMPARE(app->phase(), AppController::Ready);
        app->setTestMode(true);
        QVERIFY(!app->testMode());
        QVERIFY(!app->testModeError().isEmpty());
        QVERIFY(QFileInfo::exists(testPath));
        QCOMPARE(readAll(testPath), before);
        QCOMPARE(app->databasePath(), QDir(temp.path()).filePath(u"qupil.db"_s));
    }
};

QTEST_MAIN(TestTestMode)
#include "tst_testmode.moc"
