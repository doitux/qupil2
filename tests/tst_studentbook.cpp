// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

// The student's practice book with the task model of schema 9 (roadmap phase 4, D-15): what
// goes into the student's files and where the answers land. Invented data only.

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QThread>
#include <QSemaphore>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>
#include <numeric>

#include "AnswerMerge.h"
#include "Clock.h"
#include "DataService.h"
#include "Database.h"
#include "OldAppName.h"
#include "Practice.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace Qupil {
//! Test access to the guarded schema-9 path, exactly as test mode opens it
class DatabaseTestAccess
{
public:
    static bool openTestMode(Database &db, const QString &path, QString *error) { return db.openInternal(path, 9, true, error); }
};
} // namespace Qupil

using namespace Qupil;

class TestStudentBook : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Database *m_db = nullptr;
    Store *m_store = nullptr;
    DataService *m_data = nullptr;
    Practice *m_practice = nullptr;
    QString m_student;
    QString m_card;
    QString m_membership;

    QString addStudent(const QString &forename)
    {
        return m_store->create(u"student"_s, { { u"forename"_s, forename }, { u"surname"_s, u"Beispiel"_s },
                                               { u"instrument"_s, u"Viola"_s } });
    }
    QString addLesson(int kind, int weekday, const QString &title)
    {
        return m_store->create(u"lesson"_s, { { u"kind"_s, kind }, { u"weekday"_s, weekday }, { u"start_time"_s, u"15:30"_s },
                                              { u"end_time"_s, u"16:30"_s }, { u"name"_s, title } });
    }
    QString join(const QString &lesson, const QString &student)
    {
        return m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
                                                  { u"start_date"_s, u"2026-09-01"_s } });
    }
    QString couple(const QString &student, const QVariantMap &more = {})
    {
        QVariantMap fields { { u"student_id"_s, student }, { u"server"_s, u"https://cloud.example.org"_s },
                             { u"share_id"_s, u"7"_s }, { u"token"_s, u"TOKEN"_s }, { u"created"_s, u"2026-11-01"_s } };
        fields.insert(more);
        return m_store->create(u"coupling"_s, fields);
    }
    static QDateTime at(const QString &day) { return QDateTime(QDate::fromString(day, Qt::ISODate), QTime(16, 0)); }
    //! Closes the lesson of the day and returns the student's closing (the round)
    QString hold(const QString &card, const QString &day)
    {
        return m_practice->closeLesson(m_practice->addLesson(card, day), at(day)).value(0);
    }
    static QJsonObject byId(const QJsonArray &list, const QString &id)
    {
        for (const QJsonValue &v : list)
            if (v.toObject().value(u"id"_s).toString() == id)
                return v.toObject();
        return {};
    }
    static QJsonObject card(const QJsonObject &book, int i = 0) { return book.value(u"cards"_s).toArray().at(i).toObject(); }
    static QJsonArray tasksOf(const QJsonObject &card) { return card.value(u"tasks"_s).toArray(); }
    static QVariantMap answer(const QString &task, const QString &round, int practised, int works, qint64 at, bool done = false)
    {
        return { { u"task"_s, task }, { u"round"_s, round }, { u"practised"_s, practised }, { u"works"_s, works },
                 { u"done"_s, done }, { u"at"_s, double(at) } };
    }
    static qint64 ms(const QString &day, int hour = 18) { return QDateTime(QDate::fromString(day, Qt::ISODate), QTime(hour, 0)).toMSecsSinceEpoch(); }

private slots:
    void init()
    {
        delete m_practice;
        delete m_data;
        delete m_store;
        delete m_db;
        Clock::pretend(QDate(2026, 11, 20), QTime(12, 0));
        QFile::remove(m_dir.filePath(u"book.db"_s));
        m_db = new Database;
        QString error;
        QVERIFY2(DatabaseTestAccess::openTestMode(*m_db, m_dir.filePath(u"book.db"_s), &error), qPrintable(error));
        m_store = new Store(m_db);
        m_data = new DataService(m_store, nullptr);
        m_practice = new Practice(m_data);
        QVERIFY(m_practice->available());
        m_student = addStudent(u"Lena"_s);
        m_membership = join(addLesson(1, 1, u"EU-60-Rau-LenBei"_s), m_student);
        m_card = m_practice->ensureCard(m_membership);
    }
    void cleanupTestCase()
    {
        Clock::pretend({});
        delete m_practice;
        delete m_data;
        delete m_store;
        delete m_db;
    }

    // ------------------------------------------------------------ what goes to the student

    void whatTheStudentGets()
    {
        QVERIFY(m_data->practiceBooklet(m_student).isEmpty());   // not coupled
        couple(m_student);
        m_data->setSetting(u"booklet_teacher_name"_s, u"Frau Rau"_s);
        const QString on = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString slow = m_practice->addPoint(on, u"Takt 17–24 langsam"_s);
        const QString known = m_practice->addPoint(on, u"Takt 1–16 auswendig"_s);
        const QString pause = m_practice->addTask(m_card, m_student, u"Tonleiter"_s);
        const QString finish = m_practice->addTask(m_card, m_student, u"Menuett"_s);
        const QString todo = m_practice->addTask(m_card, m_student, u"Noten besorgen"_s, Practice::ToDo);
        hold(m_card, u"2026-11-10"_s);
        QVERIFY(m_practice->tickPoint(known, u"2026-11-17"_s));
        QVERIFY(m_practice->setTaskState(pause, Practice::Paused, u"2027-01-15"_s));
        QVERIFY(m_practice->setTaskState(finish, Practice::Finished));
        const QString round = hold(m_card, u"2026-11-17"_s);

        const QJsonObject b = m_data->practiceBooklet(m_student);
        QCOMPARE(b.value(u"format"_s).toInt(), 2);
        QCOMPARE(b.value(u"teacher"_s).toString(), u"Frau Rau"_s);
        QCOMPARE(b.value(u"student"_s).toString(), u"Lena"_s);
        QCOMPARE(b.value(u"next"_s).toArray().size(), 3);
        QCOMPARE(b.value(u"cards"_s).toArray().size(), 1);
        const QJsonObject c = card(b);
        QCOMPARE(c.value(u"id"_s).toString(), m_card);
        QCOMPARE(c.value(u"round"_s).toString(), round);
        QCOMPARE(c.value(u"date"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(c.value(u"lesson"_s).toString(), u"single"_s);
        QCOMPARE(c.value(u"weekdays"_s).toArray(), QJsonArray { 1 });
        // In the teacher's order, each with its state
        const QJsonArray tasks = tasksOf(c);
        QCOMPARE(tasks.size(), 4);
        QCOMPARE(tasks.at(0).toObject().value(u"id"_s).toString(), on);
        const QJsonObject bourree = byId(tasks, on);
        QCOMPARE(bourree.value(u"title"_s).toString(), u"Bourrée"_s);
        QCOMPARE(bourree.value(u"kind"_s).toString(), u"practice"_s);
        QCOMPARE(bourree.value(u"state"_s).toString(), u"active"_s);
        QCOMPARE(bourree.value(u"answer"_s).toBool(), true);
        const QJsonArray points = bourree.value(u"points"_s).toArray();
        QCOMPARE(points.size(), 2);
        QCOMPARE(byId(points, slow).value(u"text"_s).toString(), u"Takt 17–24 langsam"_s);
        QCOMPARE(byId(points, slow).value(u"done"_s).toString(), QString());
        QCOMPARE(byId(points, known).value(u"done"_s).toString(), u"2026-11-17"_s);
        // Paused and finished ones come along, but ask for no answer (D-15)
        QCOMPARE(byId(tasks, pause).value(u"state"_s).toString(), u"paused"_s);
        QCOMPARE(byId(tasks, pause).value(u"until"_s).toString(), u"2027-01-15"_s);
        QCOMPARE(byId(tasks, pause).value(u"answer"_s).toBool(true), false);
        QCOMPARE(byId(tasks, finish).value(u"state"_s).toString(), u"done"_s);
        QCOMPARE(byId(tasks, finish).value(u"answer"_s).toBool(true), false);
        QCOMPARE(byId(tasks, todo).value(u"kind"_s).toString(), u"todo"_s);
    }

    void nothingPrivateLeaves()
    {
        // S4: what a lesson never gave, what is private, notes, the preparation, other students
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Sarabande"_s);
        m_practice->addPoint(t, u"Wirkt geheim müde"_s, true);
        const QString later = m_practice->addPoint(t, u"Erst öffentlich"_s);
        const QString secret = m_practice->addTask(m_card, m_student, u"Geheimer Wettbewerb"_s);
        QVERIFY(m_practice->setTaskPrivate(secret, true));
        m_practice->addTask(m_card, m_student, u"Geplantes Stück"_s, Practice::Practise, Practice::Planned);
        m_data->addNote(m_membership, u"2026-11-17"_s, u"Geheime Notiz"_s, false);
        m_store->update(u"student"_s, m_student, { { u"notes"_s, u"Geheim privat"_s }, { u"mother_phone"_s, u"0123456"_s } });
        const QString other = addStudent(u"Fremdkind"_s);
        const QString otherCard = m_practice->ensureCard(join(addLesson(1, 2, u"EU-30-Rau-Fremd"_s), other));
        m_practice->addTask(otherCard, other, u"Fremde Aufgabe"_s);
        hold(otherCard, u"2026-11-17"_s);
        hold(m_card, u"2026-11-17"_s);
        // Written down after the lesson: a draft until the next one (D-05)
        m_practice->addPoint(t, u"Erst nächste Stunde"_s);
        QVERIFY(m_practice->setPointPrivate(later, true));
        for (const QJsonObject &b : { m_data->practiceBooklet(m_student), m_data->bookletContent(m_student) }) {
            const QByteArray json = QJsonDocument(b).toJson();
            QVERIFY(json.contains("Sarabande"));
            for (const char *text : { "eheim", "Erst öffentlich", "Erst nächste", "Geplantes", "Fremd", "0123456", "Rau-", "Beispiel" })
                QVERIFY2(!json.contains(text), text);
        }
    }

    void cardsOfTwoLessons()
    {
        // A single lesson and an ensemble: two parts, in the order of the week; a lesson that
        // ended is not in it any more. The title of a lesson (it holds names) never leaves
        couple(m_student);
        const QString group = m_practice->ensureCard(join(addLesson(3, 3, u"GU-60-Rau-JM"_s), m_student));
        const QString ended = join(addLesson(1, 0, u"EU-30-Rau-LenBei"_s), m_student);
        const QString endedCard = m_practice->ensureCard(ended);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addTask(group, m_student, u"Kanon"_s);
        m_practice->addTask(endedCard, m_student, u"Altes"_s);
        hold(m_card, u"2026-11-17"_s);
        hold(group, u"2026-11-19"_s);
        hold(endedCard, u"2026-11-16"_s);
        QVERIFY(m_store->update(u"membership"_s, ended, { { u"end_date"_s, u"2026-11-18"_s } }));
        const QJsonObject b = m_data->practiceBooklet(m_student);
        QCOMPARE(b.value(u"cards"_s).toArray().size(), 2);
        QCOMPARE(card(b, 0).value(u"id"_s).toString(), m_card);
        QCOMPARE(card(b, 1).value(u"id"_s).toString(), group);
        QCOMPARE(card(b, 1).value(u"lesson"_s).toString(), u"ensemble"_s);
        QCOMPARE(card(b, 1).value(u"weekdays"_s).toArray(), QJsonArray { 3 });
        QCOMPARE(card(b, 1).value(u"start"_s).toString(), u"15:30"_s);
        QVERIFY(!QJsonDocument(b).toJson().contains("Altes"));
    }

    void aBrokenChainLeavesTheFiles()
    {
        // OP-10: closings in a circle: nobody can say what counts. No empty file then
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Polka"_s);
        QVERIFY(m_data->bookletReady(m_student));   // no lesson yet: an empty book is right
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"cards"_s).toArray().size(), 0);
        const QString a = hold(m_card, u"2026-11-10"_s);
        m_practice->addPoint(t, u"Takt 1–8"_s);
        const QString b = hold(m_card, u"2026-11-17"_s);
        QVERIFY(m_data->bookletReady(m_student));
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"UPDATE lesson_close SET predecessor = '%1' WHERE id = '%2'"_s.arg(b, a)));
        QVERIFY(m_practice->currentState(m_student, m_card).isEmpty());
        QVERIFY(!m_data->bookletReady(m_student));
        QVERIFY(m_data->practiceBooklet(m_student).isEmpty());
        QVERIFY(m_data->bookletContent(m_student).isEmpty());
        // The teacher chooses: written again
        QVERIFY(!m_practice->choose(m_student, m_card, b, at(u"2026-11-18"_s)).isEmpty());
        QVERIFY(m_data->bookletReady(m_student));
        QCOMPARE(tasksOf(card(m_data->practiceBooklet(m_student))).size(), 1);
    }

    void anUnreadableClosingLeavesTheFiles()
    {
        // The chain is fine, what the closing gave cannot be read: that is no empty book
        // (review round 1 of phase 4)
        couple(m_student);
        const QString polka = m_practice->addTask(m_card, m_student, u"Polka"_s);
        QVERIFY(!m_practice->addPoint(polka, u"Langsam"_s).isEmpty());
        const QString round = hold(m_card, u"2026-11-17"_s);
        QCOMPARE(m_data->bookletContents(m_student).size(), 2);
        const auto holds = [&](const QString &state) {
            QSqlQuery q(m_db->connection());
            q.prepare(u"UPDATE lesson_close SET public_state = ? WHERE id = ?"_s);
            q.addBindValue(state);
            q.addBindValue(round);
            return q.exec();
        };
        const QString good = QString::fromUtf8(QJsonDocument::fromVariant(m_practice->currentState(m_student, m_card)).toJson(QJsonDocument::Compact));
        for (const QString &damaged : { u"{\"tasks\":[{"_s, u""_s, u"[1]"_s, u"{\"tasks\":5}"_s,
                                        // a list of what is no task, or a task with what is no point (review round 2)
                                        u"{\"tasks\":[5]}"_s, u"{\"tasks\":[{}]}"_s, u"{\"tasks\":[null]}"_s, u"{\"tasks\":[{\"id\":\"\",\"title\":\"Polka\",\"state\":1}]}"_s,
                                        u"{\"tasks\":[{\"id\":\"a\",\"title\":7,\"state\":1}]}"_s, u"{\"tasks\":[{\"id\":\"a\",\"title\":\"Polka\",\"state\":\"on\"}]}"_s,
                                        u"{\"tasks\":[{\"id\":\"a\",\"title\":\"Polka\",\"state\":1,\"points\":3}]}"_s,
                                        u"{\"tasks\":[{\"id\":\"a\",\"title\":\"Polka\",\"state\":1,\"points\":[3]}]}"_s }) {
            QVERIFY(holds(QString(damaged).replace(u"\"a\""_s, u'"' + polka + u'"')));   // a task that is here
            QVERIFY2(!m_data->bookletReady(m_student), qPrintable(damaged));
            QVERIFY(m_data->bookletContents(m_student).isEmpty());
        }
        // Nothing given is a state, and so is a task that is gone or private by now
        for (const QString &fine : { u"{}"_s, u"{\"tasks\":[]}"_s, good }) {
            QVERIFY(holds(fine));
            QVERIFY2(m_data->bookletReady(m_student), qPrintable(fine));
            QCOMPARE(m_data->bookletContents(m_student).size(), 2);
        }
        // The closing is here, the task or the point it names not yet: another device of the teacher
        // made it, and its part of the sync comes later (fresh check of round 6)
        const QVariantMap first = m_practice->currentState(m_student, m_card).value(u"tasks"_s).toList().first().toMap();
        const auto rename = [&](const QString &table, const QString &from, const QString &to) {
            QSqlQuery q(m_db->connection());
            q.prepare(u"UPDATE %1 SET id = ? WHERE id = ?"_s.arg(table));
            q.addBindValue(to);
            q.addBindValue(from);
            return q.exec() && q.numRowsAffected() == 1;
        };
        const QString taskId = first.value(u"id"_s).toString();
        QVERIFY(rename(u"practice_task"_s, taskId, u"elsewhere"_s));
        QVERIFY2(!m_data->bookletReady(m_student), "the task is not here yet");
        QVERIFY(rename(u"practice_task"_s, u"elsewhere"_s, taskId));
        const QString pointId = first.value(u"points"_s).toList().first().toMap().value(u"id"_s).toString();
        QVERIFY(rename(u"task_point"_s, pointId, u"elsewhere"_s));
        QVERIFY2(!m_data->bookletReady(m_student), "the point is not here yet");
        QVERIFY(rename(u"task_point"_s, u"elsewhere"_s, pointId));
        QVERIFY(m_data->bookletReady(m_student));
        // Neither does the internal state, which says what the lesson gave: when it cannot be read,
        // nobody can say that this task was not given (review round 4)
        const auto inside = [&](const QString &closing, const QString &state) {
            QSqlQuery q(m_db->connection());
            q.prepare(u"UPDATE lesson_close SET internal_state = ? WHERE id = ?"_s);
            q.addBindValue(state);
            q.addBindValue(closing);
            return q.exec();
        };
        const QString goodInside = m_store->get(u"lesson_close"_s, round).value(u"internal_state"_s).toString();
        for (const QString &damaged : { u""_s, u"{"_s, u"[]"_s, u"{\"tasks\":5}"_s, u"{\"tasks\":[{}]}"_s, u"{\"tasks\":[{\"id\":\"a\",\"state\":\"on\"}]}"_s,
                                        // what says that a task was not given is no yes or no (review round 5)
                                        u"{\"tasks\":[{\"id\":\"a\",\"state\":1}],\"resting\":\"yes\"}"_s, u"{\"tasks\":[{\"id\":\"a\",\"state\":1,\"private\":\"0\"}]}"_s,
                                        u"{\"tasks\":[{\"id\":\"a\",\"state\":1,\"resting\":[]}]}"_s }) {
            QVERIFY(inside(round, damaged));
            QVERIFY2(!m_data->bookletReady(m_student), qPrintable(u"internal "_s + damaged));
            QVERIFY(m_data->bookletContents(m_student).isEmpty());
        }
        // The same with the task the book shows: a state that cannot be read says nothing, also not
        // that it gave this one (review round 6)
        const QString shown = m_practice->currentState(m_student, m_card).value(u"tasks"_s).toList().first().toMap().value(u"id"_s).toString();
        for (const QString &damaged : { u"{\"tasks\":[{\"id\":\"%1\",\"state\":1}],\"resting\":\"yes\"}"_s, u"{\"tasks\":[{\"id\":\"%1\",\"state\":1,\"private\":\"yes\"}]}"_s,
                                        u"{\"tasks\":[{\"id\":\"%1\",\"state\":1},{}]}"_s }) {
            QVERIFY(inside(round, damaged.arg(shown)));
            QVERIFY2(!m_data->bookletReady(m_student), qPrintable(u"shown "_s + damaged));
        }
        // Another lesson says it gave the task: the damaged one holds nothing up
        QVERIFY(inside(round, goodInside));
        QVERIFY(!hold(m_card, u"2026-11-18"_s).isEmpty());
        QVERIFY(inside(round, u"{"_s));
        QVERIFY(m_data->bookletReady(m_student));
        QCOMPARE(tasksOf(card(m_data->practiceBooklet(m_student))).size(), 1);
        QVERIFY(inside(round, goodInside));
        QVERIFY(m_practice->setTaskPrivate(m_practice->currentState(m_student, m_card).value(u"tasks"_s).toList().first().toMap().value(u"id"_s).toString(), true));
        QVERIFY(m_data->bookletReady(m_student));
    }

    void coupledAfterLessonsWithoutTasks()
    {
        // "Aufgaben verwenden" was off when the lesson was closed, the student is coupled after
        // it: the closing holds no tasks. That is no broken chain – the book is empty, not missing
        // (without a file the app would say "ended by the teacher"; fresh check of phase 4)
        QVERIFY(m_practice->setTasksEnabled(m_card, false));
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());
        couple(m_student);
        QVERIFY(m_data->bookletReady(m_student));
        const QList<QJsonObject> files = m_data->bookletContents(m_student);
        QCOMPARE(files.size(), 2);
        QVERIFY(tasksOf(card(files.at(0))).isEmpty());
        QCOMPARE(files.at(1).value(u"tasks"_s).toArray().size(), 0);
        QCOMPARE(files.at(1).value(u"student"_s).toString(), u"Lena"_s);
    }

    void aLessonWithoutANewRound()
    {
        // The last running task was finished in the lesson: no round begins, but the lesson was
        // held. The practice days count since it, the round stays the one before (review round 1)
        couple(m_student);
        const QString ensembleMembership = join(addLesson(3, 3, u"GU-60-Rau-JM"_s), m_student);
        const QString ensemble = m_practice->ensureCard(ensembleMembership);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addTask(ensemble, m_student, u"Kanon"_s);
        const QString round = hold(m_card, u"2026-11-10"_s);
        hold(ensemble, u"2026-11-12"_s);
        const auto on = [] { return QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } }; };
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 3, 3, ms(u"2026-11-13"_s)) }, { { u"2026-11-13"_s, on() }, { u"2026-11-18"_s, on() } }));
        QVERIFY(m_practice->setTaskState(t, Practice::Finished));
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());
        QCOMPARE(m_practice->activeRound(m_student, m_card), round);
        const QVariantMap own = m_data->practiceDays(m_student, m_card);
        QCOMPARE(own.value(u"since"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(own.value(u"days"_s).toStringList(), QStringList { u"2026-11-18"_s });
        QCOMPARE(m_data->practiceDays(m_student, ensemble).value(u"days"_s).toStringList(), QStringList({ u"2026-11-13"_s, u"2026-11-18"_s }));
        const QJsonObject c = card(m_data->practiceBooklet(m_student));
        QCOMPARE(c.value(u"last"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(c.value(u"date"_s).toString(), u"2026-11-10"_s);
        // An older lesson closed later does not pull it back
        QVERIFY(!hold(m_card, u"2026-11-14"_s).isEmpty());
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"since"_s).toString(), u"2026-11-17"_s);
    }

    void aLessonThatGaveNothing()
    {
        // Lesson on Tuesday without any task, the ensemble on Thursday with one: a day between them
        // counts for the first one, so the student's app has to know it (review round 2, decision B)
        couple(m_student);
        const QString ensemble = m_practice->ensureCard(join(addLesson(3, 3, u"GU-60-Rau-JM"_s), m_student));
        m_practice->addTask(ensemble, m_student, u"Kanon"_s);
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"cards"_s).toArray().size(), 0);   // no lesson yet
        hold(m_card, u"2026-11-17"_s);
        hold(ensemble, u"2026-11-19"_s);
        const QJsonObject b = m_data->practiceBooklet(m_student);
        QCOMPARE(b.value(u"cards"_s).toArray().size(), 2);
        QCOMPARE(card(b, 0).value(u"id"_s).toString(), m_card);
        QCOMPARE(card(b, 0).value(u"last"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(tasksOf(card(b, 0)).size(), 0);
        QCOMPARE(tasksOf(card(b, 1)).size(), 1);
        QCOMPARE(m_data->bookletContent(m_student).value(u"tasks"_s).toArray().size(), 1);   // nothing more for old apps
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } } } }));
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(), QStringList { u"2026-11-18"_s });
        QVERIFY(m_data->practiceDays(m_student, ensemble).value(u"days"_s).toStringList().isEmpty());
        // "Aufgaben verwenden" was off before the student was coupled: the coupling counts more
        // (D-36, I-28), the lesson held since then belongs to it (review round 3)
        QVERIFY(m_practice->setTasksEnabled(m_card, false));
        QVERIFY(m_practice->taskManagementActive(m_student, m_card));
        QCOMPARE(card(m_data->practiceBooklet(m_student), 0).value(u"last"_s).toString(), u"2026-11-17"_s);
        // Where the question for the days is off, the lesson has nothing to say
        QVERIFY(m_store->update(u"coupling"_s, m_data->coupling(m_student).value(u"id"_s).toString(), { { u"allow_days"_s, 0 } }));
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"cards"_s).toArray().size(), 1);
    }

    void nothingPlannedLeaves()
    {
        // A task that is only planned, a point that is a draft: not for the student, even when a
        // damaged closing holds them (S4, D-15, D-05; review round 2)
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addPoint(t, u"Langsam"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        const QString draft = m_practice->addPoint(t, u"Entwurf"_s);
        const QString planned = m_practice->addTask(m_card, m_student, u"Gigue"_s, Practice::Practise, Practice::Planned);
        // Neither is one the lesson did not give, whatever the damaged closing says of its state
        // (review round 3): planned, and one noted as running after the lesson
        const QString claimed = m_practice->addTask(m_card, m_student, u"Gavotte"_s, Practice::Practise, Practice::Planned);
        const QString noted = m_practice->addTask(m_card, m_student, u"Rondo"_s);
        // A correction does not give what is only planned either
        QVERIFY(m_practice->correct(m_student, m_card, at(u"2026-11-18"_s), { planned }).isEmpty());
        QVariantMap state = m_practice->currentState(m_student, m_card);
        QVariantMap mine = state.value(u"tasks"_s).toList().first().toMap();
        mine.insert(u"points"_s, mine.value(u"points"_s).toList()
                                     << QVariant(QVariantMap { { u"id"_s, draft }, { u"text"_s, u"Entwurf"_s }, { u"done_on"_s, QString() } }));
        QVariantMap notYet = mine;
        notYet.insert({ { u"id"_s, planned }, { u"title"_s, u"Gigue"_s }, { u"state"_s, int(Practice::Planned) }, { u"points"_s, QVariantList() } });
        QVariantMap asRunning = mine;
        asRunning.insert({ { u"id"_s, claimed }, { u"title"_s, u"Gavotte"_s }, { u"points"_s, QVariantList() } });
        QVariantMap after = asRunning;
        after.insert({ { u"id"_s, noted }, { u"title"_s, u"Rondo"_s } });
        state.insert(u"tasks"_s, QVariantList { mine, notYet, asRunning, after });
        QVariantMap plannedAsRunning = notYet;   // its public state says planned, the internal one does not
        plannedAsRunning.insert(u"state"_s, int(Practice::Active));
        // Both states of the closing are damaged, so each guard has to hold by itself
        const auto json = [](const QVariantMap &m) { return QString::fromUtf8(QJsonDocument::fromVariant(m).toJson(QJsonDocument::Compact)); };
        QSqlQuery q(m_db->connection());
        q.prepare(u"UPDATE lesson_close SET public_state = ?, internal_state = ? WHERE id = ?"_s);
        q.addBindValue(json(state));
        q.addBindValue(json({ { u"tasks"_s, QVariantList { mine, plannedAsRunning } } }));
        q.addBindValue(round);
        QVERIFY(q.exec());
        QCOMPARE(m_data->bookletContents(m_student).size(), 2);
        for (const QJsonObject &file : m_data->bookletContents(m_student)) {
            const QString text = QString::fromUtf8(QJsonDocument(file).toJson());
            QVERIFY(text.contains(u"Bourrée"_s) && text.contains(u"Langsam"_s));
            QVERIFY2(!text.contains(u"Entwurf"_s), "draft");
            QVERIFY2(!text.contains(u"Gigue"_s), "planned");
            QVERIFY2(!text.contains(u"Gavotte"_s), "planned, said to be running");
            QVERIFY2(!text.contains(u"Rondo"_s), "noted after the lesson");
        }
    }

    void addedAfterALessonWithoutTasks()
    {
        // The first lesson was closed without a task, the forgotten one is added by a correction:
        // given, but no round asks for an answer. Both books have it; an old app that answers all
        // the same is not taken for a round, and its file is not kept waiting (review round 6)
        couple(m_student);
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());
        const QString forgotten = m_practice->addTask(m_card, m_student, u"Gavotte"_s);
        QVERIFY(!m_practice->addPoint(forgotten, u"Langsam beginnen"_s).isEmpty());
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-17"_s), { forgotten }).isEmpty());
        QCOMPARE(m_practice->activeRound(m_student, m_card), QString());
        const QJsonObject given = tasksOf(card(m_data->practiceBooklet(m_student))).at(0).toObject();
        QCOMPARE(given.value(u"title"_s).toString(), u"Gavotte"_s);
        QVERIFY(!given.value(u"answer"_s).toBool());
        const QJsonArray old = m_data->bookletContent(m_student).value(u"tasks"_s).toArray();
        QCOMPARE(old.size(), 1);
        QCOMPARE(old.at(0).toObject().value(u"title"_s).toString(), u"Gavotte"_s);
        QCOMPARE(old.at(0).toObject().value(u"date"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(old.at(0).toObject().value(u"answer"_s), QJsonValue(false));
        QCOMPARE(old.at(0).toObject().value(u"hints"_s).toArray().size(), given.value(u"points"_s).toArray().size());
        const QString name = old.at(0).toObject().value(u"id"_s).toString();
        bool kept = false;
        QVERIFY(!m_data->applyFeedback(m_student, { { name, QVariantMap { { u"practiced"_s, 3 }, { u"at"_s, ms(u"2026-11-18"_s) } } } }, {}, &kept));
        QVERIFY2(kept, "an answer to no round");
        QVERIFY(m_practice->feedback(forgotten, m_student).isEmpty());
        // Paused in the next lesson: not in the old book, as before
        QVERIFY(m_practice->setTaskState(forgotten, Practice::Paused));
        QVERIFY(!hold(m_card, u"2026-11-20"_s).isEmpty());
        QCOMPARE(tasksOf(card(m_data->practiceBooklet(m_student))).at(0).toObject().value(u"state"_s).toString(), u"paused"_s);
        QVERIFY(m_data->bookletContent(m_student).value(u"tasks"_s).toArray().isEmpty());
        QVERIFY(m_practice->setTaskState(forgotten, Practice::Active));
        // The next lesson asks for it, under a name of that round
        const QString round = hold(m_card, u"2026-11-24"_s);
        const QJsonObject asked = m_data->bookletContent(m_student).value(u"tasks"_s).toArray().at(0).toObject();
        QCOMPARE(asked.value(u"id"_s).toString(), Qupil::Booklet::oldAppName(forgotten, round));
        QVERIFY(!asked.contains(u"answer"_s));
    }

    void addedAfterALessonWithoutARound()
    {
        // The same with a round of an earlier lesson: what the correction adds was not given there,
        // so no answer to it goes to that round (review round 7)
        couple(m_student);
        const QString first = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-10"_s);
        QVERIFY(m_practice->setTaskState(first, Practice::Paused));
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());
        QCOMPARE(m_practice->activeRound(m_student, m_card), round);
        const QString forgotten = m_practice->addTask(m_card, m_student, u"Gavotte"_s);
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-17"_s), { forgotten }).isEmpty());
        const auto inBook = [&](const QString &id) {
            for (const QJsonValue &v : tasksOf(card(m_data->practiceBooklet(m_student))))
                if (v.toObject().value(u"id"_s).toString() == id)
                    return v.toObject();
            return QJsonObject();
        };
        QCOMPARE(inBook(forgotten).value(u"title"_s).toString(), u"Gavotte"_s);
        QVERIFY2(!inBook(forgotten).value(u"answer"_s).toBool(true), "asked for the round of the lesson before");
        const QJsonArray old = m_data->bookletContent(m_student).value(u"tasks"_s).toArray();
        QCOMPARE(old.size(), 1);
        QCOMPARE(old.at(0).toObject().value(u"answer"_s), QJsonValue(false));
        QCOMPARE(old.at(0).toObject().value(u"date"_s).toString(), u"2026-11-17"_s);
        // An answer all the same (an app that asked before): not taken for the older round
        QVERIFY(!m_data->applyAnswers(m_student, { answer(forgotten, round, 3, 3, ms(u"2026-11-18"_s)) }, {}));
        QVERIFY(m_practice->feedback(forgotten, m_student).isEmpty());
        // Corrected once more: still not
        const QString second = m_practice->addTask(m_card, m_student, u"Gigue"_s);
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-17"_s).addSecs(60), { second }).isEmpty());
        QVERIFY(!inBook(forgotten).value(u"answer"_s).toBool(true));
        QVERIFY(!inBook(second).value(u"answer"_s).toBool(true));
        // The next lesson asks for both; what is added to that one, a correction later too, belongs to its round
        const QString next = hold(m_card, u"2026-11-24"_s);
        QVERIFY(inBook(forgotten).value(u"answer"_s).toBool());
        const QString third = m_practice->addTask(m_card, m_student, u"Musette"_s);
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-24"_s), { third }).isEmpty());
        const QString fourth = m_practice->addTask(m_card, m_student, u"Rondeau"_s);
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-24"_s).addSecs(60), { fourth }).isEmpty());
        QVERIFY(inBook(third).value(u"answer"_s).toBool());
        QVERIFY(inBook(fourth).value(u"answer"_s).toBool());
        QVERIFY(m_data->applyAnswers(m_student, { answer(fourth, next, 3, 3, ms(u"2026-11-25"_s)) }, {}));
    }

    void addedAfterARestingLesson()
    {
        // Resting tasks: the student's state stays, with the answers to the round it is from. What a
        // correction of the resting lesson adds is not of that round (review round 7)
        couple(m_student);
        const QString first = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-10"_s);
        const QVariantMap coupling = m_data->coupling(m_student);
        QVERIFY(m_practice->setTasksEnabled(m_card, false));
        QVERIFY(m_store->update(u"coupling"_s, coupling.value(u"id"_s).toString(), { { u"ended"_s, u"2026-11-11"_s }, { u"share_id"_s, QString() } }));
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());
        QVERIFY(m_store->update(u"coupling"_s, coupling.value(u"id"_s).toString(), { { u"ended"_s, QString() } }));
        QCOMPARE(m_practice->activeRound(m_student, m_card), round);
        const QString forgotten = m_practice->addTask(m_card, m_student, u"Gavotte"_s);
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-17"_s), { forgotten }).isEmpty());
        QHash<QString, bool> asks;
        for (const QJsonValue &v : tasksOf(card(m_data->practiceBooklet(m_student))))
            asks.insert(v.toObject().value(u"id"_s).toString(), v.toObject().value(u"answer"_s).toBool());
        QCOMPARE(asks.size(), 2);
        QVERIFY2(asks.value(first), "the older round still asks for its own task");
        QVERIFY(!asks.value(forgotten));
    }

    void pausedBeforeItWasGiven()
    {
        // Paused or finished before any lesson gave it: the closing knows it inside, the student
        // never got it. Only the public state is damaged and claims it (S4, review round 4). The
        // same for a task of a lesson with resting tasks that a correction copied
        const QString resting = m_practice->addTask(m_card, m_student, u"Rondo"_s);
        const QString later = m_practice->addTask(m_card, m_student, u"Ländler"_s, Practice::Practise, Practice::Planned);
        QVERIFY(m_practice->setTasksEnabled(m_card, false));
        QVERIFY(!hold(m_card, u"2026-11-10"_s).isEmpty());
        couple(m_student);
        QVERIFY(m_practice->setTaskState(later, Practice::Active));
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-11"_s), { later }).isEmpty());
        QCOMPARE(tasksOf(card(m_data->practiceBooklet(m_student))).size(), 1);   // the correction gave that one
        const QString paused = m_practice->addTask(m_card, m_student, u"Gigue"_s);
        const QString finished = m_practice->addTask(m_card, m_student, u"Gavotte"_s);
        QVERIFY(m_practice->setTaskState(paused, Practice::Paused));
        QVERIFY(m_practice->setTaskState(finished, Practice::Finished));
        QVERIFY(m_practice->setTaskState(resting, Practice::Paused));
        const QString round = hold(m_card, u"2026-11-17"_s);
        QVariantMap state = m_practice->currentState(m_student, m_card);
        QVariantList tasks = state.value(u"tasks"_s).toList();
        QCOMPARE(tasks.size(), 1);
        for (const auto &[id, title] : { std::pair(paused, u"Gigue"_s), std::pair(finished, u"Gavotte"_s), std::pair(resting, u"Rondo"_s) }) {
            QVariantMap claimed = tasks.first().toMap();
            claimed.insert({ { u"id"_s, id }, { u"title"_s, title }, { u"points"_s, QVariantList() } });
            tasks << claimed;
        }
        state.insert(u"tasks"_s, tasks);
        QSqlQuery q(m_db->connection());
        q.prepare(u"UPDATE lesson_close SET public_state = ? WHERE id = ?"_s);
        q.addBindValue(QString::fromUtf8(QJsonDocument::fromVariant(state).toJson(QJsonDocument::Compact)));
        q.addBindValue(round);
        QVERIFY(q.exec());
        QCOMPARE(m_data->bookletContents(m_student).size(), 2);
        for (const QJsonObject &file : m_data->bookletContents(m_student)) {
            const QString text = QString::fromUtf8(QJsonDocument(file).toJson());
            QVERIFY(text.contains(u"Ländler"_s));
            QVERIFY2(!text.contains(u"Gigue"_s), "paused");
            QVERIFY2(!text.contains(u"Gavotte"_s), "finished");
            QVERIFY2(!text.contains(u"Rondo"_s), "resting");
        }
    }

    void givenStaysGiven()
    {
        // What a lesson gave stays with the student until the next one, also when the teacher puts
        // it back to "planned" meanwhile, after a correction, and after a lesson with resting tasks
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString forgotten = m_practice->addTask(m_card, m_student, u"Gigue"_s, Practice::Practise, Practice::Planned);
        hold(m_card, u"2026-11-10"_s);
        QVERIFY(m_practice->setTaskState(forgotten, Practice::Active));
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-11"_s), { forgotten }).isEmpty());
        QVERIFY(m_practice->setTasksEnabled(m_card, false));
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());   // not coupled yet: resting
        QVERIFY(m_practice->setTaskState(t, Practice::Planned));
        QVERIFY(m_practice->setTaskState(forgotten, Practice::Planned));
        couple(m_student);
        const QJsonArray tasks = tasksOf(card(m_data->practiceBooklet(m_student)));
        QCOMPARE(tasks.size(), 2);
        QCOMPARE(byId(tasks, t).value(u"title"_s).toString(), u"Bourrée"_s);
        QCOMPARE(byId(tasks, forgotten).value(u"state"_s).toString(), u"active"_s);
    }

    void aClosingNotHereYet()
    {
        // The lesson that gave the task comes from another device and has not arrived, one after it
        // (with resting tasks) has: what that one shows stays, nobody can say it was never given
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString given = hold(m_card, u"2026-11-10"_s);
        QVERIFY(m_practice->setTasksEnabled(m_card, false));
        QVERIFY(!hold(m_card, u"2026-11-17"_s).isEmpty());
        QSqlQuery q(m_db->connection());
        QVERIFY(q.exec(u"DELETE FROM lesson_close WHERE id = '%1'"_s.arg(given)));
        couple(m_student);
        const QJsonArray tasks = tasksOf(card(m_data->practiceBooklet(m_student)));
        QCOMPARE(tasks.size(), 1);
        QCOMPARE(byId(tasks, t).value(u"title"_s).toString(), u"Bourrée"_s);
        // Planned by now and no lesson known that gave it: that stays here
        QVERIFY(m_practice->setTaskState(t, Practice::Planned));
        QVERIFY(tasksOf(card(m_data->practiceBooklet(m_student))).isEmpty());
    }

    void onlyWhatBelongsToTheStudent()
    {
        // A closing with a task or a point of somebody else in it (damaged data): that stays here,
        // in both files (S4, review round 1)
        couple(m_student);
        const QString own = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addPoint(own, u"Langsam"_s);
        const QString second = m_practice->ensureCard(join(addLesson(3, 3, u"GU"_s), m_student));
        const QString elsewhere = m_practice->addTask(second, m_student, u"Kanon"_s);
        const QString other = addStudent(u"Ida"_s);
        const QString idasCard = m_practice->ensureCard(join(addLesson(1, 2, u"EU-30"_s), other));
        const QString foreign = m_practice->addTask(idasCard, other, u"Gigue"_s);
        const QString foreignPoint = m_practice->addPoint(foreign, u"Nur Ida"_s);
        hold(idasCard, u"2026-11-16"_s);   // given there, so no draft
        const QString round = hold(m_card, u"2026-11-17"_s);
        QVariantMap state = m_practice->currentState(m_student, m_card);
        QVariantList tasks = state.value(u"tasks"_s).toList();
        QCOMPARE(tasks.size(), 1);
        const QVariantMap point { { u"id"_s, foreignPoint }, { u"text"_s, u"Nur Ida"_s }, { u"done_on"_s, QString() } };
        QVariantMap mine = tasks.first().toMap();
        mine.insert(u"points"_s, mine.value(u"points"_s).toList() << QVariant(point));
        QVariantMap strange = mine;
        strange.insert(u"id"_s, foreign);
        strange.insert(u"title"_s, u"Gigue"_s);
        QVariantMap wrongCard = mine;
        wrongCard.insert(u"id"_s, elsewhere);
        wrongCard.insert(u"title"_s, u"Kanon"_s);
        state.insert(u"tasks"_s, QVariantList { mine, strange, wrongCard });
        // Both states of the closing are damaged, so each guard has to hold by itself
        const auto json = [](const QVariantMap &m) { return QString::fromUtf8(QJsonDocument::fromVariant(m).toJson(QJsonDocument::Compact)); };
        QSqlQuery q(m_db->connection());
        q.prepare(u"UPDATE lesson_close SET public_state = ?, internal_state = ? WHERE id = ?"_s);
        q.addBindValue(json(state));
        q.addBindValue(json(state));
        q.addBindValue(round);
        QVERIFY(q.exec());
        const QList<QJsonObject> files = m_data->bookletContents(m_student);
        QCOMPARE(files.size(), 2);
        for (const QJsonObject &file : files) {
            const QString text = QString::fromUtf8(QJsonDocument(file).toJson());
            QVERIFY(text.contains(u"Bourrée"_s) && text.contains(u"Langsam"_s));
            QVERIFY2(!text.contains(u"Gigue"_s) && !text.contains(u"Nur Ida"_s) && !text.contains(u"Kanon"_s)
                     && !text.contains(foreign) && !text.contains(foreignPoint), qPrintable(text));
        }
    }

    void whatADeviceDidNotSayStays()
    {
        // Review round 1: the new app chose "practised" and ticked, a device without those answers (an
        // old app, or one that was offline) then answers "works" only
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        const QString name = m_data->bookletContent(m_student).value(u"tasks"_s).toArray().at(0).toObject().value(u"id"_s).toString();
        const auto now = [&] {
            const QVariantMap f = m_practice->feedback(t, m_student).last().toMap();
            return u"%1 %2 %3"_s.arg(f.value(u"practised"_s).toInt()).arg(f.value(u"works"_s).toInt()).arg(f.value(u"done"_s).toBool() ? 1 : 0);
        };
        const QVariantMap first = answer(t, round, 2, 3, ms(u"2026-11-18"_s), true);
        const QVariantMap later { { u"name"_s, name }, { u"works"_s, 1 }, { u"at"_s, double(ms(u"2026-11-19"_s)) } };
        QVERIFY(m_data->applyAnswers(m_student, { first }, {}));
        QVERIFY(m_data->applyAnswers(m_student, { later }, {}));
        QCOMPARE(now(), u"2 1 1"_s);
        QVERIFY(!m_data->applyAnswers(m_student, { later, first }, {}));   // the same files again
        // The other way round: the older answer arrives after the newer one
        const QString second = hold(m_card, u"2026-11-18"_s);
        QVERIFY(m_data->applyAnswers(m_student, { QVariantMap { { u"task"_s, t }, { u"round"_s, second }, { u"works"_s, 1 }, { u"at"_s, double(ms(u"2026-11-19"_s)) } } }, {}));
        QCOMPARE(now(), u"0 1 0"_s);
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, second, 2, 3, ms(u"2026-11-18"_s, 20)),
                                                  QVariantMap { { u"task"_s, t }, { u"round"_s, second }, { u"works"_s, 1 }, { u"at"_s, double(ms(u"2026-11-19"_s)) } } }, {}));
        QCOMPARE(now(), u"2 1 0"_s);
        // Taken back on purpose: that is said, and counts
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, second, 0, 1, ms(u"2026-11-20"_s)) }, {}));
        QCOMPARE(now(), u"0 1 0"_s);
        // Two teacher devices stored something at the same instant: the answer that says more counts,
        // whichever was stored first
        const QString third = hold(m_card, u"2026-11-19"_s);
        QVERIFY(m_practice->recordFeedback(t, m_student, third, 2, 1, true, ms(u"2026-11-20"_s)));
        QVERIFY(m_practice->recordFeedback(t, m_student, third, 0, 1, false, ms(u"2026-11-20"_s)));
        QCOMPARE(now(), u"2 1 1"_s);
        // Two of the student's devices at the same instant: decided once, not anew at every look
        const QString fourth = hold(m_card, u"2026-11-20"_s);
        const QVariantMap one = answer(t, fourth, 1, 3, ms(u"2026-11-21"_s));
        const QVariantMap two = answer(t, fourth, 2, 0, ms(u"2026-11-21"_s));
        QVERIFY(m_data->applyAnswers(m_student, { one }, {}));
        m_data->applyAnswers(m_student, { one, two }, {});
        const QString decided = now();
        QVERIFY(!m_data->applyAnswers(m_student, { two, one }, {}));
        QVERIFY(!m_data->applyAnswers(m_student, { one, two }, {}));
        QCOMPARE(now(), decided);
        // A value nobody can choose is no answer at all
        QVERIFY(!m_data->applyAnswers(m_student, { answer(t, fourth, 99, 2, ms(u"2026-11-20"_s, 20)) }, {}));
        QCOMPARE(now(), decided);
    }

    void eachPartOfAnAnswerHasItsTime()
    {
        // Two devices one after another: the phone says "works" on Wednesday, the tablet on Thursday,
        // the phone "practised" on Friday – its old "works" is no newer for that (fresh check of round 1)
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        const auto at = [](const QString &day) { return QVariant(double(ms(day))); };
        const auto says = [&](const QVariantMap &parts, const QVariantMap &times, const QString &newest) {
            QVariantMap a = parts;
            a.insert({ { u"task"_s, t }, { u"round"_s, round }, { u"times"_s, times }, { u"at"_s, at(newest) } });
            return a;
        };
        const auto now = [&] {
            const QVariantMap f = m_practice->feedback(t, m_student).last().toMap();
            return u"%1 %2 %3"_s.arg(f.value(u"practised"_s).toInt()).arg(f.value(u"works"_s).toInt()).arg(f.value(u"done"_s).toBool() ? 1 : 0);
        };
        const QVariantMap phone = says({ { u"practised"_s, 3 }, { u"works"_s, 1 } },
                                       { { u"practised"_s, at(u"2026-11-20"_s) }, { u"works"_s, at(u"2026-11-18"_s) } }, u"2026-11-20"_s);
        const QVariantMap tablet = says({ { u"works"_s, 3 } }, { { u"works"_s, at(u"2026-11-19"_s) } }, u"2026-11-19"_s);
        QVERIFY(m_data->applyAnswers(m_student, { phone }, {}));
        QCOMPARE(now(), u"3 1 0"_s);
        QVERIFY(m_data->applyAnswers(m_student, { tablet }, {}));
        QCOMPARE(now(), u"3 3 0"_s);
        QVERIFY(!m_data->applyAnswers(m_student, { tablet, phone }, {}));   // the same files again
        QCOMPARE(now(), u"3 3 0"_s);
        // The student's other devices learn which word is how old
        const QJsonObject times = m_data->practiceBooklet(m_student).value(u"answers"_s).toArray().at(0).toObject().value(u"times"_s).toObject();
        QCOMPARE(times.value(u"works"_s).toDouble(), at(u"2026-11-19"_s).toDouble());
        QCOMPARE(times.value(u"practised"_s).toDouble(), at(u"2026-11-20"_s).toDouble());
        // Taken back on the tablet: that is a word too. It stays when only the phone's file can be read
        const QVariantMap cleared = says({ { u"practised"_s, 0 }, { u"works"_s, 3 } },
                                         { { u"practised"_s, at(u"2026-11-21"_s) }, { u"works"_s, at(u"2026-11-19"_s) } }, u"2026-11-21"_s);
        QVERIFY(m_data->applyAnswers(m_student, { phone, cleared }, {}));
        QCOMPARE(now(), u"0 3 0"_s);
        QVERIFY(!m_data->applyAnswers(m_student, { phone }, {}));
        QCOMPARE(now(), u"0 3 0"_s);
    }

    void everyOrderOfTheAnswersIsTheSame()
    {
        // What the devices said, read once each and in every order: one result, whichever file came
        // first and although the file is gone afterwards (review round 2). "Old": an app without
        // "not at all"
        couple(m_student);
        struct Said
        {
            bool old;
            QVariantMap parts;
            int hour;
        };
        const QList<QList<Said>> cases {
            { { false, { { u"practised"_s, 4 } }, 10 }, { false, { { u"practised"_s, 2 } }, 11 }, { true, { { u"practised"_s, 0 } }, 12 } },
            { { false, { { u"practised"_s, 3 } }, 10 }, { false, { { u"works"_s, 1 } }, 11 }, { false, { { u"practised"_s, 0 }, { u"done"_s, true } }, 12 },
              { true, { { u"practised"_s, 1 }, { u"works"_s, 0 } }, 11 } },
            { { true, { { u"practised"_s, 0 }, { u"works"_s, 2 } }, 10 }, { false, { { u"practised"_s, 4 } }, 9 }, { true, { { u"practised"_s, 3 } }, 8 },
              { false, { { u"practised"_s, 0 } }, 10 } },
        };
        QList<QStringList> tasks;   // a task of its own for each case and order
        for (int c = 0; c < cases.size(); ++c) {
            QStringList own;
            for (int i = 0, n = cases.at(c).size() == 3 ? 6 : 24; i < n; ++i)
                own << m_practice->addTask(m_card, m_student, u"%1-%2"_s.arg(c).arg(i));
            tasks << own;
        }
        const QString round = hold(m_card, u"2026-11-17"_s);
        const auto shown = [&](const QString &t) {
            const QVariantMap f = m_practice->feedback(t, m_student).value(0).toMap();
            return u"%1 %2 %3"_s.arg(f.value(u"practised"_s).toInt()).arg(f.value(u"works"_s).toInt()).arg(f.value(u"done"_s).toBool() ? 1 : 0);
        };
        const auto stored = [&](const QString &t) {
            QSqlQuery q(m_db->connection());
            q.prepare(u"SELECT COUNT(*) FROM task_feedback WHERE task_id = ?"_s);
            q.addBindValue(t);
            return q.exec() && q.next() ? q.value(0).toInt() : -1;
        };
        const QStringList expected { u"0 0 0"_s, u"0 1 1"_s, u"0 2 0"_s };
        for (int c = 0; c < cases.size(); ++c) {
            QList<int> order(cases.at(c).size());
            std::iota(order.begin(), order.end(), 0);
            int n = 0;
            do {
                const QString t = tasks.at(c).at(n++);
                QVariantList all;
                for (const int i : std::as_const(order)) {
                    const Said &s = cases.at(c).at(i);
                    QVariantMap a = s.parts;
                    a.insert(u"at"_s, double(ms(u"2026-11-19"_s, s.hour)));
                    if (s.old)
                        a.insert(u"name"_s, Qupil::Booklet::oldAppName(t, round));
                    else
                        a.insert({ { u"task"_s, t }, { u"round"_s, round } });
                    m_data->applyAnswers(m_student, { a }, {});   // its file is gone after that
                    all << a;
                }
                QStringList text;
                for (const int i : std::as_const(order))
                    text << QString::number(i);
                QVERIFY2(shown(t) == expected.at(c), qPrintable(u"case %1, order %2: %3"_s.arg(c).arg(text.join(u' '), shown(t))));
                QCOMPARE(stored(t), int(order.size()));
                // Read again: nothing new, no message
                QVERIFY(!m_data->applyAnswers(m_student, all, {}));
                QCOMPARE(stored(t), int(order.size()));
            } while (std::next_permutation(order.begin(), order.end()));
            QCOMPARE(n, tasks.at(c).size());
        }
    }

    void anAnswerForALessonNotHereYet()
    {
        // Another device of the teacher closed the lesson, this one has not heard of it: the answer
        // cannot be stored yet, so no file may go (fresh check of round 2) – also when the task is
        // as new as the lesson (review round 3). One for a task that was removed never will be, nor
        // one of long ago: they hold nothing up
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        bool kept = false;
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 3, 2, ms(u"2026-11-18"_s)) }, {}, &kept));
        QVERIFY(kept);
        QVERIFY(!m_data->applyAnswers(m_student, { answer(t, u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s, 3, 2, ms(u"2026-11-19"_s)) }, {}, &kept));
        QVERIFY(!kept);
        QVERIFY(!m_data->applyAnswers(m_student, { answer(u"0199a0b1-c2d3-7e4f-8a5b-6c7d8e9f0a1b"_s, u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s, 3, 2,
                                                          ms(u"2026-11-19"_s)) }, {}, &kept));
        QVERIFY2(!kept, "task and lesson unknown");
        QVERIFY(!m_data->applyAnswers(m_student, { answer(u"0199a0b1-c2d3-7e4f-8a5b-6c7d8e9f0a1b"_s, u"0199a0b1-c2d4-7123-8a5b-6c7d8e9f0a1b"_s, 3, 2,
                                                          ms(u"2026-07-01"_s)) }, {}, &kept));
        QVERIFY2(kept, "long ago");
        const QString gone = m_practice->addTask(m_card, m_student, u"Menuett"_s);
        QVERIFY(m_practice->removeTask(gone));
        QVERIFY(!m_data->applyAnswers(m_student, { answer(gone, round, 3, 2, ms(u"2026-11-19"_s)) }, {}, &kept));
        QVERIFY2(kept, "removed");
        // A forgotten task another device of the teacher added to the round by a correction, which
        // is not here yet: the task and the lesson are. It waits, and is taken once that came
        const QString forgotten = m_practice->addTask(m_card, m_student, u"Gavotte"_s);
        const QVariantList late { answer(forgotten, round, 2, 1, ms(u"2026-11-19"_s)) };
        QVERIFY(!m_data->applyAnswers(m_student, late, {}, &kept));
        QVERIFY2(!kept, "the correction is missing");
        QVERIFY(!m_practice->correct(m_student, m_card, at(u"2026-11-17"_s), { forgotten }).isEmpty());
        QVERIFY(m_data->applyAnswers(m_student, late, {}, &kept));
        QVERIFY(kept);
        // Another student's task never will be this one's
        const QString other = m_store->create(u"student"_s, { { u"forename"_s, u"Jonas"_s } });
        const QString theirs = m_practice->addTask(m_practice->ensureCard(join(addLesson(3, 3, u"GU-60-Rau-JM"_s), other)), other, u"Etüde"_s);
        QVERIFY(!theirs.isEmpty());
        QVERIFY(!m_data->applyAnswers(m_student, { answer(theirs, round, 3, 2, ms(u"2026-11-19"_s)) }, {}, &kept));
        QVERIFY2(kept, "another student's");
        // Not coupled any more: nothing taken in, nothing goes
        QVERIFY(m_store->update(u"coupling"_s, m_data->coupling(m_student).value(u"id"_s).toString(), { { u"ended"_s, u"2026-11-20"_s } }));
        QVERIFY(!m_data->applyAnswers(m_student, { answer(t, round, 1, 2, ms(u"2026-11-19"_s)) }, {}, &kept));
        QVERIFY(!kept);
    }

    void aWordAfterAnIgnoredOne()
    {
        // An old app whose clock is ahead sent its "nothing chosen" along: "not at all" stays. The
        // student's app has to know that time, else what the student chooses now is older than it
        // and disappears (review round 3)
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        const double ahead = double(ms(u"2026-11-21"_s));
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 4, 1, ms(u"2026-11-18"_s)) }, {}));
        const QVariantMap old { { u"name"_s, Qupil::Booklet::oldAppName(t, round) }, { u"practised"_s, 0 }, { u"works"_s, 2 }, { u"at"_s, ahead } };
        QVERIFY(m_data->applyAnswers(m_student, { old }, {}));
        for (const QJsonObject &file : m_data->bookletContents(m_student)) {
            const QJsonObject echo = file.value(u"answers"_s).toArray().at(0).toObject();
            QCOMPARE(echo.value(u"practised"_s).toInt(), 4);
            QCOMPARE(echo.value(u"times"_s).toObject().value(u"practised"_s).toDouble(), double(ms(u"2026-11-18"_s)));   // when it was said
            QVERIFY(Qupil::Booklet::latestKnown(echo, u"practised"_s) == ahead);
            QVERIFY(Qupil::Booklet::latestKnown(echo, u"works"_s) == ahead);
        }
        // Said after that: it stays, in whatever order the two come in
        QVariantMap now { { u"task"_s, t }, { u"round"_s, round }, { u"practised"_s, 3 }, { u"at"_s, ahead + 1 } };
        QVERIFY(m_data->applyAnswers(m_student, { now, old }, {}));
        QCOMPARE(m_practice->feedback(t, m_student).value(0).toMap().value(u"practised"_s).toInt(), 3);
    }

    void anOlderWordIsNoNews()
    {
        // A late file with an older word: kept, but nothing the teacher has to be told
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 3, 2, ms(u"2026-11-19"_s)) }, {}));
        QVERIFY(!m_data->applyAnswers(m_student, { answer(t, round, 1, 1, ms(u"2026-11-18"_s)) }, {}));
        QCOMPARE(m_practice->feedback(t, m_student).value(0).toMap().value(u"practised"_s).toInt(), 3);
        // The coupling's page knows the day of the last answer (review round 4)
        QCOMPARE(m_data->couplingDevices(m_student).value(u"lastAnswer"_s).toString(), u"2026-11-19"_s);
        // An old app's "nothing chosen" beside "not at all" only moves the time the next word has to
        // come after: the student's app hears of it, the teacher has no news (review round 4)
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 4, 2, ms(u"2026-11-20"_s)) }, {}));
        const double ignored = double(ms(u"2026-11-21"_s));
        const QVariantMap old { { u"name"_s, Qupil::Booklet::oldAppName(t, round) }, { u"practised"_s, 0 }, { u"at"_s, ignored } };
        QVERIFY(!m_data->applyAnswers(m_student, { old }, {}));
        const QJsonObject echo = m_data->practiceBooklet(m_student).value(u"answers"_s).toArray().at(0).toObject();
        QCOMPARE(echo.value(u"practised"_s).toInt(), 4);
        QVERIFY(Qupil::Booklet::latestKnown(echo, u"practised"_s) == ignored);
    }

    void oddDaysAreNoWord()
    {
        // As with the answers (review round 2): yes or no, and a time a later word can follow
        couple(m_student);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-17"_s);
        const auto say = [this](const QVariant &on, const QVariant &at) {
            return m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, QVariantMap { { u"on"_s, on }, { u"at"_s, at } } } });
        };
        const auto days = [this] { return m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(); };
        QVERIFY(say(true, 1000.0));
        for (const QVariant &on : { QVariant(u"no"_s), QVariant(0), QVariant() })
            QVERIFY(!say(on, 2000.0));
        for (const QVariant &at : { QVariant(1e300), QVariant(9007199254740992.0), QVariant(u"later"_s), QVariant(-1.0) })
            QVERIFY(!say(false, at));
        QCOMPARE(days(), QStringList { u"2026-11-18"_s });
        QVERIFY(say(false, 1001.0));
        QVERIFY(days().isEmpty());
    }

    void openSinceTheFirstLesson()
    {
        // I-22: "open since" stays, in both files (review round 1)
        couple(m_student);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-10"_s);
        m_practice->addTask(m_card, m_student, u"Gigue"_s);
        hold(m_card, u"2026-11-17"_s);
        const QJsonArray tasks = tasksOf(card(m_data->practiceBooklet(m_student)));
        QCOMPARE(tasks.at(0).toObject().value(u"since"_s).toString(), u"2026-11-10"_s);
        QCOMPARE(tasks.at(1).toObject().value(u"since"_s).toString(), u"2026-11-17"_s);
        const QJsonArray old = m_data->bookletContent(m_student).value(u"tasks"_s).toArray();
        QCOMPARE(old.at(0).toObject().value(u"since"_s).toString(), u"2026-11-10"_s);
        QCOMPARE(old.at(0).toObject().value(u"date"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(old.at(1).toObject().value(u"since"_s).toString(), u"2026-11-17"_s);
    }

    void daysOfLongAgoAreGone()
    {
        // Also when no new day comes that would clean up (review round 1)
        const QString c = couple(m_student);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        QVERIFY(!hold(m_card, u"2026-09-08"_s).isEmpty());
        QVERIFY(m_store->update(u"coupling"_s, c, { { u"practice_days"_s, u"{\"2026-09-10\":{\"on\":true,\"at\":5},\"2026-11-19\":{\"on\":true,\"at\":6}}"_s } }));
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList().size(), 2);
        Clock::pretend(QDate(2027, 1, 20), QTime(12, 0));
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"days"_s).toObject().keys(), QStringList { u"2026-11-19"_s });
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(), QStringList { u"2026-11-19"_s });
    }

    void anOldAppBesideTheNewOne()
    {
        // The new app said "not at all", which the old one cannot show: an answer of the old one
        // about "works" alone does not take it away
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 4, 0, ms(u"2026-11-18"_s)) }, {}));
        const QString name = m_data->bookletContent(m_student).value(u"tasks"_s).toArray().at(0).toObject().value(u"id"_s).toString();
        QVERIFY(m_data->applyFeedback(m_student, { { name, QVariantMap { { u"practiced"_s, 0 }, { u"works"_s, 2 }, { u"at"_s, double(ms(u"2026-11-19"_s)) } } } }, {}));
        QVariantMap now = m_practice->feedback(t, m_student).last().toMap();
        QCOMPARE(now.value(u"practised"_s).toInt(), 4);
        QCOMPARE(now.value(u"works"_s).toInt(), 2);
        // … a level chosen there does
        QVERIFY(m_data->applyFeedback(m_student, { { name, QVariantMap { { u"practiced"_s, 1 }, { u"works"_s, 2 }, { u"at"_s, double(ms(u"2026-11-20"_s)) } } } }, {}));
        now = m_practice->feedback(t, m_student).last().toMap();
        QCOMPARE(now.value(u"practised"_s).toInt(), 1);
    }

    void theSummaryBeforeTheLesson()
    {
        // The pop-up at the start of the lesson: the answers of the running round
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addTask(m_card, m_student, u"Ohne Antwort"_s);
        const QString round = hold(m_card, u"2026-11-17"_s);
        QCOMPARE(m_data->bookletSummary(m_student), QString());
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, round, 4, 2, ms(u"2026-11-18"_s)) }, {}));
        const QString text = m_data->bookletSummary(m_student);
        QVERIFY2(text.startsWith(u"Bourrée: "_s), qPrintable(text));
        QVERIFY2(!text.contains(u"Ohne Antwort"_s) && !text.contains(u'\n'), qPrintable(text));
        hold(m_card, u"2026-11-20"_s);
        QCOMPARE(m_data->bookletSummary(m_student), QString());
    }

    void theBookOfOldStudentApps()
    {
        // An app from before phase 4 reads format 1: the running tasks with the open points as
        // hints. Each round gives a task a name of its own, so the app starts without an answer
        // and what it sends says which round it is for
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addPoint(t, u"Langsam"_s);
        const QString known = m_practice->addPoint(t, u"Auswendig"_s);
        const QString pause = m_practice->addTask(m_card, m_student, u"Tonleiter"_s);
        const QString first = hold(m_card, u"2026-11-10"_s);
        const QString nameThen = m_data->bookletContent(m_student).value(u"tasks"_s).toArray().at(0).toObject().value(u"id"_s).toString();
        QVERIFY(m_practice->tickPoint(known, u"2026-11-17"_s));
        QVERIFY(m_practice->setTaskState(pause, Practice::Paused));
        const QString second = hold(m_card, u"2026-11-17"_s);
        const QJsonObject b = m_data->bookletContent(m_student);
        QCOMPARE(b.value(u"format"_s).toInt(), 1);
        const QJsonArray tasks = b.value(u"tasks"_s).toArray();
        QCOMPARE(tasks.size(), 1);
        const QJsonObject o = tasks.at(0).toObject();
        QCOMPARE(o.value(u"title"_s).toString(), u"Bourrée"_s);
        QCOMPARE(o.value(u"date"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(o.value(u"hints"_s).toArray(), QJsonArray { u"Langsam"_s });
        QCOMPARE(o.value(u"kind"_s).toString(), u"practice"_s);
        const QString nameNow = o.value(u"id"_s).toString();
        QVERIFY(!nameNow.isEmpty() && nameNow != nameThen);
        QVERIFY(nameNow.size() <= 64);   // BookletInbox keeps that much of a question's task

        // What the old app sends goes to the round of the name, also a late answer
        QVERIFY(m_data->applyFeedback(m_student, { { nameNow, QVariantMap { { u"practiced"_s, 3 }, { u"works"_s, 2 }, { u"at"_s, double(ms(u"2026-11-18"_s)) } } },
                                                   { nameThen, QVariantMap { { u"practiced"_s, 1 }, { u"works"_s, 1 }, { u"at"_s, double(ms(u"2026-11-19"_s)) } } } }, {}));
        const QVariantList got = m_practice->feedback(t, m_student);
        QCOMPARE(got.size(), 2);
        QCOMPARE(got.at(0).toMap().value(u"round"_s).toString(), first);
        QCOMPARE(got.at(0).toMap().value(u"practised"_s).toInt(), 1);
        QCOMPARE(got.at(1).toMap().value(u"round"_s).toString(), second);
        QCOMPARE(got.at(1).toMap().value(u"practised"_s).toInt(), 3);
        // … and is told to the student's other devices, under the name of this round
        const QJsonObject echo = m_data->bookletContent(m_student).value(u"feedback"_s).toObject();
        QCOMPARE(echo.keys(), QStringList { nameNow });
        QCOMPARE(echo.value(nameNow).toObject().value(u"practiced"_s).toInt(), 3);
        // A new app that finds only this file reads there how old each word is (review round 2)
        QCOMPARE(m_data->bookletContent(m_student).value(u"answers"_s), m_data->practiceBooklet(m_student).value(u"answers"_s));
        QCOMPARE(m_data->bookletContent(m_student).value(u"answers"_s).toArray().size(), 1);
        // "Not at all" is a word the old app does not know: nothing chosen there
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, second, Practice::NotAtAll, 2, ms(u"2026-11-19"_s)) }, {}));
        QCOMPARE(m_data->bookletContent(m_student).value(u"feedback"_s).toObject().value(nameNow).toObject().value(u"practiced"_s).toInt(-1), 0);
    }

    // ------------------------------------------------------------ what comes back

    void answersGoToTheirRound()
    {
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString first = hold(m_card, u"2026-11-10"_s);
        const QString second = hold(m_card, u"2026-11-17"_s);
        const QString other = addStudent(u"Ida"_s);
        const QString otherCard = m_practice->ensureCard(join(addLesson(1, 2, u"EU-30"_s), other));
        const QString foreign = m_practice->addTask(otherCard, other, u"Gigue"_s);
        const QString foreignRound = hold(otherCard, u"2026-11-18"_s);

        // A late answer to the lesson before, after the new one: it counts there
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, first, Practice::Some, 2, ms(u"2026-11-18"_s)) }, {}));
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"answers"_s).toArray().size(), 0);
        QCOMPARE(m_practice->feedback(t, m_student).size(), 1);
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, second, Practice::NotAtAll, 1, ms(u"2026-11-19"_s)) }, {}));
        const QJsonArray echo = m_data->practiceBooklet(m_student).value(u"answers"_s).toArray();
        QCOMPARE(echo.size(), 1);
        QCOMPARE(echo.at(0).toObject().value(u"task"_s).toString(), t);
        QCOMPARE(echo.at(0).toObject().value(u"round"_s).toString(), second);
        QCOMPARE(echo.at(0).toObject().value(u"practised"_s).toInt(), int(Practice::NotAtAll));
        QCOMPARE(qint64(echo.at(0).toObject().value(u"at"_s).toDouble()), ms(u"2026-11-19"_s));
        // The same again is nothing new (each sync reads the same file)
        QVERIFY(!m_data->applyAnswers(m_student, { answer(t, second, Practice::NotAtAll, 1, ms(u"2026-11-19"_s)) }, {}));
        // Nowhere to put: another student's task or round, a round nobody knows, no round, nonsense
        QVERIFY(!m_data->applyAnswers(m_student, { answer(foreign, foreignRound, 3, 3, ms(u"2026-11-19"_s)), answer(t, foreignRound, 3, 3, ms(u"2026-11-19"_s)),
                                                   answer(t, u"unbekannt"_s, 3, 3, ms(u"2026-11-19"_s)), answer(t, {}, 3, 3, ms(u"2026-11-19"_s)),
                                                   answer(t, second, 9, 3, ms(u"2026-11-20"_s)), QVariant(5) }, {}));
        QCOMPARE(m_practice->feedback(t, m_student).size(), 2);
        QCOMPARE(m_practice->feedback(foreign, other).size(), 0);
        // Not coupled any more: nothing is taken in
        QVERIFY(m_store->update(u"coupling"_s, m_data->coupling(m_student).value(u"id"_s).toString(), { { u"ended"_s, u"2026-11-20"_s } }));
        QVERIFY(!m_data->applyAnswers(m_student, { answer(t, second, 3, 3, ms(u"2026-11-20"_s)) }, {}));
    }

    void practiceDays()
    {
        // Decision 24.12.2026: the student says on which days he practised, since the last lesson
        const QString coupling = couple(m_student);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"since"_s).toString(), QString());
        hold(m_card, u"2026-11-10"_s);
        hold(m_card, u"2026-11-17"_s);
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"allow"_s).toObject().value(u"days"_s).toBool(), true);
        const auto day = [](bool on, qint64 at) { return QVariantMap { { u"on"_s, on }, { u"at"_s, double(at) } }; };
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-17"_s, day(true, 1000) }, { u"2026-11-18"_s, day(true, 1000) },
                                                      { u"2026-11-19"_s, day(true, 1000) }, { u"2026-11-20"_s, day(true, 1000) } }));
        QVariantMap shown = m_data->practiceDays(m_student, m_card);
        QCOMPARE(shown.value(u"since"_s).toString(), u"2026-11-17"_s);
        // The day of the lesson itself was practised for it, not after it
        QCOMPARE(shown.value(u"days"_s).toStringList(), QStringList({ u"2026-11-18"_s, u"2026-11-19"_s, u"2026-11-20"_s }));
        QCOMPARE(shown.value(u"text"_s).toString().count(u','), 2);   // weekdays, no dates
        QVERIFY(!shown.value(u"text"_s).toString().contains(u"18"_s));
        // The other device took one back later, and repeats an older word that does not count
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-19"_s, day(false, 2000) }, { u"2026-11-18"_s, day(false, 500) } }));
        shown = m_data->practiceDays(m_student, m_card);
        QCOMPARE(shown.value(u"days"_s).toStringList(), QStringList({ u"2026-11-18"_s, u"2026-11-20"_s }));
        const QJsonObject echo = m_data->practiceBooklet(m_student).value(u"days"_s).toObject();
        QCOMPARE(echo.value(u"2026-11-19"_s).toObject().value(u"on"_s).toBool(true), false);
        QCOMPARE(echo.value(u"2026-11-18"_s).toObject().value(u"on"_s).toBool(), true);
        QVERIFY(!m_data->applyAnswers(m_student, {}, { { u"2026-11-19"_s, day(false, 2000) } }));   // nothing new
        // No day, a day to come, one long ago
        QVERIFY(!m_data->applyAnswers(m_student, {}, { { u"morgen"_s, day(true, 3000) }, { u"2026-12-24"_s, day(true, 3000) },
                                                       { u"2020-01-01"_s, day(true, 3000) }, { u"2026-11-17"_s, 5 } }));
        // Tomorrow is fine (the phone in a time zone ahead), the day after is not
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-21"_s, day(true, 3000) } }));
        QVERIFY(!m_data->applyAnswers(m_student, {}, { { u"2026-11-22"_s, day(true, 3000) } }));
        // A second folder, which takes no uploads: what came through the first counts all the same
        const QString second = couple(m_student, { { u"created"_s, u"2026-11-02"_s }, { u"receives"_s, 0 } });
        QCOMPARE(m_data->practiceBooklet(m_student, coupling).value(u"allow"_s).toObject().value(u"days"_s).toBool(), true);
        QCOMPARE(m_data->practiceBooklet(m_student, second).value(u"allow"_s).toObject().value(u"days"_s).toBool(true), false);
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, day(true, 5000) } }));
        const QStringList all { u"2026-11-18"_s, u"2026-11-20"_s, u"2026-11-21"_s };
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(), all);
        QVERIFY(m_store->update(u"coupling"_s, second, { { u"ended"_s, u"2026-11-20"_s } }));
        // The folder takes no uploads any more: not asked, but what came before is shown and counts
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"receives"_s, 0 } }));
        QVERIFY(!m_data->practiceBooklet(m_student).value(u"allow"_s).toObject().value(u"days"_s).toBool(true));
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(), all);
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-21"_s, day(false, 6000) } }));
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"receives"_s, 1 } }));
        // The teacher switches them off: not asked, not shown, not taken in
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"allow_days"_s, 0 } }));
        QCOMPARE(m_data->practiceBooklet(m_student).value(u"allow"_s).toObject().value(u"days"_s).toBool(true), false);
        QVERIFY(!m_data->practiceBooklet(m_student).contains(u"days"_s));
        QCOMPARE(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(), QStringList());
        QVERIFY(!m_data->applyAnswers(m_student, {}, { { u"2026-11-17"_s, day(true, 4000) } }));
    }

    void whatBelongsToTheStudentNotToACoupling()
    {
        // Coupled on two devices of the teacher, one after the other, before they knew of each
        // other: the days, and what the teacher allows, are the student's (review round 7)
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString first = couple(m_student);
        hold(m_card, u"2026-11-17"_s);
        const auto day = [](bool on, qint64 at) { return QVariantMap { { u"on"_s, on }, { u"at"_s, double(at) } }; };
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, day(true, 1000) }, { u"2026-11-20"_s, day(true, 1000) } }));
        const QString second = couple(m_student, { { u"created"_s, u"2026-11-02"_s } });
        const auto days = [&] { return m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(); };
        QCOMPARE(days(), QStringList({ u"2026-11-18"_s, u"2026-11-20"_s }));
        // One more, and one taken back: the newest word of each day, in both books
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-19"_s, day(true, 2000) }, { u"2026-11-20"_s, day(false, 2000) } }));
        QVERIFY(!m_data->applyAnswers(m_student, {}, { { u"2026-11-20"_s, day(true, 1000) } }));   // the older word again
        const QStringList both { u"2026-11-18"_s, u"2026-11-19"_s };
        QCOMPARE(days(), both);
        for (const QString &c : { first, second })
            QCOMPARE(m_data->practiceBooklet(m_student, c).value(u"days"_s).toObject().size(), 3);
        // The newer one ends: nothing that came through it is gone
        const auto ended = [&](const QString &id) { return !m_store->get(u"coupling"_s, id).value(u"ended"_s).toString().isEmpty(); };
        QVERIFY(m_store->update(u"coupling"_s, second, { { u"questions"_s, u"[{\"id\":\"q1\",\"text\":\"Welcher Fingersatz?\",\"at\":1763600000000,\"read\":true}]"_s } }));
        QVERIFY(m_data->endCouplings(m_student, { second }, true));
        QVERIFY(ended(second) && !ended(first));
        QCOMPARE(days(), both);
        QCOMPARE(m_data->questions(m_student).size(), 1);
        QVERIFY(m_data->openQuestions(m_student).isEmpty());

        // Switched off, then coupled on the other device, which knows nothing of that: stays off
        const auto allowed = [&] {
            QStringList out;
            for (const QVariant &v : m_data->couplings()) {
                const QString id = v.toMap().value(u"id"_s).toString();
                const QJsonObject a = m_data->practiceBooklet(m_student, id).value(u"allow"_s).toObject();
                const QJsonObject o = m_data->bookletContent(m_student, id).value(u"allow"_s).toObject();
                out << u"%1%2%3 %4%5"_s.arg(a.value(u"feedback"_s).toBool()).arg(a.value(u"questions"_s).toBool()).arg(a.value(u"days"_s).toBool())
                           .arg(o.value(u"feedback"_s).toBool()).arg(o.value(u"questions"_s).toBool());
            }
            return out;
        };
        QCOMPARE(allowed(), QStringList { u"111 11"_s });
        for (const QString &what : { u"allow_feedback"_s, u"allow_questions"_s, u"allow_days"_s })
            QVERIFY(m_data->allowInBooklet(m_student, what, false));
        QVERIFY(!m_data->allowInBooklet(m_student, u"key"_s, false));   // a switch, nothing else
        QCOMPARE(allowed(), QStringList { u"000 00"_s });
        const QString third = couple(m_student, { { u"created"_s, u"2026-11-03"_s } });
        QCOMPARE(allowed(), QStringList({ u"000 00"_s, u"000 00"_s }));
        // On again: for both; off in both, and the newer one ends: stays off
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, true));
        QCOMPARE(allowed(), QStringList({ u"100 10"_s, u"100 10"_s }));
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, false));
        QVERIFY(m_store->update(u"coupling"_s, first, { { u"allow_questions"_s, 1 } }));
        QVERIFY(m_store->update(u"coupling"_s, third, { { u"allow_questions"_s, 0 } }));   // off only in the one that ends
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_days"_s, true));
        QVERIFY(m_data->endCouplings(m_student, { third }, false));
        QCOMPARE(allowed(), QStringList { u"001 00"_s });

        // The code on the page is of the folder that takes answers, also when it is the older one
        const QString readOnly = couple(m_student, { { u"created"_s, u"2026-11-04"_s }, { u"receives"_s, 0 } });
        QCOMPARE(m_data->coupling(m_student).value(u"id"_s).toString(), first);
        QCOMPARE(m_data->coupling(m_student).value(u"receives"_s).toInt(), 1);
        QCOMPARE(m_data->practiceBooklet(m_student, readOnly).value(u"uploads"_s).toBool(true), false);
        QVERIFY(m_data->endCouplings(m_student, { first }, true));
        QCOMPARE(m_data->coupling(m_student).value(u"id"_s).toString(), readOnly);
        // All of them end: nothing is handed on
        QVERIFY(m_data->endCouplings(m_student, { readOnly }, true));
        QVERIFY(m_data->coupling(m_student).isEmpty());
        QCOMPARE(m_store->get(u"coupling"_s, readOnly).value(u"share_id"_s).toString(), QString());
    }

    void theEndOfACouplingArrivesLater_data()
    {
        QTest::addColumn<bool>("known");
        QTest::addColumn<bool>("hereFirst");
        for (const bool known : { false, true })
            for (const bool here : { false, true })
                QTest::addRow("%s, %s", known ? "both known where it ends" : "ended before the other was known", here ? "here first" : "there first") << known << here;
    }

    void theEndOfACouplingArrivesLater()
    {
        // Two devices of the teacher, one after the other. The coupling ends on the one that does not
        // know all of it yet: the other coupling, or what was switched off meanwhile. Whatever arrives
        // first, both devices say the same: what was the student's stays (review round 8)
        QFETCH(bool, known);
        QFETCH(bool, hereFirst);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-17"_s);
        QFile::remove(m_dir.filePath(u"there.db"_s));
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openTestMode(db, m_dir.filePath(u"there.db"_s), &error), qPrintable(error));
        Store store(&db);
        // (one DataService at a time: the device that is in use)
        const auto use = [&](Store &device) {
            delete m_practice;
            delete m_data;
            m_data = new DataService(&device, nullptr);
            m_practice = new Practice(m_data);
        };
        const auto back = qScopeGuard([&] { use(*m_store); });
        const auto sync = [&] {
            for (int i = 0; i < 2; ++i) {
                Store &from = hereFirst == (i == 0) ? store : *m_store, &to = hereFirst == (i == 0) ? *m_store : store;
                QVERIFY(to.applyRemote(from.changesSince(to.versionVector())) >= 0);
            }
        };
        sync();
        QCOMPARE(store.get(u"student"_s, m_student).value(u"forename"_s).toString(), u"Lena"_s);
        const auto coupleThere = [&](const QString &day) {
            return store.create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"server"_s, u"https://cloud.example.org"_s }, { u"share_id"_s, u"8"_s },
                                                 { u"token"_s, u"THERE"_s }, { u"created"_s, day } });
        };
        const QVariantMap days { { u"2026-11-18"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } } } };
        const QVariantList question { QVariantMap { { u"id"_s, u"q1"_s }, { u"text"_s, u"Wann?"_s }, { u"at"_s, 1763600000000.0 } } };
        const QString first = couple(m_student);
        QString ends;
        if (known) {
            sync();
            ends = first;
            const QString stays = coupleThere(u"2026-11-02"_s);
            QVERIFY(!stays.isEmpty());
            // Here, where only the first one is known, before anything is exchanged
            QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, false));
            QVERIFY(m_data->applyAnswers(m_student, {}, days));
            QVERIFY(m_data->applyFeedback(m_student, {}, question));
        } else {
            ends = coupleThere(u"2026-11-02"_s);
            use(store);
            QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, false));
            QVERIFY(m_data->applyAnswers(m_student, {}, days));
            QVERIFY(m_data->applyFeedback(m_student, {}, question));
        }
        use(store);
        QVERIFY(m_data->endCouplings(m_student, { ends }, true));
        sync();
        const auto says = [&](Store &device) {
            use(device);
            const QVariantMap c = m_data->coupling(m_student);
            return u"%1%2%3 %4 %5"_s.arg(c.value(u"allow_feedback"_s).toInt()).arg(c.value(u"allow_questions"_s).toInt()).arg(c.value(u"allow_days"_s).toInt())
                .arg(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList().join(u','), QString::number(m_data->openQuestions(m_student).size()));
        };
        QCOMPARE(says(*m_store), u"011 2026-11-18 1"_s);
        QCOMPARE(says(store), u"011 2026-11-18 1"_s);
        // It can be switched on again, on either device, and a question that is read stays read
        use(*m_store);
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, true));
        QVERIFY(m_data->markQuestionsRead(m_student));
        sync();
        QCOMPARE(says(*m_store), u"111 2026-11-18 0"_s);
        QCOMPARE(says(store), u"111 2026-11-18 0"_s);
        // The one that is left meets a third one and ends: still the same
        use(*m_store);
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_questions"_s, false));
        const QVariantList left = m_data->couplings();
        QCOMPARE(left.size(), 1);
        sync();
        QVERIFY(!coupleThere(u"2026-11-03"_s).isEmpty());
        use(store);
        QVERIFY(m_data->endCouplings(m_student, { left.first().toMap().value(u"id"_s).toString() }, true));
        sync();
        QCOMPARE(says(*m_store), u"101 2026-11-18 0"_s);
        QCOMPARE(says(store), u"101 2026-11-18 0"_s);
        // All of them end, and later the student is coupled anew, on the same day: a new start
        use(*m_store);
        QVERIFY(m_data->endCouplings(m_student, { m_data->coupling(m_student).value(u"id"_s).toString() }, true));
        sync();
        QVERIFY(!coupleThere(u"2026-11-20"_s).isEmpty());
        sync();
        QCOMPARE(says(*m_store), u"111  0"_s);
        QCOMPARE(says(store), u"111  0"_s);
        QVERIFY(m_data->questions(m_student).isEmpty());
    }

    void coupledAnewIsWhatWasKnown_data()
    {
        // How far the clock of the other device is off (ms), and what happened
        QTest::addColumn<qint64>("off");
        QTest::addColumn<QString>("what");
        for (const auto &[name, off] : { std::pair("the same clock", 0LL), std::pair("ten minutes ahead", 600000LL), std::pair("ten minutes behind", -600000LL) })
            for (const char *what : { "beside", "ended, not known", "ended, known", "ended twice", "wrong phone", "all of it later", "some of it later",
                                      "copied to another one", "two new starts", "two new starts, one ends", "two new starts, the other ends",
                                      "two new starts, one ends unseen" })
                QTest::addRow("%s, %s", what, name) << qint64(off) << QString::fromLatin1(what);
    }

    void coupledAnewIsWhatWasKnown()
    {
        // Whether a coupling is a new start is what the device knew when it coupled, not what the
        // clocks of two devices say: they were never compared before the sync (review round 9)
        QFETCH(qint64, off);
        QFETCH(QString, what);
        static qint64 here, there;
        here = QDateTime::currentMSecsSinceEpoch() + 3600000;
        there = here + off;
        const auto later = [&](qint64 ms) { here += ms; there += ms; };
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-17"_s);
        QFile::remove(m_dir.filePath(u"there.db"_s));
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openTestMode(db, m_dir.filePath(u"there.db"_s), &error), qPrintable(error));
        Store store(&db);
        const auto use = [&](Store &device) {
            delete m_practice;
            delete m_data;
            m_data = new DataService(&device, nullptr);
            m_practice = new Practice(m_data);
        };
        const auto back = qScopeGuard([&] { use(*m_store); });
        const auto sync = [&] {
            QVERIFY(store.applyRemote(m_store->changesSince(store.versionVector())) >= 0);
            QVERIFY(m_store->applyRemote(store.changesSince(m_store->versionVector())) >= 0);
        };
        sync();
        m_db->clock().setWallClock([] { return here; });
        db.clock().setWallClock([] { return there; });
        const auto start = [&](Store &device, const QString &day = u"2026-11-17"_s) {
            use(device);
            later(60000);
            return m_data->startCoupling(m_student, { { u"server"_s, u"https://cloud.example.org"_s }, { u"share_id"_s, u"8"_s }, { u"token"_s, u"T"_s },
                                                      { u"created"_s, day } });
        };
        const auto fill = [&] {   // switched off, a day and a question
            later(1000);
            return m_data->allowInBooklet(m_student, u"allow_feedback"_s, false)
                   && m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } } } })
                   && m_data->applyFeedback(m_student, {}, { QVariantMap { { u"id"_s, u"q1"_s }, { u"text"_s, u"Wann?"_s }, { u"at"_s, 1763600000000.0 } } });
        };
        const auto end = [&](Store &device, const QString &id) {
            use(device);
            later(60000);
            return m_data->endCouplings(m_student, { id }, true);
        };
        const auto says = [&](Store &device) {
            use(device);
            const QVariantMap c = m_data->coupling(m_student);
            return u"%1%2%3 %4 %5"_s.arg(c.value(u"allow_feedback"_s).toInt()).arg(c.value(u"allow_questions"_s).toInt()).arg(c.value(u"allow_days"_s).toInt())
                .arg(m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList().join(u','), QString::number(m_data->openQuestions(m_student).size()));
        };
        const QString together = u"011 2026-11-18 1"_s, anew = u"111  0"_s;
        QString expected = together;
        const QString first = start(*m_store);
        QVERIFY(!first.isEmpty());
        if (what != u"all of it later"_s && !what.startsWith(u"two new starts"_s))
            QVERIFY(fill());
        if (what.endsWith(u"later"_s)) {
            // Coupled anew here; the other device does not know that yet and goes on with the first
            // one: what comes to it there after the new start is not from before it
            sync();
            QVERIFY(end(*m_store, first));
            QVERIFY(!start(*m_store).isEmpty());
            use(store);
            if (what == u"all of it later"_s) {
                QVERIFY(fill());
            } else {
                later(1000);
                QVERIFY(m_data->allowInBooklet(m_student, u"allow_questions"_s, false));
                QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-19"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 2000.0 } } } }));
                QVERIFY(m_data->applyFeedback(m_student, {}, { QVariantMap { { u"id"_s, u"q1"_s }, { u"text"_s, u"Wann?"_s }, { u"at"_s, 1763600000000.0 } },
                                                               QVariantMap { { u"id"_s, u"q2"_s }, { u"text"_s, u"Wo?"_s }, { u"at"_s, 1763600001000.0 } } }));
                expected = u"101 2026-11-19 1"_s;
            }
        } else if (what == u"copied to another one"_s) {
            // Two of them, known on both devices, and both end here. The other device does not know
            // that yet; what it says there takes the questions and days of both along into the one it
            // writes to. Known is known, wherever it stands (review round 10)
            const auto question = [](const QString &id) { return QVariantMap { { u"id"_s, id }, { u"text"_s, u"Wo?"_s }, { u"at"_s, 1763600001000.0 } }; };
            use(*m_store);
            QVERIFY(m_data->applyFeedback(m_student, {}, { question(u"q1"_s), question(u"q2"_s) }));
            // A day later, so it is the one written to: ids of the same millisecond have no order
            const QString second = start(store, u"2026-11-18"_s);
            sync();
            QCOMPARE(says(store), u"011 2026-11-18 2"_s);
            QVERIFY(end(*m_store, first));
            QVERIFY(end(*m_store, second));
            QVERIFY(!start(*m_store).isEmpty());
            use(store);
            later(1000);
            QVERIFY(m_data->markQuestionsRead(m_student, u"q1"_s));
            QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-19"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 2000.0 } } } }));
            QCOMPARE(QJsonDocument::fromJson(store.get(u"coupling"_s, second).value(u"questions"_s).toString().toUtf8()).array().size(), 2);
            sync();
            QCOMPARE(says(*m_store), u"111 2026-11-19 0"_s);
            QCOMPARE(says(store), u"111 2026-11-19 0"_s);
            QVERIFY(m_data->questions(m_student).isEmpty());
            QCOMPARE(m_data->storedQuestions(m_student, true).size(), 2);   // for the archive
            // One that nobody knew then is new all the same
            QVERIFY(store.update(u"coupling"_s, second, { { u"questions"_s, u"[{\"id\":\"q2\",\"text\":\"Wo?\",\"at\":1763600001000},{\"id\":\"q3\",\"text\":\"Wie?\",\"at\":1763600002000}]"_s } }));
            expected = u"111 2026-11-19 1"_s;
        } else if (what.startsWith(u"two new starts"_s)) {
            // The first one is known on both. Each of them ends it and couples anew without the other;
            // what was said there meanwhile was known to one new start only. Unknown to one counts
            const auto thursday = [&](bool on, double at) {
                return m_data->applyAnswers(m_student, {}, { { u"2026-11-19"_s, QVariantMap { { u"on"_s, on }, { u"at"_s, at } } } });
            };
            use(*m_store);
            QVERIFY(thursday(false, 500));
            sync();
            use(*m_store);
            QVERIFY(fill());
            QVERIFY(thursday(true, 900));
            // There something else was switched off, and it was the first to couple anew
            use(store);
            QVERIFY(m_data->allowInBooklet(m_student, u"allow_questions"_s, false));
            QVERIFY(end(store, first));
            const QString tablet = start(store);
            QVERIFY(!tablet.isEmpty());
            QVERIFY(end(*m_store, first));
            const QString notebook = start(*m_store);
            QVERIFY(!notebook.isEmpty());
            expected = u"001 2026-11-18,2026-11-19 1"_s;
            // One of them ends, the other one goes on: what counted counts still, also what only the
            // one that has ended did not know (review round 11)
            if (what == u"two new starts, one ends unseen"_s) {   // before it hears of the other one
                QVERIFY(end(store, tablet));
            } else if (what != u"two new starts"_s) {
                sync();
                QCOMPARE(says(store), expected);
                QVERIFY(end(store, what == u"two new starts, one ends"_s ? tablet : notebook));
                QCOMPARE(says(store), expected);
            }
        } else if (what == u"beside"_s) {
            QVERIFY(!start(store).isEmpty());
            QVERIFY(end(*m_store, first));
        } else if (what == u"ended, not known"_s) {
            // Ended before, but the other device could not know that: what was switched off stays off
            QVERIFY(end(*m_store, first));
            QVERIFY(!start(store).isEmpty());
        } else if (what == u"ended, known"_s) {
            QVERIFY(end(*m_store, first));
            sync();
            QVERIFY(!start(store).isEmpty());
            expected = anew;
        } else if (what == u"ended twice"_s) {
            // Known here and coupled anew; the other device ends the old one once more
            sync();
            QVERIFY(end(*m_store, first));
            QVERIFY(!start(*m_store).isEmpty());
            QVERIFY(end(store, first));
            expected = anew;
        } else {
            // There, with nothing known of the first one: the wrong phone, ended, and the right one. The
            // first one goes on beside both of them, so nothing that was switched off is switched on
            const QString wrong = start(store);
            QVERIFY(m_data->allowInBooklet(m_student, u"allow_questions"_s, false));
            QVERIFY(end(store, wrong));
            QVERIFY(!start(store).isEmpty());
            QCOMPARE(m_data->coupling(m_student).value(u"allow_questions"_s).toInt(), 1);   // as long as only that one is known
            expected = u"001 2026-11-18 1"_s;
        }
        sync();
        QCOMPARE(says(*m_store), expected);
        QCOMPARE(says(store), expected);
        // And it can always be switched on
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, true));
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_questions"_s, true));
        sync();
        QVERIFY(says(*m_store).startsWith(u"111"_s));
        QVERIFY(says(store).startsWith(u"111"_s));
    }

    void theEndOfOneOfSeveralChangesNothing()
    {
        // The rule itself, on many random ways with three devices of the teacher: as long as a student
        // is coupled, neither the end of one coupling nor the start of another one switches anything
        // on or takes anything away; after the end of all it begins anew; and devices that know the
        // same say the same (review round 11)
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-17"_s);
        const auto back = qScopeGuard([&] {
            delete m_practice;
            delete m_data;
            m_data = new DataService(m_store, nullptr);
            m_practice = new Practice(m_data);
        });
        const auto use = [&](Store &device) {
            delete m_practice;
            delete m_data;
            m_data = new DataService(&device, nullptr);
            m_practice = new Practice(m_data);
        };
        static qint64 now;
        now = QDateTime::currentMSecsSinceEpoch() + 3600000;
        const auto says = [&] {
            const QVariantMap c = m_data->coupling(m_student);
            QStringList out;
            for (const QString &what : { u"allow_feedback"_s, u"allow_questions"_s, u"allow_days"_s })
                out << c.value(what).toString();
            for (const QVariant &q : m_data->openQuestions(m_student))
                out << q.toMap().value(u"id"_s).toString();
            std::sort(out.begin() + 3, out.end());
            const QJsonObject days = QJsonDocument::fromJson(c.value(u"practice_days"_s).toString().toUtf8()).object();
            for (auto it = days.constBegin(); it != days.constEnd(); ++it)
                out << it.key() + (it.value().toObject().value(u"on"_s).toBool() ? u"+"_s : u"-"_s);
            return out.join(u' ');
        };
        int ends = 0, several = 0;
        for (int seed = 1; seed <= 40; ++seed) {
            QRandomGenerator dice(static_cast<quint32>(seed));
            // Three devices, each with its own clock, all from the same state
            Database db[3];
            std::unique_ptr<Store> store[3];
            static qint64 off[3];
            off[1] = qint64(dice.bounded(1200000)) - 600000;
            off[2] = qint64(dice.bounded(1200000)) - 600000;
            qint64 (*const clocks[3])() { [] { return now; }, [] { return now + off[1]; }, [] { return now + off[2]; } };
            for (int i = 0; i < 3; ++i) {
                QString error;
                const QString file = m_dir.filePath(u"end-%1-%2.db"_s.arg(seed).arg(i));
                QVERIFY2(DatabaseTestAccess::openTestMode(db[i], file, &error), qPrintable(error));
                store[i] = std::make_unique<Store>(&db[i]);
                QVERIFY(store[i]->applyRemote(m_store->changesSince(store[i]->versionVector())) >= 0);
                db[i].clock().setWallClock(clocks[i]);
            }
            int asked = 0;
            QStringList way, started;   // in the order of the starts: ids have none
            for (int step = 0; step < 40; ++step) {
                now += 1000 + dice.bounded(60000);
                const int d = dice.bounded(3), action = dice.bounded(12);
                use(*store[d]);
                const QVariantList active = m_data->couplings();
                if (action <= 1) {   // coupled anew, mostly when it is not coupled
                    if (!active.isEmpty() && dice.bounded(4) != 0)
                        continue;
                    way << u"%1 starts beside %2"_s.arg(d).arg(active.size());
                    const QString before = active.isEmpty() ? u"1 1 1"_s : says();   // after the end of all: from the beginning
                    started << m_data->startCoupling(m_student, { { u"server"_s, u"https://cloud.example.org"_s }, { u"share_id"_s, u"8"_s },
                                                                  { u"token"_s, u"T"_s }, { u"created"_s, u"2026-11-17"_s } });
                    QVERIFY(!started.last().isEmpty());
                    if (const QString after = says(); after != before)
                        QFAIL(qPrintable(u"seed %1: \"%2\" became \"%3\"\n%4"_s.arg(QString::number(seed), before, after, way.join(u'\n'))));
                } else if (action <= 3) {   // one of them ends
                    if (active.isEmpty())
                        continue;
                    QStringList here;
                    for (const QString &id : std::as_const(started))
                        if (std::any_of(active.begin(), active.end(), [&](const QVariant &v) { return v.toMap().value(u"id"_s) == id; }))
                            here << id;
                    const QString id = here.at(dice.bounded(int(here.size())));
                    const QString before = says();
                    way << u"%1 ends number %2 of %3"_s.arg(d).arg(started.indexOf(id) + 1).arg(active.size());
                    QVERIFY(m_data->endCouplings(m_student, { id }, true));
                    ++ends;
                    if (active.size() < 2)
                        continue;
                    ++several;
                    if (const QString after = says(); after != before)
                        QFAIL(qPrintable(u"seed %1: \"%2\" became \"%3\"\n%4"_s.arg(QString::number(seed), before, after, way.join(u'\n'))));
                } else if (action <= 6) {   // two devices meet
                    const int other = (d + 1 + dice.bounded(2)) % 3;
                    way << u"%1 and %2 meet"_s.arg(d).arg(other);
                    QVERIFY(store[other]->applyRemote(store[d]->changesSince(store[other]->versionVector())) >= 0);
                    QVERIFY(store[d]->applyRemote(store[other]->changesSince(store[d]->versionVector())) >= 0);
                    const QString here = says();
                    use(*store[other]);
                    if (const QString there = says(); there != here)
                        QFAIL(qPrintable(u"seed %1: here \"%2\", there \"%3\"\n%4"_s.arg(QString::number(seed), here, there, way.join(u'\n'))));
                } else if (active.isEmpty()) {
                    continue;
                } else if (action == 7) {
                    const QString what = QStringList { u"allow_feedback"_s, u"allow_questions"_s, u"allow_days"_s }.at(dice.bounded(3));
                    way << u"%1 switches %2 off"_s.arg(QString::number(d), what);
                    QVERIFY(m_data->allowInBooklet(m_student, what, false));
                } else if (action == 10) {
                    const QString what = QStringList { u"allow_feedback"_s, u"allow_questions"_s, u"allow_days"_s }.at(dice.bounded(3));
                    way << u"%1 switches %2 on"_s.arg(QString::number(d), what);
                    QVERIFY(m_data->allowInBooklet(m_student, what, true));
                    QCOMPARE(m_data->coupling(m_student).value(what).toInt(), 1);
                } else if (action == 11) {
                    way << u"%1 reads the questions"_s.arg(d);
                    QVERIFY(m_data->markQuestionsRead(m_student));
                    QVERIFY(m_data->openQuestions(m_student).isEmpty());
                } else if (action == 8) {
                    way << u"%1 gets a question"_s.arg(d);
                    m_data->applyFeedback(m_student, {}, { QVariantMap { { u"id"_s, u"q%1"_s.arg(++asked) }, { u"text"_s, u"Wo?"_s }, { u"at"_s, 1763600000000.0 + asked } } });
                } else {
                    way << u"%1 gets a day"_s.arg(d);
                    m_data->applyAnswers(m_student, {}, { { u"2026-11-%1"_s.arg(18 + dice.bounded(4)), QVariantMap { { u"on"_s, dice.bounded(3) != 0 }, { u"at"_s, 1000.0 + step } } } });
                }
            }
            use(*m_store);   // before the stores of this way are gone
        }
        QVERIFY2(several > 40, qPrintable(u"%1 of %2 ends beside another one"_s.arg(several).arg(ends)));
    }

    void whatTwoDevicesHeardComesTogether_data()
    {
        QTest::addColumn<bool>("laterHere");
        QTest::newRow("the other one wrote last") << false;
        QTest::newRow("this one wrote last") << true;
    }

    void whatTwoDevicesHeardComesTogether()
    {
        // The questions of a student are one field, and so are the practice days. Whoever wrote last
        // took away what only the other device had heard, and what was read there was unread again
        // (fresh check after review round 11)
        QFETCH(bool, laterHere);
        static qint64 here, there;
        here = QDateTime::currentMSecsSinceEpoch() + 3600000;
        there = here + (laterHere ? -60000 : 60000);
        const QString coupling = couple(m_student);
        const auto question = [](int n) {
            return QVariantMap { { u"id"_s, u"q%1"_s.arg(n) }, { u"text"_s, u"Frage %1"_s.arg(n) }, { u"at"_s, 1763600000000.0 + n } };
        };
        const auto day = [](bool on, double at) { return QVariantMap { { u"on"_s, on }, { u"at"_s, at } }; };
        QVERIFY(m_data->applyFeedback(m_student, {}, { question(1), question(2) }));
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-16"_s, day(true, 1000) } }));
        Database db[2];
        std::unique_ptr<Store> other[2];   // a second device, and one that comes last
        for (int i = 0; i < 2; ++i) {
            QString error;
            QVERIFY2(DatabaseTestAccess::openTestMode(db[i], m_dir.filePath(u"heard-%1-%2.db"_s.arg(laterHere).arg(i)), &error), qPrintable(error));
            other[i] = std::make_unique<Store>(&db[i]);
        }
        const auto use = [&](Store &device) {
            delete m_practice;
            delete m_data;
            m_data = new DataService(&device, nullptr);
            m_practice = new Practice(m_data);
        };
        const auto back = qScopeGuard([&] { use(*m_store); });
        QVERIFY(other[0]->applyRemote(m_store->changesSince(other[0]->versionVector())) >= 0);
        m_db->clock().setWallClock([] { return here; });
        db[0].clock().setWallClock([] { return there; });
        // Here: the first one is read, a third one comes, a day, and the first day is taken back
        QVERIFY(m_data->markQuestionsRead(m_student, u"q1"_s));
        QVERIFY(m_data->applyFeedback(m_student, {}, QVariantList { question(1), question(2), question(3) }));
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-17"_s, day(true, 2000) }, { u"2026-11-16"_s, day(false, 3000) } }));
        // There, not knowing that: the second one is read, a fourth one comes, another day
        use(*other[0]);
        QVERIFY(m_data->markQuestionsRead(m_student, u"q2"_s));
        QVERIFY(m_data->applyFeedback(m_student, {}, QVariantList { question(1), question(2), question(4) }));
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, day(true, 2500) }, { u"2026-11-16"_s, day(true, 2000) } }));
        // The folder in the Nextcloud goes: nothing brings it again
        QVERIFY(m_data->endCouplings(m_student, { coupling }, true));
        const auto theirs = other[0]->changesSince(m_store->versionVector()), ours = m_store->changesSince(other[0]->versionVector());
        QVERIFY(m_store->applyRemote(theirs) >= 0);
        QVERIFY(other[0]->applyRemote(ours) >= 0);
        QVERIFY(other[1]->applyRemote((laterHere ? *m_store : *other[0]).changesSince({})) >= 0);
        for (Store *device : { m_store, other[0].get(), other[1].get() }) {
            use(*device);
            QStringList says;
            for (const QJsonValue &q : m_data->storedQuestions(m_student, true))
                says << q.toObject().value(u"id"_s).toString() + (q.toObject().value(u"read"_s).toBool() ? u" read"_s : QString());
            QCOMPARE(says, (QStringList { u"q1 read"_s, u"q2 read"_s, u"q3"_s, u"q4"_s }));
            const QJsonObject days = QJsonDocument::fromJson(device->get(u"coupling"_s, coupling).value(u"practice_days"_s).toString().toUtf8()).object();
            says.clear();
            for (auto it = days.constBegin(); it != days.constEnd(); ++it)
                says << it.key().right(2) + (it.value().toObject().value(u"on"_s).toBool() ? u"+"_s : u"-"_s);
            QCOMPARE(says, (QStringList { u"16-"_s, u"17+"_s, u"18+"_s }));
        }
        // Once more changes nothing
        use(*m_store);
        const QString before = m_store->get(u"coupling"_s, coupling).value(u"questions"_s).toString();
        QVERIFY(m_store->applyRemote(other[1]->changesSince({})) >= 0);
        QCOMPARE(m_store->get(u"coupling"_s, coupling).value(u"questions"_s).toString(), before);
    }

    void aStudentDeletedMeanwhileIsNotCoupled()
    {
        // Coupling waits for the network; the student was deleted meanwhile (fresh check after round 14)
        const QString gone = m_store->create(u"student"_s, { { u"forename"_s, u"Mika"_s }, { u"surname"_s, u"Beispiel"_s } });
        QVERIFY(m_data->deleteStudent(gone));
        QVERIFY(m_data->startCoupling(gone, { { u"folder"_s, u"Qupil/x"_s } }).isEmpty());
        QVERIFY(!m_data->isCoupled(gone));
    }

    void switchingOnReachesACouplingThatJustCame()
    {
        // The switch is one per student, over all couplings that belong together. Another device's
        // coupling, with the feedback off, arrives just as it is switched on: it is on afterwards
        // (review round 14)
        const QString mine = couple(m_student), theirs = u"0190a0b0-2222-7000-8000-00000000000b"_s;
        QVERIFY(m_data->allowInBooklet(m_student, u"allow_feedback"_s, false));
        QVariantMap fields = m_store->get(u"coupling"_s, mine);
        fields.remove(u"id"_s);
        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            QString error;
            if (DatabaseTestAccess::openTestMode(other, m_db->path(), &error)) {
                Store store(&other);
                store.beginBatch();
                const bool ok = store.applyRemote({ Change { u"0190a0b0-0000-7000-8000-0000000000d4"_s, 1,
                                                             HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 1000, 0), u"coupling"_s, theirs, fields } }) == 1;
                written.release();
                QThread::msleep(200);
                synced = store.endBatch(ok);
            } else {
                written.release();
            }
        }));
        sync->start();
        written.acquire();
        const bool done = m_data->allowInBooklet(m_student, u"allow_feedback"_s, true);
        QVERIFY(sync->wait());
        QVERIFY(synced && done);
        QCOMPARE(m_store->get(u"coupling"_s, theirs).value(u"allow_feedback"_s).toInt(), 1);
        QCOMPARE(m_data->coupling(m_student).value(u"allow_feedback"_s).toInt(), 1);
    }

    void aQuestionThatCameDuringTheFetchStays()
    {
        // What the folder says was read before another device's change came in: it knows less, and
        // storing it takes nothing away
        const auto question = [](int n) {
            return QVariantMap { { u"id"_s, u"q%1"_s.arg(n) }, { u"text"_s, u"Frage %1"_s.arg(n) }, { u"at"_s, 1763600000000.0 + n } };
        };
        couple(m_student);
        QVERIFY(m_data->applyFeedback(m_student, {}, { question(1), question(2) }));
        QVERIFY(m_data->markQuestionsRead(m_student, u"q2"_s));
        const bool news = m_data->applyFeedback(m_student, {}, QVariantList { question(1), question(3) });
        QVERIFY(news);
        QStringList says;
        for (const QJsonValue &q : m_data->storedQuestions(m_student))
            says << q.toObject().value(u"id"_s).toString() + (q.toObject().value(u"read"_s).toBool() ? u" read"_s : QString());
        QCOMPARE(says, (QStringList { u"q1"_s, u"q2 read"_s, u"q3"_s }));
        // Noted in the student's second coupling, too: that is no news for the teacher
        const QString second = couple(m_student);
        QVERIFY(m_store->update(u"coupling"_s, second, { { u"created"_s, u"2099-01-01"_s } }));   // the one written to, whatever the ids say
        QCOMPARE(m_data->coupling(m_student).value(u"id"_s).toString(), second);
        const bool noNews = !m_data->applyFeedback(m_student, {}, m_data->storedQuestions(m_student).toVariantList());
        QVERIFY(noNews);
        QVERIFY(m_store->get(u"coupling"_s, second).value(u"questions"_s).toString().contains(u"q3"_s));
    }

    void aMembershipBeforeItsCardLeavesTheBookletAlone()
    {
        // The lesson says which card it has before the card is here: that is not a lesson without a
        // card, whose book may be written (review round 10)
        const QString coupling = couple(m_student);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-17"_s);
        const auto set = [&](const QString &table, const QString &field, const QString &id, const QString &value) {
            QSqlQuery q(m_db->connection());
            q.prepare(u"UPDATE %1 SET %2 = ? WHERE id = ?"_s.arg(table, field));
            q.addBindValue(value);
            q.addBindValue(id);
            return q.exec() && q.numRowsAffected() == 1;
        };
        const auto book = [&] { return card(m_data->practiceBooklet(m_student, coupling)); };
        QVERIFY(m_data->bookletReady(m_student));
        QCOMPARE(tasksOf(book()).size(), 1);
        QVERIFY(set(u"membership"_s, u"card_id"_s, m_membership, u"not here yet"_s));
        QVERIFY(!m_data->bookletReady(m_student));
        QVERIFY(m_data->practiceBooklet(m_student, coupling).isEmpty());
        // A change of it is here, it is not
        QVERIFY(set(u"membership"_s, u"card_id"_s, m_membership, m_card));
        const QString created = m_store->get(u"lesson_card"_s, m_card).value(u"created"_s).toString();
        QVERIFY(!created.isEmpty());
        QVERIFY(set(u"lesson_card"_s, u"created"_s, m_card, u""_s));
        QVERIFY(!m_data->bookletReady(m_student));
        QVERIFY(set(u"lesson_card"_s, u"created"_s, m_card, created));
        // Linked with a card that is not here yet
        QVERIFY(set(u"lesson_card"_s, u"merged_into"_s, m_card, u"not here yet"_s));
        QVERIFY(!m_data->bookletReady(m_student));
        QVERIFY(set(u"lesson_card"_s, u"merged_into"_s, m_card, u""_s));
        QCOMPARE(tasksOf(book()).size(), 1);
        // No card at all, or a removed one: nothing to wait for
        QVERIFY(set(u"membership"_s, u"card_id"_s, m_membership, u""_s));
        QVERIFY(m_data->bookletReady(m_student));
        QVERIFY(set(u"membership"_s, u"card_id"_s, m_membership, m_card));
        QVERIFY(m_store->remove(u"lesson_card"_s, m_card));
        QVERIFY(m_data->bookletReady(m_student));
    }

    void anAnswerWaitsForAPartlyReceivedTask()
    {
        // A change of a task can be here before the task itself: a record without its student. That
        // is no other student's task, the answer waits (review round 9)
        const QString coupling = couple(m_student);
        const QString task = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString point = m_practice->addPoint(task, u"Langsam"_s);
        QVERIFY(!point.isEmpty());
        const QString round = hold(m_card, u"2026-11-17"_s);
        const auto set = [&](const QString &table, const QString &field, const QString &id, const QString &value) {
            QSqlQuery q(m_db->connection());
            q.prepare(u"UPDATE %1 SET %2 = ? WHERE id = ?"_s.arg(table, field));
            q.addBindValue(value);
            q.addBindValue(id);
            return q.exec() && q.numRowsAffected() == 1;
        };
        const QVariantList said { answer(task, round, 3, 3, ms(u"2026-11-18"_s)) };
        QVERIFY(set(u"practice_task"_s, u"student_id"_s, task, u""_s));
        bool kept = true;
        QVERIFY(!m_data->applyAnswers(m_student, said, {}, &kept));
        QVERIFY2(!kept, "its file may not go");
        QVERIFY(!m_data->bookletReady(m_student));
        // Another student's never will be taken: nothing waits
        QVERIFY(set(u"practice_task"_s, u"student_id"_s, task, u"somebody"_s));
        QVERIFY(!m_data->applyAnswers(m_student, said, {}, &kept));
        QVERIFY(kept);
        QVERIFY(set(u"practice_task"_s, u"student_id"_s, task, m_student));
        QVERIFY(m_data->bookletReady(m_student));
        QVERIFY(set(u"task_point"_s, u"task_id"_s, point, u""_s));
        QVERIFY2(!m_data->bookletReady(m_student), "a point without its task is not here yet");
        QVERIFY(set(u"task_point"_s, u"task_id"_s, point, task));
        QVERIFY(m_data->applyAnswers(m_student, said, {}, &kept));
        QVERIFY(kept);
        Q_UNUSED(coupling)
    }

    void equalTimesOfADay()
    {
        // Two devices with one time and different words: "practised" counts, whoever comes first, and
        // in whichever coupling it stands (review round 9)
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString first = couple(m_student);
        hold(m_card, u"2026-11-17"_s);
        const auto day = [](bool on) { return QVariantMap { { u"2026-11-18"_s, QVariantMap { { u"on"_s, on }, { u"at"_s, 1000.0 } } } }; };
        const auto days = [&] { return m_data->practiceDays(m_student, m_card).value(u"days"_s).toStringList(); };
        QVERIFY(m_data->applyAnswers(m_student, {}, day(false)));
        QVERIFY(days().isEmpty());
        QVERIFY(m_data->applyAnswers(m_student, {}, day(true)));
        QCOMPARE(days(), QStringList { u"2026-11-18"_s });
        QVERIFY(!m_data->applyAnswers(m_student, {}, day(false)));
        QCOMPARE(days(), QStringList { u"2026-11-18"_s });
        const QString newer = couple(m_student, { { u"created"_s, u"2026-11-02"_s }, { u"practice_days"_s, u"{\"2026-11-18\":{\"on\":false,\"at\":1000}}"_s } });
        QCOMPARE(m_data->coupling(m_student).value(u"id"_s).toString(), newer);
        QCOMPARE(days(), QStringList { u"2026-11-18"_s });
        Q_UNUSED(first)
    }

    void theTeacherSeesTheRunningRound()
    {
        // OP-12: the bars on the task card belong to the round that runs, not to the newest
        // answer there is: after a lesson they are empty again, as in the student's app, and
        // the answer to a version that did not win is not shown
        couple(m_student);
        const QString t = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const auto bars = [&] { return m_data->practiceTasks(m_membership).value(0).toMap().value(u"feedback"_s).toMap().value(u"practised"_s).toInt(); };
        const QString first = hold(m_card, u"2026-11-10"_s);
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, first, 3, 3, ms(u"2026-11-11"_s)) }, {}));
        QCOMPARE(bars(), 3);
        const QString second = hold(m_card, u"2026-11-17"_s);
        QCOMPARE(bars(), 0);
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, second, 1, 1, ms(u"2026-11-18"_s)) }, {}));
        QCOMPARE(bars(), 1);
        // A late answer for the lesson before: into the history, not onto the card
        QVERIFY(m_data->applyAnswers(m_student, { answer(t, first, 2, 2, ms(u"2026-11-19"_s)) }, {}));
        QCOMPARE(bars(), 1);
        // The days practised are on the card too
        QCOMPARE(m_data->practiceCardInfo(m_membership).value(u"practised"_s).toMap().value(u"days"_s).toStringList(), QStringList());
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } } } }));
        QCOMPARE(m_data->practiceCardInfo(m_membership).value(u"practised"_s).toMap().value(u"days"_s).toStringList(), QStringList { u"2026-11-18"_s });
    }

    void practiceDaysOfTwoLessons()
    {
        // Decision 24.12.2026 (B): each lesson counts since its own last one. Tuesday the single
        // lesson, Thursday the ensemble; the student marks a day once
        couple(m_student);
        const QString ensembleMembership = join(addLesson(3, 3, u"GU-60-Rau-JM"_s), m_student);
        const QString ensemble = m_practice->ensureCard(ensembleMembership);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        m_practice->addTask(ensemble, m_student, u"Kanon, 2. Stimme"_s);
        hold(m_card, u"2026-11-17"_s);
        hold(ensemble, u"2026-11-19"_s);
        const auto on = [] { return QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } }; };
        QVERIFY(m_data->applyAnswers(m_student, {}, { { u"2026-11-18"_s, on() }, { u"2026-11-20"_s, on() } }));
        const auto shown = [&](const QString &membership) { return m_data->practiceCardInfo(membership).value(u"practised"_s).toMap(); };
        QCOMPARE(shown(m_membership).value(u"days"_s).toStringList(), QStringList({ u"2026-11-18"_s, u"2026-11-20"_s }));
        QCOMPARE(shown(m_membership).value(u"since"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(shown(ensembleMembership).value(u"days"_s).toStringList(), QStringList { u"2026-11-20"_s });
        QCOMPARE(shown(ensembleMembership).value(u"since"_s).toString(), u"2026-11-19"_s);
    }

    void bothFilesOrNone()
    {
        QVERIFY(m_data->bookletContents(m_student).isEmpty());   // not coupled
        couple(m_student);
        m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        const QString a = hold(m_card, u"2026-11-10"_s);
        const QString b = hold(m_card, u"2026-11-17"_s);
        const QList<QJsonObject> files = m_data->bookletContents(m_student);
        QCOMPARE(files.size(), 2);
        QCOMPARE(files.at(0).value(u"format"_s).toInt(), 2);   // first: the one new apps read
        QCOMPARE(files.at(1).value(u"format"_s).toInt(), 1);
        QSqlQuery q(m_db->connection());   // closings in a circle
        QVERIFY(q.exec(u"UPDATE lesson_close SET predecessor = '%1' WHERE id = '%2'"_s.arg(b, a)));
        QVERIFY(m_data->bookletContents(m_student).isEmpty());   // OP-10: the files stay as they are
    }

    void onlyNewAnswersAreReported()
    {
        // The same file is read at every look into the folder; "answers arrived" only once
        couple(m_student);
        const QString task = m_practice->addTask(m_card, m_student, u"Bourrée"_s);
        hold(m_card, u"2026-11-17"_s);
        const QString name = m_data->bookletContent(m_student).value(u"tasks"_s).toArray().at(0).toObject().value(u"id"_s).toString();
        const QVariantMap old { { name, QVariantMap { { u"practiced"_s, 2 }, { u"works"_s, 3 }, { u"at"_s, double(ms(u"2026-11-18"_s)) } } } };
        QVERIFY(m_data->applyFeedback(m_student, old, {}));
        QVERIFY(!m_data->applyFeedback(m_student, old, {}));
        QCOMPARE(m_practice->feedback(task, m_student).size(), 1);
        const QVariantList question { QVariantMap { { u"id"_s, u"q1"_s }, { u"text"_s, u"Wie schnell?"_s }, { u"at"_s, 5.0 } } };
        QVERIFY(m_data->applyFeedback(m_student, {}, question));
        QVERIFY(!m_data->applyFeedback(m_student, old, question));
    }

    void withoutTheTaskModel()
    {
        // Schema 8 (real data): no format 2, the old book as before
        delete m_practice;
        m_practice = nullptr;
        delete m_data;
        m_data = nullptr;
        Database db;
        QVERIFY(db.open(m_dir.filePath(u"productive.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        const QString s = store.create(u"student"_s, { { u"forename"_s, u"Ida"_s } });
        QVERIFY(!store.create(u"coupling"_s, { { u"student_id"_s, s }, { u"created"_s, u"2026-11-01"_s } }).isEmpty());
        QVERIFY(data.practiceBooklet(s).isEmpty());
        QVERIFY(data.bookletReady(s));
        QCOMPARE(data.bookletContent(s).value(u"format"_s).toInt(), 1);
        QVERIFY(!data.applyAnswers(s, { answer(u"t"_s, u"r"_s, 1, 1, 1000) }, { { u"2026-11-18"_s, QVariantMap { { u"on"_s, true }, { u"at"_s, 1000.0 } } } }));
        QVERIFY(data.practiceDays(s, QString()).value(u"days"_s).toStringList().isEmpty());
    }
};

QTEST_MAIN(TestStudentBook)
#include "tst_studentbook.moc"
