// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

// The acceptance cases of the task concept (§7.1 … §7.15, invariants I-01 … I-29) against
// the schema-9 model (docs/tasks-model.md). Written before the model (guidelines, rule 2).
// Invented data only.

#ifndef _WIN32
#include <unistd.h>
#endif
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <algorithm>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

#include "DataService.h"
#include "Database.h"
#include "Practice.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace Qupil {
//! Test access to the guarded schema-9 path, exactly as test mode opens it
class DatabaseTestAccess
{
public:
    //! Schema 9 at any path, for these tests (the app opens only its test-mode folder)
    static bool openTestMode(Database &db, const QString &path, QString *error) { return db.openInternal(path, 9, true, error); }
    static bool openTestModeFolder(Database &db, const QString &path, QString *error)
    {
        return db.openTestModeDatabase(path, error);
    }
};
} // namespace Qupil

using namespace Qupil;

class TestPractice : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Database *m_db = nullptr;
    Store *m_store = nullptr;
    DataService *m_data = nullptr;
    Practice *m_practice = nullptr;

    QString addStudent(const QString &forename)
    {
        return m_store->create(u"student"_s, { { u"forename"_s, forename }, { u"surname"_s, u"Beispiel"_s } });
    }
    QString addLessonRecord(int kind, int weekday)
    {
        return m_store->create(u"lesson"_s, { { u"kind"_s, kind }, { u"weekday"_s, weekday }, { u"start_time"_s, u"15:00"_s },
                                              { u"end_time"_s, u"15:45"_s } });
    }
    QString join(const QString &lesson, const QString &student)
    {
        return m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
                                                  { u"start_date"_s, u"2026-09-01"_s } });
    }
    //! A single lesson of a new student: its card
    QString singleCard(const QString &name, QString *student = nullptr, QString *membership = nullptr)
    {
        const QString s = addStudent(name);
        const QString m = join(addLessonRecord(1, 0), s);
        if (student)
            *student = s;
        if (membership)
            *membership = m;
        return m_practice->ensureCard(m);
    }
    QString couple(const QString &student)
    {
        return m_store->create(u"coupling"_s, { { u"student_id"_s, student }, { u"server"_s, u"https://cloud.example.org"_s },
                                                { u"share_id"_s, u"7"_s }, { u"token"_s, u"TOKEN"_s } });
    }
    static QDateTime at(const QString &day) { return QDateTime(QDate::fromString(day, Qt::ISODate), QTime(16, 0)); }
    //! The held lesson of a card on a day, closed
    QStringList hold(const QString &card, const QString &day)
    {
        return m_practice->closeLesson(m_practice->addLesson(card, day), at(day));
    }
    static QVariantMap find(const QVariantList &list, const QString &id)
    {
        for (const QVariant &v : list)
            if (v.toMap().value(u"id"_s).toString() == id)
                return v.toMap();
        return {};
    }
    static QVariantList tasksOf(const QVariantMap &state) { return state.value(u"tasks"_s).toList(); }
    static QVariantList pointsOf(const QVariantMap &task) { return task.value(u"points"_s).toList(); }

private slots:
    void init()
    {
        delete m_practice;
        delete m_data;
        delete m_store;
        delete m_db;
        QFile::remove(m_dir.filePath(u"practice.db"_s));
        m_db = new Database;
        QString error;
        QVERIFY2(DatabaseTestAccess::openTestMode(*m_db, m_dir.filePath(u"practice.db"_s), &error), qPrintable(error));
        m_store = new Store(m_db);
        m_data = new DataService(m_store, nullptr);
        m_practice = new Practice(m_data);
        QVERIFY(m_practice->available());
    }
    void cleanupTestCase()
    {
        delete m_practice;
        delete m_data;
        delete m_store;
        delete m_db;
    }

    void productiveSchemaDoesNothing()
    {
        // Schema 8 (real data): the model is not there, nothing is written
        delete m_practice;   // one DataService at a time
        m_practice = nullptr;
        delete m_data;
        m_data = nullptr;
        Database db;
        QVERIFY(db.open(m_dir.filePath(u"productive.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        Practice practice(&data);
        QVERIFY(!practice.available());
        const QString s = store.create(u"student"_s, { { u"forename"_s, u"Ida"_s } });
        const QString m = store.create(u"membership"_s, { { u"lesson_id"_s, store.create(u"lesson"_s, { { u"kind"_s, 1 } }) },
                                                          { u"student_id"_s, s } });
        QVERIFY(practice.ensureCard(m).isEmpty());
        QVERIFY(practice.addTask(u"card"_s, s, u"Aufgabe"_s).isEmpty());
        QVERIFY(!db.connection().tables().contains(u"lesson_card"_s));
    }

    void cardsAreTheSameOnEveryDevice()
    {
        // Two devices make the card of the same lesson independently: the same id (UUIDv5),
        // so the sync merges instead of making two
        QString student, membership;
        const QString card = singleCard(u"Jonas"_s, &student, &membership);
        QVERIFY(!card.isEmpty());
        QCOMPARE(m_practice->ensureCard(membership), card);   // made once
        QCOMPARE(m_practice->cardOf(membership), card);
        const QString lesson = m_store->get(u"membership"_s, membership).value(u"lesson_id"_s).toString();
        delete m_practice;   // one DataService at a time: now the other device
        m_practice = nullptr;
        delete m_data;
        m_data = nullptr;
        Database other;
        QVERIFY(DatabaseTestAccess::openTestMode(other, m_dir.filePath(u"other.db"_s), nullptr));
        Store otherStore(&other);
        DataService otherData(&otherStore, nullptr);
        Practice otherPractice(&otherData);
        // The same lesson on the other device, as the sync brings it (same ids)
        QSqlQuery q(other.connection());
        QVERIFY(q.exec(u"INSERT INTO lesson (id, kind) VALUES ('%1', 1)"_s.arg(lesson)));
        QVERIFY(q.exec(u"INSERT INTO membership (id, lesson_id, student_id) VALUES ('%1', '%2', '%3')"_s.arg(membership, lesson, student)));
        QCOMPARE(otherPractice.ensureCard(membership), card);
    }

    void testModeOpensOnlyItsFolder()
    {
        // Review (all three reviewers): the schema-9 opening takes only a database in a
        // "testmode" folder; real data elsewhere is refused and left untouched
        const QString real = m_dir.filePath(u"real/qupil.db"_s);
        QDir().mkpath(QFileInfo(real).absolutePath());
        {
            Database db;
            QVERIFY(db.open(real));
            Store store(&db);
            QVERIFY(!store.create(u"student"_s, { { u"forename"_s, u"Erfunden"_s } }).isEmpty());
        }
        QFile before(real);
        QVERIFY(before.open(QIODevice::ReadOnly));
        const QByteArray content = before.readAll();
        before.close();
        Database db;
        QString error;
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, real, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(Database::schemaVersionOf(real), 8);
        QFile after(real);
        QVERIFY(after.open(QIODevice::ReadOnly));
        QCOMPARE(after.readAll(), content);
        const QString sample = m_dir.filePath(u"testmode/qupil.db"_s);
        QDir().mkpath(QFileInfo(sample).absolutePath());
        Database test;
        QVERIFY2(DatabaseTestAccess::openTestModeFolder(test, sample, &error), qPrintable(error));
        QCOMPARE(test.schemaVersion(), 9);
    }

    void testModeRefusesALinkToRealData()
    {
        // Fix round (ChatGPT, SubQ Savant): a "testmode/qupil.db" that is a link to the real
        // database is refused; the real file stays as it is
#ifdef Q_OS_WIN
        QSKIP("symbolic links need extra rights on Windows");
#else
        const QString real = m_dir.filePath(u"real-linked/qupil.db"_s);
        QDir().mkpath(QFileInfo(real).absolutePath());
        {
            Database db;
            QVERIFY(db.open(real));
        }
        const QString link = m_dir.filePath(u"linked/testmode/qupil.db"_s);
        QDir().mkpath(QFileInfo(link).absolutePath());
        QVERIFY(QFile::link(real, link));
        Database db;
        QString error;
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, link, &error));
        QCOMPARE(Database::schemaVersionOf(real), 8);
        // A test-mode folder that is itself a link elsewhere is refused too
        const QString elsewhere = m_dir.filePath(u"elsewhere"_s);
        QDir().mkpath(elsewhere);
        const QString linkedFolder = m_dir.filePath(u"linked2/testmode"_s);
        QDir().mkpath(m_dir.filePath(u"linked2"_s));
        QVERIFY(QFile::link(elsewhere, linkedFolder));
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, linkedFolder + u"/qupil.db"_s, &error));
        // Mini round (ChatGPT): a test-mode folder that is a link to another folder named
        // "testmode" holding real data is refused, and the data stays as it is
        const QString outside = m_dir.filePath(u"outside/testmode/qupil.db"_s);
        QDir().mkpath(QFileInfo(outside).absolutePath());
        {
            Database real8;
            QVERIFY(real8.open(outside));
        }
        QFile outsideFile(outside);
        QVERIFY(outsideFile.open(QIODevice::ReadOnly));
        const QByteArray outsideContent = outsideFile.readAll();
        outsideFile.close();
        QDir().mkpath(m_dir.filePath(u"linked3"_s));
        QVERIFY(QFile::link(QFileInfo(outside).absolutePath(), m_dir.filePath(u"linked3/testmode"_s)));
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, m_dir.filePath(u"linked3/testmode/qupil.db"_s), &error));
        QCOMPARE(Database::schemaVersionOf(outside), 8);
        QVERIFY(outsideFile.open(QIODevice::ReadOnly));
        QCOMPARE(outsideFile.readAll(), outsideContent);
        outsideFile.close();
        // Self-check, opponent's view: a hard link to the real database, a linked companion file
        // ("-wal") and a path with ".." are refused as well
        const QString hard = m_dir.filePath(u"hard/testmode/qupil.db"_s);
        QDir().mkpath(QFileInfo(hard).absolutePath());
        QCOMPARE(::link(QFile::encodeName(outside).constData(), QFile::encodeName(hard).constData()), 0);
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, hard, &error));
        QCOMPARE(Database::schemaVersionOf(outside), 8);
        const QString companion = m_dir.filePath(u"companion/testmode/qupil.db"_s);
        QDir().mkpath(QFileInfo(companion).absolutePath());
        QVERIFY(QFile::link(outside + u"-wal"_s, companion + u"-wal"_s));
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, companion, &error));
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, m_dir.filePath(u"outside/testmode/../qupil.db"_s), &error));
        QCOMPARE(Database::schemaVersionOf(outside), 8);
        // Review (ChatGPT): a linked folder inside testmode plus ".." – the path that is checked
        // must be the path that is opened. Any ".." is refused, and only "qupil.db" opens
        const QString realData = m_dir.filePath(u"real-data/qupil.db"_s);
        QDir().mkpath(m_dir.filePath(u"real-data/sub"_s));
        {
            Database real8;
            QVERIFY(real8.open(realData));
        }
        QDir().mkpath(m_dir.filePath(u"app/testmode"_s));
        QVERIFY(QFile::link(m_dir.filePath(u"real-data/sub"_s), m_dir.filePath(u"app/testmode/alias"_s)));
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, m_dir.filePath(u"app/testmode/alias/../qupil.db"_s), &error));
        QCOMPARE(Database::schemaVersionOf(realData), 8);
        QVERIFY(!QFileInfo::exists(m_dir.filePath(u"app/testmode/qupil.db"_s)));   // nothing opened elsewhere either
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, m_dir.filePath(u"app/testmode/other.db"_s), &error));
        QVERIFY(!DatabaseTestAccess::openTestModeFolder(db, m_dir.filePath(u"app/testmode/./sub/../qupil.db"_s), &error));
#endif
    }

    void cardDeletedElsewhereIsNotWrittenToTheLesson()
    {
        // Review (DeepSeek): a lesson without a card whose card was deleted on another device
        // keeps no reference to the deleted card
        QString student, membership;
        const QString card = singleCard(u"Ida"_s, &student, &membership);
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"UPDATE membership SET card_id = '' WHERE id = '%1'"_s.arg(membership)));
        QVERIFY(m_store->remove(u"lesson_card"_s, card));
        QVERIFY(m_practice->ensureCard(membership).isEmpty());
        QVERIFY(m_store->get(u"membership"_s, membership).value(u"card_id"_s).toString().isEmpty());
    }

    void tasksOnlyForStudentsOfTheCard()
    {
        // Review (DeepSeek): a task belongs to a student of the card
        QString mia, ida;
        const QString card = singleCard(u"Mia"_s, &mia);
        singleCard(u"Ida"_s, &ida);
        QVERIFY(m_practice->addTask(card, ida, u"Fremd"_s).isEmpty());
        QVERIFY(!m_practice->addTask(card, mia, u"Eigen"_s).isEmpty());
    }

    void noRoundWithoutATaskGiven()
    {
        // Review (DeepSeek, SubQ Savant): a closing with nothing given now (only planned or
        // paused tasks) records the lesson but makes no empty round
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Später"_s, Practice::Practise, Practice::Planned);
        const QString closed = hold(card, u"2026-11-03"_s).value(0);
        QVERIFY(!closed.isEmpty());
        QCOMPARE(m_practice->closing(closed).value(u"new_round"_s).toInt(), 0);
        QVERIFY(m_practice->activeRound(mia, card).isEmpty());
    }

    void deletedCardIsNotUsed()
    {
        // A card deleted on another device (a tombstone from the sync) is not handed out again
        QString student, membership;
        const QString card = singleCard(u"Ida"_s, &student, &membership);
        QVERIFY(m_store->remove(u"lesson_card"_s, card));
        QVERIFY(m_practice->ensureCard(membership).isEmpty());
        QVERIFY(m_practice->cardOf(membership).isEmpty());
        QVERIFY(m_practice->addTask(card, student, u"Aufgabe"_s).isEmpty());
    }

    void jonasThreeRounds()
    {
        // §7.1: one long task, points ticked one by one, three rounds; nothing copied, history kept
        QString jonas;
        const QString card = singleCard(u"Jonas"_s, &jonas);
        QVERIFY(m_practice->tasksEnabled(card));   // a new card: "Aufgaben verwenden" on
        const QString mozart = m_practice->addTask(card, jonas, u"Mozart: Violinkonzert D-Dur KV 211, 1. Satz"_s);
        const QString finger = m_practice->addPoint(mozart, u"Fingersätze machen"_s);
        const QString intonation = m_practice->addPoint(mozart, u"Intonation verbessern"_s);
        const QString bars1 = m_practice->addPoint(mozart, u"Takt 1–10 üben"_s);
        QVERIFY(!mozart.isEmpty() && !finger.isEmpty() && !intonation.isEmpty() && !bars1.isEmpty());

        const QStringList first = hold(card, u"2026-11-03"_s);
        QCOMPARE(first.size(), 1);
        QVariantMap c1 = m_practice->closing(first.first());
        QCOMPARE(c1.value(u"new_round"_s).toInt(), 1);
        QCOMPARE(c1.value(u"predecessor"_s).toString(), QString());
        QCOMPARE(pointsOf(find(tasksOf(c1.value(u"public_state"_s).toMap()), mozart)).size(), 3);
        QCOMPARE(m_practice->point(finger).value(u"published_in"_s).toString(), first.first());

        QVERIFY(m_practice->tickPoint(finger, u"2026-11-10"_s));
        const QStringList second = hold(card, u"2026-11-10"_s);
        QCOMPARE(second.size(), 1);
        const QVariantMap c2 = m_practice->closing(second.first());
        QCOMPARE(c2.value(u"predecessor"_s).toString(), first.first());
        QCOMPARE(find(pointsOf(find(tasksOf(c2.value(u"public_state"_s).toMap()), mozart)), finger).value(u"done_on"_s).toString(),
                 u"2026-11-10"_s);

        QVERIFY(m_practice->tickPoint(bars1, u"2026-11-17"_s));
        const QString bars2 = m_practice->addPoint(mozart, u"Takt 11–20 üben"_s);
        const QString bow = m_practice->addPoint(mozart, u"Bogentechnik beachten"_s);
        QVERIFY(m_practice->point(bars2).value(u"published_in"_s).toString().isEmpty());   // a draft until closed
        const QStringList third = hold(card, u"2026-11-17"_s);
        QCOMPARE(third.size(), 1);
        const QVariantList points3 = pointsOf(find(tasksOf(m_practice->closing(third.first()).value(u"public_state"_s).toMap()), mozart));
        QCOMPARE(points3.size(), 5);   // ticked points stay, the new ones are new points
        QCOMPARE(find(points3, intonation).value(u"text"_s).toString(), u"Intonation verbessern"_s);   // the same point, not a copy

        // The past is not rewritten: on 10.11 the new points did not exist, and "Fingersätze"
        // was still open on 03.11
        const QVariantList points2 = pointsOf(find(tasksOf(m_practice->closing(second.first()).value(u"public_state"_s).toMap()), mozart));
        QVERIFY(find(points2, bars2).isEmpty() && find(points2, bow).isEmpty());
        c1 = m_practice->closing(first.first());
        QVERIFY(find(pointsOf(find(tasksOf(c1.value(u"public_state"_s).toMap()), mozart)), finger).value(u"done_on"_s).toString().isEmpty());
        QCOMPARE(m_practice->closings(jonas, card).size(), 3);

        // The feedback belongs to its round; a later round does not take it over
        QVERIFY(m_practice->recordFeedback(mozart, jonas, first.first(), 3, 2, false, 1000));
        QVERIFY(m_practice->recordFeedback(mozart, jonas, second.first(), 2, 3, false, 2000));
        const QVariantList answers = m_practice->feedback(mozart, jonas);
        QCOMPARE(answers.size(), 2);
        QCOMPARE(answers.first().toMap().value(u"round"_s).toString(), first.first());
        QCOMPARE(answers.first().toMap().value(u"practised"_s).toInt(), 3);

        // After the work is finished, the same piece gets a new task (I-03)
        QVERIFY(m_practice->setTaskState(mozart, Practice::Finished));
        const QString again = m_practice->addTask(card, jonas, u"Mozart: Violinkonzert D-Dur KV 211, 1. Satz"_s);
        QVERIFY(!again.isEmpty() && again != mozart);
    }

    void teacherOrderCountsAndStaysInTheHistory()
    {
        // I-14, §7.2: the teacher's order of tasks and points is the student's order and stays
        // reconstructible for every closing
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString a = m_practice->addTask(card, mia, u"A"_s);
        const QString b = m_practice->addTask(card, mia, u"B"_s);
        const QString p1 = m_practice->addPoint(a, u"eins"_s);
        const QString p2 = m_practice->addPoint(a, u"zwei"_s);
        const QString first = hold(card, u"2026-11-03"_s).value(0);
        QVERIFY(m_practice->moveTask(b, -1));    // B before A
        QVERIFY(m_practice->movePoint(p2, -1));  // "zwei" before "eins"
        const QString second = hold(card, u"2026-11-10"_s).value(0);
        const auto order = [this](const QString &closingId) {
            QStringList ids;
            for (const QVariant &v : tasksOf(m_practice->closing(closingId).value(u"public_state"_s).toMap()))
                ids << v.toMap().value(u"id"_s).toString();
            return ids;
        };
        const auto pointOrder = [this, a](const QString &closingId) {
            QStringList ids;
            for (const QVariant &v : pointsOf(find(tasksOf(m_practice->closing(closingId).value(u"public_state"_s).toMap()), a)))
                ids << v.toMap().value(u"id"_s).toString();
            return ids;
        };
        QCOMPARE(order(first), (QStringList { a, b }));
        QCOMPARE(order(second), (QStringList { b, a }));
        QCOMPARE(pointOrder(first), (QStringList { p1, p2 }));
        QCOMPARE(pointOrder(second), (QStringList { p2, p1 }));
        QVERIFY(!m_practice->moveTask(b, -1));   // already first
    }

    void closingsCannotBeChangedOrDeleted()
    {
        // Roadmap §5.2: a closing is never changed after it was made – not through the general
        // store, not by deleting it, not by creating it again, not by a change from another device
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Menuett"_s);
        const QString closed = hold(card, u"2026-11-03"_s).value(0);
        const QVariantMap before = m_store->get(u"lesson_close"_s, closed);
        QVERIFY(!before.isEmpty());

        QVERIFY(!m_store->update(u"lesson_close"_s, closed, { { u"public_state"_s, u"{}"_s } }));
        QVERIFY(!m_store->remove(u"lesson_close"_s, closed));
        QVERIFY(m_store->create(u"lesson_close"_s, { { u"id"_s, closed }, { u"card_id"_s, card }, { u"student_id"_s, mia },
                                                     { u"public_state"_s, u"{}"_s } })
                    .isEmpty());
        const Change remote { u"device-other"_s, 1, m_db->clock().now() + 100000, u"lesson_close"_s, closed,
                              { { u"public_state"_s, u"{}"_s } } };
        QVERIFY(m_store->applyRemote({ remote }) >= 0);
        QCOMPARE(m_store->get(u"lesson_close"_s, closed), before);
        QCOMPARE(m_practice->currentState(mia, card), m_practice->closing(closed).value(u"public_state"_s).toMap());
        // The change is still kept for relaying to other devices
        QCOMPARE(m_store->changesOf(u"device-other"_s, 0).size(), 1);
    }

    void closingsGoOnlyWithTheirStudent()
    {
        // Deleting a student (archive and delete, phase 5) must be able to remove the closings:
        // only through the explicit path, only one way, never changing their content; another
        // device's deletion arrives the same way, an undelete never
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Menuett"_s);
        const QString closed = hold(card, u"2026-11-03"_s).value(0);
        const QString other = hold(card, u"2026-11-10"_s).value(0);
        const QVariantMap before = m_store->get(u"lesson_close"_s, closed);
        QVERIFY(m_store->retire(u"lesson_close"_s, closed));
        QVariantMap after = m_store->get(u"lesson_close"_s, closed);
        QCOMPARE(after.value(u"deleted"_s).toInt(), 1);
        after.insert(u"deleted"_s, 0);
        QCOMPARE(after, before);   // nothing else changed
        QVERIFY(!m_store->update(u"lesson_close"_s, closed, { { u"deleted"_s, 0 } }));   // no way back
        const qint64 later = m_db->clock().now() + 100000;
        QVERIFY(m_store->applyRemote({ Change { u"device-other"_s, 1, later, u"lesson_close"_s, closed, { { u"deleted"_s, 0 } } },
                                       Change { u"device-other"_s, 2, later + 1, u"lesson_close"_s, other,
                                                { { u"deleted"_s, 1 }, { u"public_state"_s, u"{}"_s } } } })
                >= 0);
        QCOMPARE(m_store->get(u"lesson_close"_s, closed).value(u"deleted"_s).toInt(), 1);   // stays deleted
        QCOMPARE(m_store->get(u"lesson_close"_s, other).value(u"deleted"_s).toInt(), 1);    // the deletion arrives
        QVERIFY(m_store->get(u"lesson_close"_s, other).value(u"public_state"_s).toString() != u"{}"_s);   // content kept
        QVERIFY(!m_store->retire(u"student"_s, mia));   // the explicit path is for records that never change
    }

    void closingAgainMakesNothing()
    {
        // I-09: closing the same lesson again makes no second round
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Tonleiter G-Dur"_s);
        const QString entry = m_practice->addLesson(card, u"2026-11-04"_s);
        QCOMPARE(m_practice->closeLesson(entry, at(u"2026-11-04"_s)).size(), 1);
        QVERIFY(m_practice->closeLesson(entry, at(u"2026-11-04"_s)).isEmpty());
        QCOMPARE(m_practice->closings(mia, card).size(), 1);
    }

    void correctionKeepsTheOriginal()
    {
        // §7.8: a forgotten point, a typo and a point given by mistake, after the closing
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString typo = m_practice->addPoint(t, u"Tkat 5 langsam"_s);
        const QString wrong = m_practice->addPoint(t, u"Vibrato"_s);
        const QString original = hold(card, u"2026-11-04"_s).value(0);
        QVERIFY(!original.isEmpty());
        QVERIFY(m_practice->setPointText(typo, u"Takt 5 langsam"_s));
        QVERIFY(m_practice->removePoint(wrong));
        const QString forgotten = m_practice->addPoint(t, u"Auftakt zählen"_s);
        const QString idea = m_practice->addPoint(t, u"Mit Metronom 80"_s);   // a new idea for next week
        const QString corrected = m_practice->correct(mia, card, at(u"2026-11-05"_s), { forgotten });
        QVERIFY(!corrected.isEmpty());
        const QVariantMap c = m_practice->closing(corrected);
        QCOMPARE(c.value(u"kind"_s).toInt(), int(Practice::Correction));
        QCOMPARE(c.value(u"new_round"_s).toInt(), 0);   // no new round, no second reset
        QCOMPARE(c.value(u"predecessor"_s).toString(), original);
        QVERIFY(!find(pointsOf(find(tasksOf(m_practice->currentState(mia, card)), t)), forgotten).isEmpty());
        // A1: only what the teacher marks as really given; the new idea waits for the next closing
        QVERIFY(find(pointsOf(find(tasksOf(m_practice->currentState(mia, card)), t)), idea).isEmpty());
        QVERIFY(m_practice->point(idea).value(u"published_in"_s).toString().isEmpty());
        QCOMPARE(m_practice->point(forgotten).value(u"published_in"_s).toString(), corrected);
        // The original as given stays
        const QVariantList given = pointsOf(find(tasksOf(m_practice->closing(original).value(u"public_state"_s).toMap()), t));
        QCOMPARE(find(given, typo).value(u"text"_s).toString(), u"Tkat 5 langsam"_s);
        QVERIFY(!find(given, wrong).isEmpty());
        // Nothing changed since: no second correction
        QVERIFY(m_practice->correct(mia, card, at(u"2026-11-06"_s)).isEmpty());
    }

    void correctionAddsAForgottenTaskOnlyWhenChosen()
    {
        // Review (SubQ Savant), A1: a whole task really given but not entered can be added by
        // correction; a task that came later cannot; a task given by mistake can be withdrawn;
        // the order stays the order as given
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString a = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString b = m_practice->addTask(card, mia, u"Etüde"_s);
        const QString wrong = m_practice->addTask(card, mia, u"Vibrato"_s);
        const QString original = hold(card, u"2026-11-04"_s).value(0);
        QVERIFY(m_practice->moveTask(b, -1));   // reordered for next week: B before A
        QVERIFY(m_practice->removeTask(wrong));   // given by mistake
        const QString forgotten = m_practice->addTask(card, mia, u"Tonleiter G-Dur"_s);
        const QString forgottenPoint = m_practice->addPoint(forgotten, u"zwei Oktaven"_s);
        const QString later = m_practice->addTask(card, mia, u"Neues Stück"_s);   // a new idea
        const QString corrected = m_practice->correct(mia, card, at(u"2026-11-05"_s), { forgotten, forgottenPoint });
        QVERIFY(!corrected.isEmpty());
        const QVariantList given = tasksOf(m_practice->closing(corrected).value(u"public_state"_s).toMap());
        QStringList ids;
        for (const QVariant &v : given)
            ids << v.toMap().value(u"id"_s).toString();
        QCOMPARE(ids, (QStringList { a, b, forgotten }));   // as given, the forgotten one added, the wrong one gone
        for (int i = 0; i < given.size(); ++i)
            QCOMPARE(given.at(i).toMap().value(u"position"_s).toInt(), i);   // order and position agree
        QVERIFY(!find(pointsOf(find(given, forgotten)), forgottenPoint).isEmpty());
        QVERIFY(find(given, later).isEmpty());
        QCOMPARE(m_practice->closing(corrected).value(u"new_round"_s).toInt(), 0);
        Q_UNUSED(original)
        // A task of another student or card cannot be slipped in
        QString ida;
        const QString other = singleCard(u"Ida"_s, &ida);
        const QString foreign = m_practice->addTask(other, ida, u"Fremd"_s);
        m_practice->setTaskTitle(a, u"Menuett G-Dur"_s);
        const QString again = m_practice->correct(mia, card, at(u"2026-11-06"_s), { foreign });
        QVERIFY(!again.isEmpty());
        QVERIFY(find(tasksOf(m_practice->closing(again).value(u"public_state"_s).toMap()), foreign).isEmpty());
    }

    void finishedTaskReopensOnlyBeforeItWasShown()
    {
        // B1 (17.12.2026), D-02: finishing by mistake can be undone until a closing has shown the
        // task finished; after that a new main task is needed
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Finished));
        QVERIFY(m_practice->setTaskState(t, Practice::Active));   // a mistake, nothing shown yet
        QVERIFY(m_practice->setTaskState(t, Practice::Finished));
        hold(card, u"2026-11-11"_s);   // now the student saw it finished
        QVERIFY(!m_practice->setTaskState(t, Practice::Active));
        QVERIFY(!m_practice->setTaskState(t, Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Finished));
        // A finished private task that no closing showed can still be reopened
        const QString p = m_practice->addTask(card, mia, u"Notiz"_s, Practice::Practise, Practice::Active, true);
        QVERIFY(m_practice->setTaskState(p, Practice::Finished));
        hold(card, u"2026-11-18"_s);
        QVERIFY(!m_practice->setTaskState(p, Practice::Active));   // the history (internal) shows it finished
    }

    void finishedOnlyInADiscardedVersionDoesNotLock()
    {
        // Fix round (SubQ Savant): B1 looks at the valid chain, not at a version the teacher
        // did not choose
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-04"_s).value(0);
        QVERIFY(m_practice->setTaskState(t, Practice::Finished));
        const QString here = hold(card, u"2026-11-11"_s).value(0);   // shows it finished
        QVariantMap otherState = m_practice->closing(base).value(u"public_state"_s).toMap();
        QVariantList otherTasks = otherState.value(u"tasks"_s).toList();
        QVariantMap first = otherTasks.first().toMap();
        first.insert(u"title"_s, u"Menuett (anderes Gerät)"_s);   // the other device: still active
        otherTasks.replace(0, first);
        otherState.insert(u"tasks"_s, otherTasks);
        const QString there = closingFromOtherDevice(mia, card, base, otherState, u"2026-11-11T17:00:00.000Z"_s);
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(!m_practice->choose(mia, card, there, at(u"2026-11-12"_s)).isEmpty());
        QVERIFY(m_practice->setTaskState(t, Practice::Active));   // the chosen version has it active
        Q_UNUSED(here)
    }

    void finishedInAnOpenConflictLocksUntilTheChoice()
    {
        // Mini round (ChatGPT): while a conflict is open and one version shows the task finished,
        // it is not reopened; choosing the active version allows it, choosing the finished one
        // keeps it locked
        for (const bool chooseActive : { true, false }) {
            QString mia;
            const QString card = singleCard(chooseActive ? u"Mia"_s : u"Ida"_s, &mia);
            const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
            const QString base = hold(card, u"2026-11-04"_s).value(0);
            QVERIFY(m_practice->setTaskState(t, Practice::Finished));
            const QString finishedHere = hold(card, u"2026-11-11"_s).value(0);
            QVariantMap otherState = m_practice->closing(base).value(u"public_state"_s).toMap();
            QVariantList otherTasks = otherState.value(u"tasks"_s).toList();
            QVariantMap first = otherTasks.first().toMap();
            first.insert(u"title"_s, u"Menuett (anderes Gerät)"_s);
            otherTasks.replace(0, first);
            otherState.insert(u"tasks"_s, otherTasks);
            const QString activeThere = closingFromOtherDevice(mia, card, base, otherState, u"2026-11-11T17:00:00.000Z"_s);
            QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
            QVERIFY(!m_practice->setTaskState(t, Practice::Active));   // not before the choice
            QVERIFY(!m_practice->choose(mia, card, chooseActive ? activeThere : finishedHere, at(u"2026-11-12"_s)).isEmpty());
            QCOMPARE(m_practice->setTaskState(t, Practice::Active), chooseActive);
        }
    }

    void choosingTheFinishedVersionFinishesTheTask()
    {
        // Self-check, time "after": the task was reopened here before the other device's closing
        // (showing it finished) arrived; the teacher then chooses that version. The task follows
        // the choice and stays finished (B1), so the next closing does not show it active again
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-04"_s).value(0);
        m_practice->addPoint(t, u"Takt 1–8"_s);
        hold(card, u"2026-11-11"_s);   // here: still active, with a new point
        QVariantMap finishedState = m_practice->closing(base).value(u"public_state"_s).toMap();
        QVariantList list = finishedState.value(u"tasks"_s).toList();
        QVariantMap entry = list.first().toMap();
        entry.insert(u"state"_s, int(Practice::Finished));
        list.replace(0, entry);
        finishedState.insert(u"tasks"_s, list);
        const QString there = closingFromOtherDevice(mia, card, base, finishedState, u"2026-11-11T17:00:00.000Z"_s);
        QVERIFY(!m_practice->choose(mia, card, there, at(u"2026-11-12"_s)).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Finished));
        QVERIFY(!m_practice->setTaskState(t, Practice::Active));
    }

    void choosingAVersionSettlesTheStatesItDecides()
    {
        // Review (ChatGPT): the choice decides the states in which the versions differ; the task
        // follows it without a further step – also at the next closing. A state the teacher set
        // after both closings (neither version has it) stays, except finished (B1). States in
        // which the versions agree are not touched.
        struct Case { int rowAfter; bool chooseFinished; int expected; };
        const QList<Case> cases {
            { Practice::Finished, false, Practice::Active },     // row from the discarded version → the chosen one
            { Practice::Active, true, Practice::Finished },      // chosen finished (B1)
            { Practice::Paused, false, Practice::Paused },       // decided later: stays
            { Practice::Paused, true, Practice::Finished },      // finished wins (B1)
        };
        int n = 0;
        for (const Case &c : cases) {
            QString mia;
            const QString card = singleCard(u"Schüler %1"_s.arg(++n), &mia);
            const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
            const QString other = m_practice->addTask(card, mia, u"Tonleiter"_s);
            const QString base = hold(card, u"2026-11-04"_s).value(0);
            QVERIFY(m_practice->setTaskState(t, Practice::Finished));
            const QString finishedHere = hold(card, u"2026-11-11"_s).value(0);
            QVariantMap otherState = m_practice->closing(base).value(u"public_state"_s).toMap();
            QVariantList otherTasks = otherState.value(u"tasks"_s).toList();
            QVariantMap first = otherTasks.first().toMap();
            first.insert(u"title"_s, u"Menuett (anderes Gerät)"_s);   // still active there
            otherTasks.replace(0, first);
            otherState.insert(u"tasks"_s, otherTasks);
            const QString activeThere = closingFromOtherDevice(mia, card, base, otherState, u"2026-11-11T17:00:00.000Z"_s);
            if (c.rowAfter != Practice::Finished) {   // the row as it stands when the teacher chooses
                QSqlQuery q(m_db->connection());
                QVERIFY(q.exec(u"UPDATE practice_task SET state = %1 WHERE id = '%2'"_s.arg(c.rowAfter).arg(t)));
            }
            QVERIFY(m_practice->setTaskState(other, Practice::Paused));   // agreed in both versions: untouched
            QVERIFY(!m_practice->choose(mia, card, c.chooseFinished ? finishedHere : activeThere, at(u"2026-11-12"_s)).isEmpty());
            QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), c.expected);
            QCOMPARE(m_practice->task(other).value(u"state"_s).toInt(), int(Practice::Paused));
            // The next closing shows the task as the choice left it
            const QVariantMap next = m_practice->closing(hold(card, u"2026-11-18"_s).value(0));
            const QVariantMap shown = find(tasksOf(next.value(u"internal_state"_s).toMap()), t);
            QCOMPARE(shown.value(u"state"_s).toInt(), c.expected);
        }
    }

    void correctionDoesNotPublishStateChanges()
    {
        // I-17, I-24: a state decided after the closing waits for the next closing; correcting
        // a typo meanwhile does not show the student the pause early
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Etüde"_s);
        const QString typo = m_practice->addPoint(t, u"Tkat 3"_s);
        hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused));   // for next week
        QVERIFY(m_practice->setPointText(typo, u"Takt 3"_s));
        const QString corrected = m_practice->correct(mia, card, at(u"2026-11-05"_s));
        QVERIFY(!corrected.isEmpty());
        const QVariantMap given = find(tasksOf(m_practice->closing(corrected).value(u"public_state"_s).toMap()), t);
        QCOMPARE(given.value(u"state"_s).toInt(), int(Practice::Active));   // as given
        QCOMPARE(find(pointsOf(given), typo).value(u"text"_s).toString(), u"Takt 3"_s);   // the typo fixed
        // At the next closing the pause counts
        const QVariantMap next = m_practice->closing(hold(card, u"2026-11-11"_s).value(0));
        QCOMPARE(find(tasksOf(next.value(u"public_state"_s).toMap()), t).value(u"state"_s).toInt(), int(Practice::Paused));
    }

    //! A closing as another device made it offline (as the sync brings it)
    QString closingFromOtherDevice(const QString &student, const QString &card, const QString &predecessor,
                                   const QVariantMap &publicState, const QString &closedAt, int newRound = 1)
    {
        return m_store->create(u"lesson_close"_s,
                               { { u"entry_id"_s, m_practice->addLesson(card, closedAt.left(10)) }, { u"card_id"_s, card },
                                 { u"student_id"_s, student }, { u"predecessor"_s, predecessor }, { u"kind"_s, 0 },
                                 { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(publicState).toJson()) },
                                 { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, newRound }, { u"closed_at"_s, closedAt } });
    }

    void conflictingClosingsWaitForAChoice()
    {
        // Roadmap §5.2: two devices close offline from the same state. Different content: both
        // stay, the student sees the last undisputed state until the teacher chooses
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        m_practice->addPoint(t, u"Takt 1–8"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        const QVariantMap undisputed = m_practice->currentState(mia, card);
        m_practice->addPoint(t, u"Takt 9–16"_s);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        QCOMPARE(m_practice->closing(here).value(u"predecessor"_s).toString(), base);
        QVariantMap otherState = undisputed;   // the other device: something else, from the same base
        QVariantList otherTasks = otherState.value(u"tasks"_s).toList();
        QVariantMap first = otherTasks.first().toMap();
        first.insert(u"title"_s, u"Menuett (anderes Gerät)"_s);
        otherTasks.replace(0, first);
        otherState.insert(u"tasks"_s, otherTasks);
        const QString there = closingFromOtherDevice(mia, card, base, otherState, u"2026-11-10T17:00:00.000Z"_s);
        QVERIFY(!there.isEmpty());

        const QVariantList open = m_practice->conflicts(mia, card);
        QCOMPARE(open.size(), 1);
        const QStringList both = open.first().toMap().value(u"closings"_s).toStringList();
        QVERIFY(both.contains(here) && both.contains(there));
        QCOMPARE(m_practice->currentState(mia, card), undisputed);   // the last undisputed state

        const QString chosen = m_practice->choose(mia, card, here, at(u"2026-11-11"_s));
        QVERIFY(!chosen.isEmpty());
        QCOMPARE(m_practice->closing(chosen).value(u"kind"_s).toInt(), int(Practice::Choice));
        QCOMPARE(m_practice->closing(chosen).value(u"new_round"_s).toInt(), 0);   // a choice is no round
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        QCOMPARE(m_practice->currentState(mia, card), m_practice->closing(here).value(u"public_state"_s).toMap());
        QCOMPARE(m_practice->closings(mia, card).size(), 4);   // nothing deleted
        // The next closing builds on the choice
        QCOMPARE(m_practice->closing(hold(card, u"2026-11-17"_s).value(0)).value(u"predecessor"_s).toString(), chosen);
        // Only a closing of the conflict can be chosen
        QVERIFY(m_practice->choose(mia, card, base, at(u"2026-11-18"_s)).isEmpty());
    }

    void roundsOfTheVersionNotChosenDoNotCount()
    {
        // Roadmap §5.2: rounds of a discarded version stay in the history but are never the
        // active round; a correction or a choice is no round of its own
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        QVERIFY(m_practice->activeRound(mia, card).isEmpty());   // before the first round
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        QCOMPARE(m_practice->activeRound(mia, card), base);
        m_practice->addPoint(t, u"Takt 9–16"_s);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        QCOMPARE(m_practice->activeRound(mia, card), here);
        QVariantMap otherState = m_practice->closing(base).value(u"public_state"_s).toMap();
        QVariantList otherTasks = otherState.value(u"tasks"_s).toList();
        QVariantMap first = otherTasks.first().toMap();
        first.insert(u"title"_s, u"Menuett (anderes Gerät)"_s);
        otherTasks.replace(0, first);
        otherState.insert(u"tasks"_s, otherTasks);
        const QString there = closingFromOtherDevice(mia, card, base, otherState, u"2026-11-10T17:00:00.000Z"_s);
        QCOMPARE(m_practice->activeRound(mia, card), base);   // open conflict: the undisputed round
        QVERIFY(m_practice->recordFeedback(t, mia, there, 2, 1, false, 1000));

        const QString chosen = m_practice->choose(mia, card, here, at(u"2026-11-13"_s));
        QVERIFY(!chosen.isEmpty());
        QCOMPARE(m_practice->activeRound(mia, card), here);   // the chosen version's round, not the choice
        QCOMPARE(m_practice->feedback(t, mia).size(), 1);     // the discarded round's answer stays

        // A correction keeps the round
        m_practice->setTaskTitle(t, u"Menuett G-Dur"_s);
        QVERIFY(!m_practice->correct(mia, card, at(u"2026-11-14"_s)).isEmpty());
        QCOMPARE(m_practice->activeRound(mia, card), here);
        // The next closing with a new round is the new active round
        const QString next = hold(card, u"2026-11-17"_s).value(0);
        QCOMPARE(m_practice->activeRound(mia, card), next);
    }

    void choosingTheOtherVersionMakesItsRoundCount()
    {
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Etüde"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        m_practice->addPoint(t, u"Tempo 80"_s);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        QVariantMap otherState = m_practice->closing(base).value(u"public_state"_s).toMap();
        QVariantList otherTasks = otherState.value(u"tasks"_s).toList();
        QVariantMap first = otherTasks.first().toMap();
        first.insert(u"title"_s, u"Etüde (anderes Gerät)"_s);
        otherTasks.replace(0, first);
        otherState.insert(u"tasks"_s, otherTasks);
        const QString there = closingFromOtherDevice(mia, card, base, otherState, u"2026-11-10T17:00:00.000Z"_s);
        QVERIFY(!m_practice->choose(mia, card, there, at(u"2026-11-11"_s)).isEmpty());
        QCOMPARE(m_practice->activeRound(mia, card), there);
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        Q_UNUSED(here)
    }

    void closingsAtTheSameInstantKeepTheirOrder()
    {
        // Closings within one millisecond (a fast device, a coarse clock): the order comes from
        // the chain, never from the ids. The ids here run backwards on purpose.
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString same = at(u"2026-11-03"_s).toUTC().toString(Qt::ISODateWithMs);
        const QVariantMap state = { { u"tasks"_s, QVariantList { QVariantMap { { u"id"_s, t }, { u"title"_s, u"Menuett"_s },
                                                                                 { u"round"_s, true } } } } };
        QStringList chain;
        QString previous;
        for (int i = 0; i < 6; ++i) {
            const QString id = u"0190f000-0000-7000-8000-00000000000%1"_s.arg(9 - i);
            QCOMPARE(m_store->create(u"lesson_close"_s,
                                     { { u"id"_s, id }, { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-0%1"_s.arg(i + 1)) },
                                       { u"card_id"_s, card }, { u"student_id"_s, mia }, { u"predecessor"_s, previous },
                                       { u"kind"_s, 0 }, { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(state).toJson()) },
                                       { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, 1 }, { u"closed_at"_s, same } }),
                     id);
            chain << id;
            previous = id;
        }
        QStringList order;
        for (const QVariant &v : m_practice->closings(mia, card))
            order << v.toMap().value(u"id"_s).toString();
        QCOMPARE(order, chain);
        QCOMPARE(m_practice->activeRound(mia, card), chain.last());
        for (const QString &round : chain)
            QVERIFY(m_practice->recordFeedback(t, mia, round, 1, 1, false, 1000));
        QStringList rounds;
        for (const QVariant &v : m_practice->feedback(t, mia))
            rounds << v.toMap().value(u"round"_s).toString();
        QCOMPARE(rounds, chain);
        // The next closing builds on the newest of the chain
        QCOMPARE(m_practice->closing(hold(card, u"2026-11-10"_s).value(0)).value(u"predecessor"_s).toString(), chain.last());
    }

    void lastUndisputedIsTheNewestOfTheChain()
    {
        // A conflict on a chain closed within one millisecond: the student sees the newest
        // common state, not an older one of the same instant
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Etüde"_s);
        const QString same = at(u"2026-11-03"_s).toUTC().toString(Qt::ISODateWithMs);
        const auto stateWith = [t](const QString &title) {
            return QString::fromUtf8(QJsonDocument::fromVariant(QVariantMap {
                { u"tasks"_s, QVariantList { QVariantMap { { u"id"_s, t }, { u"title"_s, title } } } } }).toJson());
        };
        const QString older = u"0190f000-0000-7000-8000-000000000009"_s;   // ids backwards on purpose
        const QString newer = u"0190f000-0000-7000-8000-000000000001"_s;
        QString previous;
        int i = 0;
        for (const QString &id : { older, newer, u"0190f000-0000-7000-8000-00000000000a"_s, u"0190f000-0000-7000-8000-00000000000b"_s }) {
            const bool branch = i >= 2;
            QVERIFY(!m_store->create(u"lesson_close"_s,
                                     { { u"id"_s, id }, { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-0%1"_s.arg(i + 1)) },
                                       { u"card_id"_s, card }, { u"student_id"_s, mia }, { u"predecessor"_s, branch ? newer : previous },
                                       { u"kind"_s, 0 }, { u"public_state"_s, stateWith(u"Fassung %1"_s.arg(i)) },
                                       { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, 1 }, { u"closed_at"_s, same } })
                         .isEmpty());
            previous = id;
            ++i;
        }
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QCOMPARE(m_practice->currentState(mia, card), m_practice->closing(newer).value(u"public_state"_s).toMap());
        QCOMPARE(m_practice->activeRound(mia, card), newer);
    }

    void screenReturnsTheClosingNotItsCorrection()
    {
        // The test-mode screen closes "today's lesson" again: it gets the closing of the lesson,
        // never a correction that refers to the same lesson
        QString mia, membership;
        const QString card = singleCard(u"Mia"_s, &mia, &membership);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        const QString closed = m_data->completePracticeLesson(mia, membership, u"2026-11-03"_s);
        QVERIFY(!closed.isEmpty());
        m_practice->setTaskTitle(t, u"Walzer A-Dur"_s);
        const QString correction = m_practice->correct(mia, card, at(u"2026-11-04"_s));
        QVERIFY(!correction.isEmpty());
        QCOMPARE(m_data->completePracticeLesson(mia, membership, u"2026-11-03"_s), closed);
    }

    void equalClosingsAreNoConflict()
    {
        // The same content from two devices: no conflict, one counts as replaced
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Walzer"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        closingFromOtherDevice(mia, card, base, m_practice->closing(here).value(u"public_state"_s).toMap(),
                               u"2026-11-10T17:00:00.000Z"_s);
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        QCOMPARE(m_practice->currentState(mia, card), m_practice->closing(here).value(u"public_state"_s).toMap());
    }

    void equalClosingsStayOneAfterTheNextStep()
    {
        // Review (SubQ Savant): two devices close the same lesson with the same content. The
        // next correction or closing settles both, so no conflict appears afterwards
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        const QString there = closingFromOtherDevice(mia, card, base, m_practice->closing(here).value(u"public_state"_s).toMap(),
                                                     u"2026-11-10T17:00:00.000Z"_s);
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        m_practice->setTaskTitle(t, u"Walzer A-Dur"_s);
        const QString correction = m_practice->correct(mia, card, at(u"2026-11-11"_s));
        QVERIFY(!correction.isEmpty());
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        QCOMPARE(m_practice->currentState(mia, card), m_practice->closing(correction).value(u"public_state"_s).toMap());
        QCOMPARE(m_practice->activeRound(mia, card).isEmpty(), false);
        QVERIFY(m_practice->activeRound(mia, card) == here || m_practice->activeRound(mia, card) == there);
        const QString next = hold(card, u"2026-11-17"_s).value(0);
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        QCOMPARE(m_practice->activeRound(mia, card), next);
    }

    void sameContentButOnlyOneRoundIsAConflict()
    {
        // The same tasks, but one device made a round and the other did not (task management
        // resting there): not the same closing, the teacher chooses
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Walzer"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        closingFromOtherDevice(mia, card, base, m_practice->closing(here).value(u"public_state"_s).toMap(),
                               u"2026-11-10T17:00:00.000Z"_s, 0);
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
    }

    void brokenChainsShowTheLastClearState()
    {
        // C1 (17.12.2026): predecessors in a circle (damaged data): no endless loop, nothing is
        // lost, only a state that is certain counts, and the teacher gets a conflict to choose from
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Polka"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        const QVariantMap clear = m_practice->currentState(mia, card);
        m_practice->addPoint(t, u"Takt 1–8"_s);
        const QString a = hold(card, u"2026-11-10"_s).value(0);
        m_practice->addPoint(t, u"Takt 9–16"_s);
        const QString b = hold(card, u"2026-11-17"_s).value(0);
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"UPDATE lesson_close SET predecessor = '%1' WHERE id = '%2'"_s.arg(b, a)));   // a circle
        QCOMPARE(m_practice->closings(mia, card).size(), 3);
        const QVariantList open = m_practice->conflicts(mia, card);
        QCOMPARE(open.size(), 1);
        const QStringList ids = open.first().toMap().value(u"closings"_s).toStringList();
        QVERIFY(ids.contains(a) && ids.contains(b));
        // Fix round (ChatGPT): it is not certain that the intact closing is newer than the circle,
        // so nothing new counts until the teacher chooses (the student keeps what he has)
        Q_UNUSED(clear)
        QVERIFY(m_practice->currentState(mia, card).isEmpty());
        QVERIFY(m_practice->activeRound(mia, card).isEmpty());
        // The teacher chooses: that state counts, the conflict is settled
        QVERIFY(!m_practice->choose(mia, card, b, at(u"2026-11-18"_s)).isEmpty());
        QVERIFY(m_practice->conflicts(mia, card).isEmpty());
        QCOMPARE(m_practice->currentState(mia, card), m_practice->closing(b).value(u"public_state"_s).toMap());
        QCOMPARE(m_practice->activeRound(mia, card), b);
    }

    void circleWithAnIntactBranchShowsNothingNew()
    {
        // Fix round (ChatGPT): a circle A/B and an intact branch C on G0. C is not proven to be
        // the newest common state: the conflict shows, nothing new counts
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Polka"_s);
        const QString g0 = hold(card, u"2026-11-03"_s).value(0);
        m_practice->addPoint(t, u"Takt 1–8"_s);
        const QString a = hold(card, u"2026-11-10"_s).value(0);
        m_practice->addPoint(t, u"Takt 9–16"_s);
        const QString b = hold(card, u"2026-11-17"_s).value(0);
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"UPDATE lesson_close SET predecessor = '%1' WHERE id = '%2'"_s.arg(b, a)));
        const QString c = closingFromOtherDevice(mia, card, g0, m_practice->closing(g0).value(u"public_state"_s).toMap(),
                                                 u"2026-11-24T17:00:00.000Z"_s);
        const QStringList ids = m_practice->conflicts(mia, card).value(0).toMap().value(u"closings"_s).toStringList();
        QVERIFY(ids.contains(a) && ids.contains(b) && ids.contains(c));
        QVERIFY(m_practice->currentState(mia, card).isEmpty());
        QVERIFY(m_practice->activeRound(mia, card).isEmpty());
    }

    void aWholeCircleShowsNothingNew()
    {
        // A circle with nothing clear before it: no state is chosen by chance
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Polka"_s);
        const QString a = hold(card, u"2026-11-03"_s).value(0);
        const QString b = hold(card, u"2026-11-10"_s).value(0);
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"UPDATE lesson_close SET predecessor = '%1' WHERE id = '%2'"_s.arg(b, a)));
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(m_practice->currentState(mia, card).isEmpty());
        QVERIFY(m_practice->activeRound(mia, card).isEmpty());
    }

    void missingPredecessorIsOnlyWaiting()
    {
        // A predecessor that has not arrived yet (sync order) is not damage: the newer closing
        // counts, no conflict
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Polka"_s);
        hold(card, u"2026-11-03"_s);
        const QVariantMap state = m_practice->currentState(mia, card);
        const QString later = closingFromOtherDevice(mia, card, u"0190f000-0000-7000-8000-0000000000ff"_s, state,
                                                     u"2026-11-20T17:00:00.000Z"_s);
        Q_UNUSED(later)
        QVERIFY(m_practice->closings(mia, card).size() == 2);
    }

    // ------------------------------------------------------------ old and new devices
    // (the A cases of the feasibility test, experiment/additive-tasks-feasibility, on the
    // real schema 9)

    void oldDeviceRelaysAndCatchesUpNewRecords()
    {
        // A1: a schema-8 device holds a task record it does not know, passes it on, and
        // applies it after the update
        const QString path = m_dir.filePath(u"old-device-a1.db"_s);
        const QString task = u"0190a0b0-1111-7000-8000-000000000001"_s;
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            const Change change { u"device-new"_s, 1, db.clock().now() + 1000, u"practice_task"_s, task,
                                  { { u"card_id"_s, u"card"_s }, { u"student_id"_s, u"s1"_s }, { u"title"_s, u"Tonleiter"_s },
                                    { u"state"_s, 1 }, { u"deleted"_s, 0 } } };
            QCOMPARE(store.applyRemote({ change }), 0);   // held, not applied
            store.recountHeldBack();
            QCOMPARE(store.heldBack(), 1);
            const QList<Change> relayed = store.changesSince({});
            QVERIFY(std::any_of(relayed.cbegin(), relayed.cend(), [&](const Change &c) { return c.rowId == task; }));
        }
        Database db;
        QVERIFY(DatabaseTestAccess::openTestMode(db, path, nullptr));   // the update
        Store store(&db);
        QCOMPARE(store.catchUp(), 1);
        QCOMPARE(store.get(u"practice_task"_s, task).value(u"title"_s).toString(), u"Tonleiter"_s);
        QCOMPARE(store.catchUp(), 0);   // once
    }

    void oldDeviceAppliesKnownFieldsAndCatchesUpNewOnes()
    {
        // A2: a change with a field of schema 9 on a known record: the known field is applied at
        // once, the new one after the update
        const QString path = m_dir.filePath(u"old-device-a2.db"_s);
        QString membership;
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            membership = store.create(u"membership"_s, { { u"lesson_id"_s, u"l"_s }, { u"student_id"_s, u"s"_s } });
            const Change change { u"device-new"_s, 1, db.clock().now() + 1000, u"membership"_s, membership,
                                  { { u"end_date"_s, u"2026-12-31"_s }, { u"card_id"_s, u"card-1"_s } } };
            QCOMPARE(store.applyRemote({ change }), 1);
            QCOMPARE(store.get(u"membership"_s, membership).value(u"end_date"_s).toString(), u"2026-12-31"_s);
            QVERIFY(!store.get(u"membership"_s, membership).contains(u"card_id"_s));
        }
        Database db;
        QVERIFY(DatabaseTestAccess::openTestMode(db, path, nullptr));
        Store store(&db);
        QCOMPARE(store.catchUp(), 1);
        QCOMPARE(store.get(u"membership"_s, membership).value(u"card_id"_s).toString(), u"card-1"_s);
    }

    void archiveFieldsCatchUpLikeAnyField()
    {
        // A3, red in the feasibility test (the archive fields stayed outside the normal
        // catch-up): as versioned fields they now catch up after the update
        const QString path = m_dir.filePath(u"old-device-a3.db"_s);
        const QString archive = u"0190a0b0-2222-7000-8000-000000000001"_s;
        {
            Database db;
            QVERIFY(db.open(path));
            Store store(&db);
            QVERIFY(!store.create(u"student_archive"_s, { { u"id"_s, archive }, { u"surname"_s, u"Alt"_s } }).isEmpty());
            const Change change { u"device-new"_s, 1, db.clock().now() + 1000, u"student_archive"_s, archive,
                                  { { u"internal_content"_s, u"<p>intern</p>"_s }, { u"format_version"_s, 2 } } };
            QCOMPARE(store.applyRemote({ change }), 0);
        }
        Database db;
        QVERIFY(DatabaseTestAccess::openTestMode(db, path, nullptr));
        Store store(&db);
        QVERIFY(store.catchUp() >= 1);
        QCOMPARE(store.get(u"student_archive"_s, archive).value(u"internal_content"_s).toString(), u"<p>intern</p>"_s);
        QCOMPARE(store.get(u"student_archive"_s, archive).value(u"format_version"_s).toInt(), 2);
    }

    void receptionOrderDoesNotMatter()
    {
        // A4: the changes of a card, its tasks, points and a closing arrive newest first on one
        // device and oldest first on another: both end up the same
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Gigue"_s);
        m_practice->addPoint(t, u"Takt 1–4"_s);
        m_practice->tickPoint(m_practice->addPoint(t, u"Takt 5–8"_s), u"2026-11-10"_s);
        hold(card, u"2026-11-10"_s);
        const QList<Change> changes = m_store->changesSince({});
        QVERIFY(changes.size() >= 6);
        QList<Change> reversed = changes;
        std::reverse(reversed.begin(), reversed.end());
        Database b, c;
        QVERIFY(DatabaseTestAccess::openTestMode(b, m_dir.filePath(u"order-b.db"_s), nullptr));
        QVERIFY(DatabaseTestAccess::openTestMode(c, m_dir.filePath(u"order-c.db"_s), nullptr));
        Store sb(&b), sc(&c);
        QVERIFY(sb.applyRemote(reversed) >= 0);
        QVERIFY(sc.applyRemote(changes) >= 0);
        for (const QString &table : { u"lesson_card"_s, u"practice_task"_s, u"task_point"_s, u"lesson_entry"_s, u"lesson_close"_s,
                                      u"membership"_s }) {
            QCOMPARE(sb.select(table).size(), sc.select(table).size());
            QCOMPARE(sb.select(table, {}, {}, u"id"_s), sc.select(table, {}, {}, u"id"_s));
            QCOMPARE(sb.select(table).size(), m_store->select(table).size());
        }
        QCOMPARE(sb.versionVector(), sc.versionVector());
    }

    void pauseAndResume()
    {
        // §7.9: deliberate changes first; a paused task gets no round, a resumed one does;
        // the end of a pause resumes nothing by itself
        QString jonas;
        const QString card = singleCard(u"Jonas"_s, &jonas);
        const QString a = m_practice->addTask(card, jonas, u"Etüde"_s);
        const QString b = m_practice->addTask(card, jonas, u"Sonatine"_s);
        m_practice->addPoint(a, u"Takt 1–8"_s);
        m_practice->addPoint(b, u"Takt 9–16"_s);
        QVERIFY(m_practice->setTaskState(b, Practice::Paused, u"2026-11-20"_s));
        const QVariantMap c1 = m_practice->closing(hold(card, u"2026-11-10"_s).value(0));
        QCOMPARE(find(tasksOf(c1.value(u"public_state"_s).toMap()), a).value(u"round"_s).toBool(), true);
        QCOMPARE(find(tasksOf(c1.value(u"public_state"_s).toMap()), b).value(u"round"_s).toBool(), false);

        QVERIFY(m_practice->setTaskState(a, Practice::Paused));
        QVERIFY(m_practice->setTaskState(b, Practice::Active));
        const QVariantMap c2 = m_practice->closing(hold(card, u"2026-11-24"_s).value(0));
        QCOMPARE(find(tasksOf(c2.value(u"public_state"_s).toMap()), a).value(u"round"_s).toBool(), false);
        QCOMPARE(find(tasksOf(c2.value(u"public_state"_s).toMap()), b).value(u"round"_s).toBool(), true);

        // After its end day a paused task stays paused
        QVERIFY(m_practice->setTaskState(b, Practice::Paused, u"2026-11-25"_s));
        hold(card, u"2026-12-01"_s);
        QCOMPARE(m_practice->task(b).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(a).value(u"state"_s).toInt(), int(Practice::Paused));   // never resumed automatically
    }

    void cardOffRestsTaskManagement()
    {
        // §7.14 A, G, H: card off, not coupled: the lesson is recorded, but no publication, no
        // round, no state change; switched on again, the same tasks; nothing caught up
        QString paul;
        const QString card = singleCard(u"Paul"_s, &paul);
        const QString t = m_practice->addTask(card, paul, u"Lied"_s);
        const QString p = m_practice->addPoint(t, u"Strophe 1"_s);
        const QString paused = m_practice->addTask(card, paul, u"Etüde"_s);
        QVERIFY(m_practice->setTaskState(paused, Practice::Paused));
        const QString before = hold(card, u"2026-11-03"_s).value(0);
        QVERIFY(m_practice->tickPoint(p, u"2026-11-05"_s));

        QVERIFY(m_practice->setTasksEnabled(card, false));
        QVERIFY(!m_practice->tasksAvailable(paul, card));
        QVERIFY(!m_practice->taskManagementActive(paul, card));
        const QString draft = m_practice->addPoint(t, u"Strophe 2"_s);
        const QStringList off = hold(card, u"2026-11-10"_s);
        QCOMPARE(off.size(), 1);   // the lesson is recorded …
        const QVariantMap c = m_practice->closing(off.first());
        QCOMPARE(c.value(u"new_round"_s).toInt(), 0);   // … without a round
        QCOMPARE(c.value(u"public_state"_s).toMap(), m_practice->closing(before).value(u"public_state"_s).toMap());   // nothing published
        QVERIFY(m_practice->point(draft).value(u"published_in"_s).toString().isEmpty());
        QCOMPARE(m_practice->task(paused).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Active));

        QVERIFY(m_practice->setTasksEnabled(card, true));
        const QVariantList back = m_practice->tasks(card, paul);
        QCOMPARE(back.size(), 2);
        QVERIFY(!find(back, t).isEmpty() && !find(back, paused).isEmpty());   // the same ids
        QCOMPARE(m_practice->closings(paul, card).size(), 2);   // switching on caught nothing up
        QCOMPARE(m_practice->closing(hold(card, u"2026-11-17"_s).value(0)).value(u"new_round"_s).toInt(), 1);
    }

    void couplingOverridesCardOff()
    {
        // §7.14 B, C: a coupled student keeps task management on a card that is off; the
        // stored setting stays off; a pending uncoupling counts as coupled; coupling itself
        // publishes nothing
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(card, lena, u"Gavotte"_s);
        QVERIFY(m_practice->setTasksEnabled(card, false));
        QVERIFY(!m_practice->taskManagementActive(lena, card));
        const QString coupling = couple(lena);
        QVERIFY(m_practice->tasksAvailable(lena, card));
        QVERIFY(m_practice->taskManagementActive(lena, card));
        QVERIFY(!m_practice->tasksEnabled(card));   // not overwritten
        QVERIFY(m_practice->closings(lena, card).isEmpty());   // coupling published nothing
        QCOMPARE(m_practice->closing(hold(card, u"2026-11-10"_s).value(0)).value(u"new_round"_s).toInt(), 1);

        // Ended, the link not confirmed gone: still coupled
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"ended"_s, u"2026-11-12"_s } }));
        QVERIFY(m_practice->taskManagementActive(lena, card));
        // Confirmed gone: task management rests again (card off)
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"share_id"_s, QString() } }));
        QVERIFY(!m_practice->taskManagementActive(lena, card));
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Active));
    }

    void separateCardsStaySeparate()
    {
        // §7.4 B, §7.14 D: two lessons of the same student, not linked: two cards; a closing
        // moves only its own card
        const QString student = addStudent(u"Ben"_s);
        const QString monday = join(addLessonRecord(1, 0), student);
        const QString thursday = join(addLessonRecord(1, 3), student);
        const QString cardMonday = m_practice->ensureCard(monday);
        const QString cardThursday = m_practice->ensureCard(thursday);
        QVERIFY(cardMonday != cardThursday);
        m_practice->addTask(cardMonday, student, u"Montagsaufgabe"_s);
        m_practice->addTask(cardThursday, student, u"Donnerstagsaufgabe"_s);
        QVERIFY(m_practice->setTasksEnabled(cardThursday, false));
        QCOMPARE(hold(cardMonday, u"2026-11-09"_s).size(), 1);
        QVERIFY(m_practice->closings(student, cardThursday).isEmpty());
        QVERIFY(m_practice->tasksEnabled(cardMonday));   // switching one card leaves the other
    }

    void linkedLessonsShareOneCard()
    {
        // §7.4 A: linked deliberately: one card, the tasks without copies; two lessons stay two
        const QString student = addStudent(u"Ben"_s);
        const QString monday = join(addLessonRecord(1, 0), student);
        const QString thursday = join(addLessonRecord(1, 3), student);
        const QString card = m_practice->ensureCard(monday);
        const QString otherCard = m_practice->ensureCard(thursday);
        const QString a = m_practice->addTask(card, student, u"Sonate"_s);
        const QString b = m_practice->addTask(otherCard, student, u"Etüde"_s);
        QVERIFY(m_practice->linkLessons(monday, thursday));
        QCOMPARE(m_practice->cardOf(thursday), card);
        const QVariantList all = m_practice->tasks(card, student);
        QCOMPARE(all.size(), 2);
        QVERIFY(!find(all, a).isEmpty() && !find(all, b).isEmpty());   // the same ids, no copies
        const QString e1 = m_practice->addLesson(card, u"2026-11-09"_s);
        const QString e2 = m_practice->addLesson(card, u"2026-11-12"_s);
        QVERIFY(e1 != e2);
        QCOMPARE(m_practice->closeLesson(e1, at(u"2026-11-09"_s)).size(), 1);
        QCOMPARE(m_practice->closeLesson(e2, at(u"2026-11-12"_s)).size(), 1);
        QCOMPARE(m_practice->closings(student, card).size(), 2);   // each closing a round

        // Different settings are not merged silently (O-14)
        const QString other = addStudent(u"Ole"_s);
        const QString o1 = join(addLessonRecord(1, 1), other);
        const QString o2 = join(addLessonRecord(1, 4), other);
        QVERIFY(m_practice->setTasksEnabled(m_practice->ensureCard(o2), false));
        m_practice->ensureCard(o1);
        QVERIFY(!m_practice->linkLessons(o1, o2));
        // Lessons of different students are never linked
        QVERIFY(!m_practice->linkLessons(monday, o1));
    }

    void groupLessonWithAbsentMember()
    {
        // §7.5, I-16: a group lesson moves the group card for every member, also the absent
        // one; her single card stays untouched; ticks stay individual
        const QString emma = addStudent(u"Emma"_s);
        const QString ben = addStudent(u"Ben"_s);
        const QString group = addLessonRecord(2, 2);
        const QString emmaInGroup = join(group, emma);
        const QString benInGroup = join(group, ben);
        const QString groupCard = m_practice->ensureCard(emmaInGroup);
        QCOMPARE(m_practice->ensureCard(benInGroup), groupCard);
        const QString emmaSingle = m_practice->ensureCard(join(addLessonRecord(1, 4), emma));
        QVERIFY(emmaSingle != groupCard);
        m_practice->addTask(emmaSingle, emma, u"Einzelaufgabe"_s);

        const QString key = m_practice->addGroupTask(groupCard, u"Kanon"_s);
        const QString emmaCopy = m_practice->groupCopy(key, emma);
        const QString benCopy = m_practice->groupCopy(key, ben);
        QVERIFY(!emmaCopy.isEmpty() && !benCopy.isEmpty() && emmaCopy != benCopy);
        const QString emmaPoint = m_practice->addPoint(emmaCopy, u"Einsatz zählen"_s);
        const QString benPoint = m_practice->addPoint(benCopy, u"Einsatz zählen"_s);
        QVERIFY(m_practice->tickPoint(benPoint, u"2026-11-11"_s));

        QCOMPARE(hold(groupCard, u"2026-11-11"_s).size(), 2);   // both, Emma absent too
        QCOMPARE(m_practice->closings(emma, groupCard).size(), 1);
        QVERIFY(m_practice->closings(emma, emmaSingle).isEmpty());   // her single card untouched
        QVERIFY(m_practice->point(emmaPoint).value(u"done_on"_s).toString().isEmpty());   // ticks individual
    }

    void groupWithMixedCoupling()
    {
        // §7.14 E: group card off, one member coupled: only she gets a round
        const QString lena = addStudent(u"Lena"_s);
        const QString ole = addStudent(u"Ole"_s);
        const QString group = addLessonRecord(2, 2);
        const QString card = m_practice->ensureCard(join(group, lena));
        join(group, ole);
        m_practice->addGroupTask(card, u"Duett"_s);
        QVERIFY(m_practice->setTasksEnabled(card, false));
        couple(lena);
        const QStringList made = hold(card, u"2026-11-11"_s);
        QCOMPARE(made.size(), 2);
        QCOMPARE(m_practice->closing(m_practice->closings(lena, card).value(0).toMap().value(u"id"_s).toString())
                     .value(u"new_round"_s).toInt(), 1);
        QCOMPARE(m_practice->closing(m_practice->closings(ole, card).value(0).toMap().value(u"id"_s).toString())
                     .value(u"new_round"_s).toInt(), 0);
    }

    void movedAndCancelledLessons()
    {
        // §7.6: moving keeps the lesson; a cancelled lesson closes nothing; two lessons on the
        // same day stay two; a planned task stays unpublished
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString planned = m_practice->addTask(card, mia, u"Neues Stück"_s, Practice::Practise, Practice::Planned);
        m_practice->addTask(card, mia, u"Tonleiter"_s);
        const QString entry = m_practice->addLesson(card, u"2026-11-10"_s, u"Vorbereitung: Tonleiter zuerst"_s);
        QVERIFY(m_practice->moveLesson(entry, u"2026-11-12"_s));
        QCOMPARE(m_practice->lesson(entry).value(u"date"_s).toString(), u"2026-11-12"_s);
        QCOMPARE(m_practice->lesson(entry).value(u"preparation"_s).toString(), u"Vorbereitung: Tonleiter zuerst"_s);
        QVERIFY(m_practice->closings(mia, card).isEmpty());   // moving made no round

        const QString cancelled = m_practice->addLesson(card, u"2026-11-19"_s);
        QVERIFY(m_practice->cancelLesson(cancelled));
        QVERIFY(m_practice->closeLesson(cancelled, at(u"2026-11-19"_s)).isEmpty());

        const QString morning = m_practice->addLesson(card, u"2026-11-26"_s);
        const QString afternoon = m_practice->addLesson(card, u"2026-11-26"_s);
        QVERIFY(morning != afternoon);
        const QString c = m_practice->closeLesson(morning, at(u"2026-11-26"_s)).value(0);
        QVERIFY(find(tasksOf(m_practice->closing(c).value(u"public_state"_s).toMap()), planned).isEmpty());
        QCOMPARE(m_practice->task(planned).value(u"state"_s).toInt(), int(Practice::Planned));
    }

    void privateStaysPrivate()
    {
        // §7.7, I-05, I-06: private points and tasks are not in what the student gets; making a
        // task public publishes only the points the teacher chose
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(card, lena, u"Sarabande"_s);
        const QString open = m_practice->addPoint(t, u"Bogeneinteilung"_s);
        const QString hidden = m_practice->addPoint(t, u"Lena wirkt müde – Eltern ansprechen"_s, true);
        const QString privateTask = m_practice->addTask(card, lena, u"Wettbewerb vorbereiten?"_s, Practice::Practise,
                                                        Practice::Active, true);
        const QString pp1 = m_practice->addPoint(privateTask, u"Termin klären"_s);
        const QString pp2 = m_practice->addPoint(privateTask, u"Stückauswahl"_s);
        QVERIFY(m_practice->point(pp1).value(u"private"_s).toBool());   // a private task makes all its points private

        const QVariantMap c = m_practice->closing(hold(card, u"2026-11-10"_s).value(0));
        const QVariantList given = tasksOf(c.value(u"public_state"_s).toMap());
        QVERIFY(!find(pointsOf(find(given, t)), open).isEmpty());
        QVERIFY(find(pointsOf(find(given, t)), hidden).isEmpty());
        QVERIFY(find(given, privateTask).isEmpty());
        // … but the internal state (history, archive) keeps them
        QVERIFY(!find(pointsOf(find(tasksOf(c.value(u"internal_state"_s).toMap()), t)), hidden).isEmpty());

        QVERIFY(m_practice->setTaskPrivate(privateTask, false, { pp2 }));
        QVERIFY(m_practice->point(pp1).value(u"private"_s).toBool());   // not chosen: stays private
        QVERIFY(!m_practice->point(pp2).value(u"private"_s).toBool());
    }

    void whatBecamePrivateNoLongerGoesToTheStudent()
    {
        // OP-57 (S4): given in a lesson, made private afterwards. The closing keeps it, the
        // student's files must not
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(card, lena, u"Sarabande"_s);
        const QString stays = m_practice->addPoint(t, u"Bogeneinteilung"_s);
        const QString goes = m_practice->addPoint(t, u"Wirkt müde"_s);
        const QString removed = m_practice->addPoint(t, u"Doch nicht"_s);
        const QString whole = m_practice->addTask(card, lena, u"Wettbewerb?"_s);
        const QString inside = m_practice->addPoint(whole, u"Termin"_s);
        const QString closed = hold(card, u"2026-11-10"_s).value(0);
        const QVariantMap before = m_store->get(u"lesson_close"_s, closed);
        const QVariantMap given = m_practice->currentState(lena, card);
        QCOMPARE(m_practice->studentState(lena, card), given);   // nothing private: as it was given

        QVERIFY(m_practice->setPointPrivate(goes, true));
        QVERIFY(m_store->remove(u"task_point"_s, removed));
        QVERIFY(m_practice->setTaskPrivate(whole, true));
        const QVariantList shown = tasksOf(m_practice->studentState(lena, card));
        QCOMPARE(shown.size(), 1);
        QVERIFY(!find(pointsOf(find(shown, t)), stays).isEmpty());
        QCOMPARE(pointsOf(find(shown, t)).size(), 1);
        const QByteArray file = QJsonDocument::fromVariant(m_practice->studentState(lena, card)).toJson();
        for (const QString &secret : { u"Wirkt müde"_s, u"Doch nicht"_s, u"Wettbewerb?"_s, u"Termin"_s, goes, whole, inside })
            QVERIFY2(!file.contains(secret.toUtf8()), qPrintable(secret));
        // The closing itself is not touched (S3)
        QCOMPARE(m_store->get(u"lesson_close"_s, closed), before);
        QCOMPARE(m_practice->currentState(lena, card), given);

        // Public again: there again, as it was given
        QVERIFY(m_practice->setPointPrivate(goes, false));
        QCOMPARE(pointsOf(find(tasksOf(m_practice->studentState(lena, card)), t)).size(), 2);
    }

    void changeOfLessonTakesTheCard()
    {
        // Decision 17.12.2026 (A): moved into another single lesson, the card goes along; a
        // move between groups does not take group tasks along
        QString lena, oldMembership;
        const QString card = singleCard(u"Lena"_s, &lena, &oldMembership);
        const QString t = m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString newMembership = join(addLessonRecord(1, 1), lena);
        QVERIFY(m_practice->moveStudent(oldMembership, newMembership));
        QCOMPARE(m_practice->cardOf(newMembership), card);
        QVERIFY(!find(m_practice->tasks(card, lena), t).isEmpty());

        const QString ben = addStudent(u"Ben"_s);
        const QString groupA = join(addLessonRecord(2, 2), ben);
        const QString groupB = join(addLessonRecord(2, 3), ben);
        m_practice->ensureCard(groupA);
        QVERIFY(!m_practice->moveStudent(groupA, groupB));
    }

    void changeOfLessonJoinsAnOccupiedCard()
    {
        // Review (SubQ Savant, ChatGPT), decision 17.12.2026: the timetable change always works.
        // If the new lesson already has a card with tasks and history, both cards are joined:
        // nothing disappears, no conflict appears
        QString lena, oldMembership;
        const QString card = singleCard(u"Lena"_s, &lena, &oldMembership);
        const QString a = m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString roundA = hold(card, u"2026-11-03"_s).value(0);
        const QString newMembership = join(addLessonRecord(1, 3), lena);
        const QString target = m_practice->ensureCard(newMembership);
        const QString b = m_practice->addTask(target, lena, u"Theorie"_s);
        const QString roundB = hold(target, u"2026-11-05"_s).value(0);
        QCOMPARE(m_practice->moveStudent(oldMembership, newMembership), int(Practice::Merged));
        const QString joined = m_practice->cardOf(newMembership);
        QCOMPARE(joined, m_practice->cardOf(oldMembership));
        const QVariantList all = m_practice->tasks(joined, lena);
        QVERIFY(!find(all, a).isEmpty() && !find(all, b).isEmpty());
        QStringList history;
        for (const QVariant &v : m_practice->closings(lena, joined))
            history << v.toMap().value(u"id"_s).toString();
        QVERIFY(history.contains(roundA) && history.contains(roundB));
        QVERIFY(m_practice->conflicts(lena, joined).isEmpty());
        const QVariantList shown = tasksOf(m_practice->currentState(lena, joined));
        QVERIFY(!find(shown, a).isEmpty() && !find(shown, b).isEmpty());   // both as given so far
        const QString next = hold(joined, u"2026-11-12"_s).value(0);
        QVERIFY(m_practice->conflicts(lena, joined).isEmpty());
        QCOMPARE(m_practice->activeRound(lena, joined), next);
    }

    void changeOfLessonAsksWhenTheSettingsDiffer()
    {
        // One card uses tasks, the other not, and both have content: the teacher says which
        // setting counts (never decided silently, O-14); an empty card needs no question
        QString lena, oldMembership;
        const QString card = singleCard(u"Lena"_s, &lena, &oldMembership);
        m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString newMembership = join(addLessonRecord(1, 3), lena);
        const QString target = m_practice->ensureCard(newMembership);
        QVERIFY(m_practice->setTasksEnabled(target, false));
        hold(target, u"2026-11-05"_s);   // a lesson held there: content
        QCOMPARE(m_practice->moveStudent(oldMembership, newMembership), int(Practice::NeedsChoice));
        QVERIFY(m_practice->cardOf(newMembership) != m_practice->cardOf(oldMembership));   // nothing changed yet
        QCOMPARE(m_practice->moveStudent(oldMembership, newMembership, 1), int(Practice::Merged));
        QVERIFY(m_practice->tasksEnabled(m_practice->cardOf(newMembership)));

        QString ida, idaOld;
        singleCard(u"Ida"_s, &ida, &idaOld);
        const QString idaNew = join(addLessonRecord(1, 4), ida);
        QVERIFY(m_practice->setTasksEnabled(m_practice->ensureCard(idaNew), false));   // empty card
        QCOMPARE(m_practice->moveStudent(idaOld, idaNew), int(Practice::Moved));
    }

    void changeFromACardWithoutHistoryKeepsTheRunningRound()
    {
        // Fix round (both reviewers): the old lesson has no closing yet, the new one a running
        // round. After joining, that round keeps running until the next closing
        QString lena, oldMembership;
        const QString card = singleCard(u"Lena"_s, &lena, &oldMembership);
        const QString a = m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString newMembership = join(addLessonRecord(1, 3), lena);
        const QString target = m_practice->ensureCard(newMembership);
        const QString b = m_practice->addTask(target, lena, u"Theorie"_s);
        const QString round = hold(target, u"2026-11-05"_s).value(0);
        QCOMPARE(m_practice->moveStudent(oldMembership, newMembership), int(Practice::Merged));
        const QString joined = m_practice->cardOf(newMembership);
        QVERIFY(m_practice->conflicts(lena, joined).isEmpty());
        QCOMPARE(m_practice->activeRound(lena, joined), round);
        QVERIFY(!find(tasksOf(m_practice->currentState(lena, joined)), b).isEmpty());
        QVERIFY(find(tasksOf(m_practice->currentState(lena, joined)), a).isEmpty());   // not given yet
    }

    void joiningSettlesEqualEndsOfTheRemainingCard()
    {
        // Fix round (SubQ Savant): the remaining card has two equal ends from two devices; the
        // join settles both, no conflict afterwards
        QString lena, oldMembership;
        const QString card = singleCard(u"Lena"_s, &lena, &oldMembership);
        const QString a = m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString base = hold(card, u"2026-11-03"_s).value(0);
        const QString here = hold(card, u"2026-11-10"_s).value(0);
        closingFromOtherDevice(lena, card, base, m_practice->closing(here).value(u"public_state"_s).toMap(),
                               u"2026-11-10T17:00:00.000Z"_s);
        const QString newMembership = join(addLessonRecord(1, 3), lena);
        const QString target = m_practice->ensureCard(newMembership);
        const QString b = m_practice->addTask(target, lena, u"Theorie"_s);
        hold(target, u"2026-11-05"_s);
        QCOMPARE(m_practice->moveStudent(oldMembership, newMembership), int(Practice::Merged));
        const QString joined = m_practice->cardOf(newMembership);
        QVERIFY(m_practice->conflicts(lena, joined).isEmpty());
        const QVariantList shown = tasksOf(m_practice->currentState(lena, joined));
        QVERIFY(!find(shown, a).isEmpty() && !find(shown, b).isEmpty());
    }

    void preparedLessonOfTheNewLessonIsJoinedToo()
    {
        // Fix round (SubQ Savant): a prepared lesson is content as well; it stays reachable
        QString lena, oldMembership;
        const QString card = singleCard(u"Lena"_s, &lena, &oldMembership);
        m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString newMembership = join(addLessonRecord(1, 3), lena);
        const QString target = m_practice->ensureCard(newMembership);
        const QString prepared = m_practice->addLesson(target, u"2026-11-20"_s);
        QVERIFY(!prepared.isEmpty());
        QVERIFY(m_practice->moveStudent(oldMembership, newMembership) != int(Practice::NotMoved));
        QCOMPARE(m_practice->lesson(prepared).value(u"card_id"_s).toString(), m_practice->cardOf(newMembership));
    }

    void joinIsNoLessonInTheHistory()
    {
        // Fix round (SubQ Savant): the joined closing is no lesson; the test-mode history shows
        // only real lessons with their date
        const QString student = addStudent(u"Ben"_s);
        const QString monday = join(addLessonRecord(1, 0), student);
        const QString thursday = join(addLessonRecord(1, 3), student);
        const QString card = m_practice->ensureCard(monday);
        const QString otherCard = m_practice->ensureCard(thursday);
        m_practice->addTask(card, student, u"Sonate"_s);
        m_practice->addTask(otherCard, student, u"Etüde"_s);
        hold(card, u"2026-11-02"_s);
        hold(otherCard, u"2026-11-05"_s);
        QVERIFY(m_practice->linkLessons(monday, thursday));
        const QVariantList lessons = m_data->practiceLessons(monday);
        QCOMPARE(lessons.size(), 2);
        for (const QVariant &v : lessons)
            QVERIFY(!v.toMap().value(u"date"_s).toString().isEmpty());
    }

    void linkedCardsKeepTheirMarks()
    {
        // Marks of the version before are whole lists, each about its own card. Linked, the list
        // of one card must not count as "taken back" for the tasks of the other (review round 3)
        const QString student = addStudent(u"Ben"_s);
        const QString monday = join(addLessonRecord(1, 0), student);
        const QString thursday = join(addLessonRecord(1, 3), student);
        const QString card = m_practice->ensureCard(monday);
        const QString otherCard = m_practice->ensureCard(thursday);
        const QString sonata = m_practice->addTask(card, student, u"Sonate"_s);
        const QString etude = m_practice->addTask(otherCard, student, u"Etüde"_s);
        const QString song = m_practice->addTask(otherCard, student, u"Lied"_s);
        const auto lesson = [&](const QString &on, const QString &day, const QString &marks) {
            return !m_store->create(u"lesson_entry"_s, { { u"card_id"_s, on }, { u"date"_s, day }, { u"state"_s, 0 }, { u"dran"_s, marks } }).isEmpty();
        };
        QVERIFY(lesson(card, u"2026-11-09"_s, u"[\"%1\"]"_s.arg(sonata)));
        QVERIFY(lesson(otherCard, u"2026-11-12"_s, u"[\"%1\",\"%2\"]"_s.arg(etude, song)));
        QVERIFY(lesson(card, u"2026-11-16"_s, QString()));
        QVERIFY(lesson(otherCard, u"2026-11-19"_s, u"{\"taken\":[\"%1\"]}"_s.arg(song)));   // the new form
        QVERIFY(m_practice->linkLessons(monday, thursday));
        const auto due = [&](const QString &day) {
            const QStringList ids = m_practice->dueTasks(card, day);
            return QSet<QString>(ids.begin(), ids.end());
        };
        QCOMPARE(due(u"2026-11-09"_s), (QSet<QString> { sonata }));
        QCOMPARE(due(u"2026-11-12"_s), (QSet<QString> { sonata, etude, song }));
        QCOMPARE(due(u"2026-11-20"_s), (QSet<QString> { sonata, etude }));
    }

    void linkedCardsWithHistoryJoinWithoutConflict()
    {
        // Linking two lessons that both have closings already: one card, both histories, no
        // conflict from two chains
        const QString student = addStudent(u"Ben"_s);
        const QString monday = join(addLessonRecord(1, 0), student);
        const QString thursday = join(addLessonRecord(1, 3), student);
        const QString card = m_practice->ensureCard(monday);
        const QString otherCard = m_practice->ensureCard(thursday);
        m_practice->addTask(card, student, u"Sonate"_s);
        m_practice->addTask(otherCard, student, u"Etüde"_s);
        hold(card, u"2026-11-02"_s);
        hold(otherCard, u"2026-11-05"_s);
        QVERIFY(m_practice->linkLessons(monday, thursday));
        QVERIFY(m_practice->conflicts(student, card).isEmpty());
        QCOMPARE(tasksOf(m_practice->currentState(student, card)).size(), 2);
    }

    void feedbackOfARoundIsNotOverwrittenByAnother()
    {
        // I-12, §7.11: one answer per task and round; an old answer for an earlier round does
        // not replace the answer of a newer round
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        const QString r1 = hold(card, u"2026-11-03"_s).value(0);
        const QString r2 = hold(card, u"2026-11-10"_s).value(0);
        QVERIFY(m_practice->recordFeedback(t, mia, r2, 3, 3, false, 5000));
        QVERIFY(m_practice->recordFeedback(t, mia, r1, 1, 1, false, 9000));   // late, from an offline phone
        const QVariantList answers = m_practice->feedback(t, mia);
        QCOMPARE(answers.size(), 2);
        QCOMPARE(answers.last().toMap().value(u"round"_s).toString(), r2);
        QCOMPARE(answers.last().toMap().value(u"practised"_s).toInt(), 3);
        // The same round answered again: the newer answer counts
        QVERIFY(m_practice->recordFeedback(t, mia, r2, 2, 2, false, 6000));
        QCOMPARE(m_practice->feedback(t, mia).last().toMap().value(u"practised"_s).toInt(), 2);
        QVERIFY(m_practice->recordFeedback(t, mia, r2, 1, 1, false, 5500));   // older than the last
        QCOMPARE(m_practice->feedback(t, mia).last().toMap().value(u"practised"_s).toInt(), 2);
    }

    void feedbackFromTwoDevicesIsOneAnswer()
    {
        // I-12 across devices (review: all three reviewers): two devices take in answers for the
        // same task and round while offline. After the sync there is one answer per round, the
        // newest, on both devices; the same answer taken in twice is one record
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        const QString round = hold(card, u"2026-11-03"_s).value(0);
        const QList<Change> shared = m_store->changesSince({});
        const QString deviceA = m_db->deviceId();
        const qint64 sharedSeq = m_store->changesOf(deviceA, 0).size();
        QVERIFY(m_practice->recordFeedback(t, mia, round, 3, 3, false, 3000));   // device A: the newest answer
        const QList<Change> fromA = m_store->changesOf(deviceA, sharedSeq);
        QVERIFY(!fromA.isEmpty());

        delete m_practice;   // one DataService at a time: now device B
        m_practice = nullptr;
        delete m_data;
        m_data = nullptr;
        QList<Change> fromB;
        {
            Database b;
            QVERIFY(DatabaseTestAccess::openTestMode(b, m_dir.filePath(u"feedback-b.db"_s), nullptr));
            Store sb(&b);
            QVERIFY(sb.applyRemote(shared) >= 0);
            DataService dataB(&sb, nullptr);
            Practice practiceB(&dataB);
            QVERIFY(practiceB.recordFeedback(t, mia, round, 1, 1, false, 2000));   // an older answer
            QVERIFY(practiceB.recordFeedback(t, mia, round, 3, 3, false, 3000));   // the same answer as on A
            fromB = sb.changesOf(b.deviceId(), 0);
            QVERIFY(sb.applyRemote(fromA) >= 0);
            const QVariantList answers = practiceB.feedback(t, mia);
            QCOMPARE(answers.size(), 1);
            QCOMPARE(answers.first().toMap().value(u"practised"_s).toInt(), 3);
            QCOMPARE(answers.first().toMap().value(u"at"_s).toLongLong(), 3000);
            QCOMPARE(sb.select(u"task_feedback"_s, u"at = 3000"_s).size(), 1);   // taken in twice, one record
        }
        m_data = new DataService(m_store, nullptr);
        m_practice = new Practice(m_data);
        QVERIFY(m_store->applyRemote(fromB) >= 0);
        const QVariantList answers = m_practice->feedback(t, mia);
        QCOMPARE(answers.size(), 1);
        QCOMPARE(answers.first().toMap().value(u"practised"_s).toInt(), 3);
        QCOMPARE(answers.first().toMap().value(u"at"_s).toLongLong(), 3000);
        // An answer, once taken in, is never changed
        const QString id = m_store->select(u"task_feedback"_s, u"at = 3000"_s).value(0).value(u"id"_s).toString();
        QVERIFY(!m_store->update(u"task_feedback"_s, id, { { u"practised"_s, 1 } }));
    }

    void feedbackAtTheSameInstantFromTwoDevicesAgrees()
    {
        // Fix round (both reviewers): two devices take in different answers with the same time
        // for the same round. Both end up with the same single answer
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        const QString round = hold(card, u"2026-11-03"_s).value(0);
        const QList<Change> shared = m_store->changesSince({});
        const QString deviceA = m_db->deviceId();
        const qint64 sharedSeq = m_store->changesOf(deviceA, 0).size();
        QVERIFY(m_practice->recordFeedback(t, mia, round, 3, 3, false, 1000));
        const QList<Change> fromA = m_store->changesOf(deviceA, sharedSeq);
        QVariantMap seenOnB;
        delete m_practice;
        m_practice = nullptr;
        delete m_data;
        m_data = nullptr;
        QList<Change> fromB;
        {
            Database b;
            QVERIFY(DatabaseTestAccess::openTestMode(b, m_dir.filePath(u"feedback-same-b.db"_s), nullptr));
            Store sb(&b);
            QVERIFY(sb.applyRemote(shared) >= 0);
            DataService dataB(&sb, nullptr);
            Practice practiceB(&dataB);
            QVERIFY(practiceB.recordFeedback(t, mia, round, 1, 1, false, 1000));
            fromB = sb.changesOf(b.deviceId(), 0);
            QVERIFY(sb.applyRemote(fromA) >= 0);
            QCOMPARE(practiceB.feedback(t, mia).size(), 1);
            seenOnB = practiceB.feedback(t, mia).first().toMap();
        }
        m_data = new DataService(m_store, nullptr);
        m_practice = new Practice(m_data);
        QVERIFY(m_store->applyRemote(fromB) >= 0);
        QCOMPARE(m_practice->feedback(t, mia).size(), 1);
        QCOMPARE(m_practice->feedback(t, mia).first().toMap(), seenOnB);
    }

    void feedbackOnlyForARoundTheTaskWasGivenIn()
    {
        // Fix round (ChatGPT; SubQ Savant: later): an answer belongs to a real round in which the
        // task was given – not to a correction, a choice or a closing without a round; a task
        // added by correction (A1) belongs to the round it was corrected into
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        const QString round = hold(card, u"2026-11-03"_s).value(0);
        const QString later = m_practice->addTask(card, mia, u"Später dazu"_s);   // not given in that round
        const QString forgotten = m_practice->addTask(card, mia, u"Vergessen"_s);
        const QString correction = m_practice->correct(mia, card, at(u"2026-11-04"_s), { forgotten });
        QVERIFY(!correction.isEmpty());
        QVERIFY(!m_practice->recordFeedback(t, mia, correction, 1, 1, false, 1000));
        QVERIFY(!m_practice->recordFeedback(later, mia, round, 1, 1, false, 1000));
        QVERIFY(m_practice->recordFeedback(forgotten, mia, round, 1, 1, false, 1000));
        QVERIFY(m_practice->recordFeedback(t, mia, round, 1, 1, false, 1000));
        QVERIFY(m_practice->setTasksEnabled(card, false));
        const QString resting = hold(card, u"2026-11-10"_s).value(0);   // no round
        QVERIFY(!m_practice->recordFeedback(t, mia, resting, 1, 1, false, 2000));
    }

    void feedbackOnlyForTheTasksRoundAndStudent()
    {
        // Review (DeepSeek): an answer belongs to a round of this student on the task's card
        QString mia, ida;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString other = singleCard(u"Ida"_s, &ida);
        const QString t = m_practice->addTask(card, mia, u"Walzer"_s);
        m_practice->addTask(other, ida, u"Etüde"_s);
        const QString round = hold(card, u"2026-11-03"_s).value(0);
        const QString idasRound = hold(other, u"2026-11-03"_s).value(0);
        QVERIFY(!m_practice->recordFeedback(t, mia, idasRound, 1, 1, false, 1000));   // another student's round
        QVERIFY(!m_practice->recordFeedback(t, ida, round, 1, 1, false, 1000));       // not her task
        QVERIFY(!m_practice->recordFeedback(t, mia, u"no-such-round"_s, 1, 1, false, 1000));
        QVERIFY(m_practice->recordFeedback(t, mia, round, 1, 1, false, 1000));
    }
};

QTEST_GUILESS_MAIN(TestPractice)
#include "tst_practice.moc"
