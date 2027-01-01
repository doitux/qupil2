// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The practice book's data in the teacher's Qupil: tasks of a lesson, open tasks moving on
// to the next lesson, group copies, the student's feedback, the coupling. Invented data.

#include <QJsonArray>
#include <QJsonDocument>
#include <QSqlQuery>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

#include "Clock.h"
#include "DataService.h"
#include "Database.h"
#include "NextcloudShares.h"
#include "NoteFormat.h"
#include "Store.h"

using namespace Qt::StringLiterals;
using namespace Qupil;

//! A Nextcloud as far as ending a link goes: answers "METHOD path" with a set status
//! (the longest matching path start wins) and notes every request. Invented data only.
class FakeNextcloud : public QTcpServer
{
public:
    QHash<QString, int> answers;   // "PROPFIND /nc/public.php/webdav/" -> 207
    QStringList requests;          // "DELETE /nc/ocs/…/shares/7"

    FakeNextcloud()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection()) {
                auto buffer = std::make_shared<QByteArray>();
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer] {
                    *buffer += socket->readAll();
                    const qsizetype end = buffer->indexOf("\r\n\r\n");
                    if (end < 0)
                        return;
                    const QList<QByteArray> line = buffer->left(buffer->indexOf("\r\n")).split(' ');
                    const QString request = QString::fromLatin1(line.value(0)) + u' '
                                            + QUrl(QString::fromLatin1(line.value(1))).path();
                    requests << request;
                    int status = 404;
                    qsizetype best = -1;
                    for (auto it = answers.cbegin(); it != answers.cend(); ++it)
                        if (request.startsWith(it.key()) && it.key().size() > best) {
                            best = it.key().size();
                            status = it.value();
                        }
                    const QByteArray body = request.startsWith(u"DELETE"_s)
                        ? "{\"ocs\":{\"meta\":{\"statuscode\":" + QByteArray::number(status == 200 ? 200 : status) + "}}}"
                        : QByteArray();
                    socket->write("HTTP/1.1 " + QByteArray::number(status) + " X\r\nContent-Length: "
                                  + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
                    socket->disconnectFromHost();
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }
    QString url(const QString &path) const { return u"http://127.0.0.1:%1%2"_s.arg(serverPort()).arg(path); }
};

class TestTasks : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Database *m_db = nullptr;
    Store *m_store = nullptr;
    DataService *m_data = nullptr;
    QString m_student, m_lesson, m_membership;

    QString addStudent(const QString &forename)
    {
        return m_store->create(u"student"_s, { { u"forename"_s, forename }, { u"surname"_s, u"Test"_s } });
    }
    QString join(const QString &lesson, const QString &student)
    {
        return m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
                                                  { u"start_date"_s, u"2026-09-01"_s } });
    }
    static QVariantMap task(const QString &title, const QStringList &hints = {}, int kind = 0, const QString &id = {})
    {
        return { { u"id"_s, id }, { u"title"_s, title }, { u"hints"_s, hints }, { u"kind"_s, kind } };
    }

private slots:
    void init()
    {
        delete m_data;
        delete m_store;
        delete m_db;
        QFile::remove(m_dir.filePath(u"q.db"_s));
        m_db = new Database;
        QVERIFY(m_db->open(m_dir.filePath(u"q.db"_s)));
        m_store = new Store(m_db);
        m_data = new DataService(m_store, nullptr);
        m_student = addStudent(u"Mia"_s);
        m_lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"15:00"_s },
                                                  { u"end_time"_s, u"15:45"_s } });
        m_membership = join(m_lesson, m_student);
    }
    void cleanupTestCase()
    {
        delete m_data;
        delete m_store;
        delete m_db;
    }

    void practiceTasksStayOffProductiveSchema()
    {
        QCOMPARE(m_db->schemaVersion(), 8);
        QVERIFY(!m_data->practiceTasksAvailable());
        QVERIFY(m_data->practiceTasks(m_membership).isEmpty());
        QVERIFY(m_data->savePracticeTask(m_student, m_membership, QString(), u"Frei"_s,
                                         { QVariantMap { { u"text"_s, u"Punkt"_s } } }).isEmpty());
        QVERIFY(!m_data->deletePracticeTask(m_membership, u"irgendetwas"_s));
        QVERIFY(m_data->practiceLessons(m_membership).isEmpty());
        QVERIFY(m_data->completePracticeLesson(m_student, m_membership, u"2026-12-15"_s).isEmpty());
        QVERIFY(m_store->create(u"practice_task"_s, { { u"student_id"_s, m_student },
                                                      { u"membership_id"_s, m_membership } }).isEmpty());
        QVERIFY(m_store->create(u"lesson_close"_s, { { u"student_id"_s, m_student } }).isEmpty());
        QVERIFY(!m_db->connection().tables().contains(u"practice_task"_s));
        QVERIFY(!m_db->connection().tables().contains(u"task_point"_s));
        QVERIFY(!m_db->connection().tables().contains(u"lesson_close"_s));
    }

    void saveAndEdit()
    {
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-17"_s,
                                  { task(u"Bourrée Takt 17–24 langsam"_s, { u"Metronom 60"_s, u"  Bogen   locker  "_s, u""_s }),
                                    task(u"Noten Suzuki 3 besorgen"_s, {}, 1) }, false));
        QVariantList list = m_data->tasksOn(m_membership, u"2026-11-17"_s);
        QCOMPARE(list.size(), 2);
        QVariantMap first = list.at(0).toMap();
        QCOMPARE(first.value(u"title"_s).toString(), u"Bourrée Takt 17–24 langsam"_s);
        QCOMPARE(first.value(u"hints"_s).toStringList(), (QStringList { u"Metronom 60"_s, u"Bogen locker"_s }));
        QCOMPARE(first.value(u"since"_s).toString(), u"2026-11-17"_s);
        QCOMPARE(list.at(1).toMap().value(u"kind"_s).toInt(), 1);

        // Edited: the second goes, a new one comes first; empty ones are not saved
        const QString id = first.value(u"id"_s).toString();
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-17"_s,
                                  { task(u"Tonleiter G-Dur"_s), task(u"Bourrée"_s, { u"Metronom 66"_s }, 0, id), task(u""_s) },
                                  false, list));
        list = m_data->tasksOn(m_membership, u"2026-11-17"_s);
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(0).toMap().value(u"title"_s).toString(), u"Tonleiter G-Dur"_s);
        QCOMPARE(list.at(1).toMap().value(u"id"_s).toString(), id);   // the same record: feedback stays with it
        QCOMPARE(list.at(1).toMap().value(u"hints"_s).toStringList(), QStringList { u"Metronom 66"_s });

        // Only hints, no title: the first line becomes the title
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-24"_s, { task(u""_s, { u"Etüde Nr. 3"_s, u"langsam"_s }) }, false));
        const QVariantMap t = m_data->tasksOn(m_membership, u"2026-11-24"_s).value(0).toMap();
        QCOMPARE(t.value(u"title"_s).toString(), u"Etüde Nr. 3"_s);
        QCOMPARE(t.value(u"hints"_s).toStringList(), QStringList { u"langsam"_s });
        // Newest lesson first
        QCOMPARE(m_data->tasks(m_membership).value(0).toMap().value(u"date"_s).toString(), u"2026-11-24"_s);
    }

    void theTaskEditorTouchesOnlyWhatItsUserChanged()
    {
        // Open in the editor: a new task and a changed hint come from the tablet meanwhile. Saved
        // with a changed title of the other task: both stay (S1, OP-110)
        const QString day = u"2026-11-17"_s;
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"Tonleiter"_s, { u"langsam"_s }), task(u"Etüde"_s), task(u"Kanon"_s) }, false));
        const QVariantList loaded = m_data->tasksOn(m_membership, day);
        const auto id = [&loaded](int i) { return loaded.at(i).toMap().value(u"id"_s).toString(); };
        QVERIFY(m_store->update(u"task"_s, id(0), { { u"hints"_s, u"Metronom 60"_s } }));
        QVERIFY(!m_store->create(u"task"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, day }, { u"title"_s, u"Bourrée"_s } }).isEmpty());
        // The user changed the second and took the third out
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"Tonleiter"_s, { u"langsam"_s }, 0, id(0)), task(u"Etüde Nr. 3"_s, {}, 0, id(1)) },
                                  false, loaded));
        QStringList titles;
        for (const QVariant &v : m_data->tasksOn(m_membership, day))
            titles << v.toMap().value(u"title"_s).toString();
        titles.sort();
        QCOMPARE(titles, (QStringList { u"Bourrée"_s, u"Etüde Nr. 3"_s, u"Tonleiter"_s }));
        QCOMPARE(m_store->get(u"task"_s, id(0)).value(u"hints"_s).toString(), u"Metronom 60"_s);
    }

    void aTaskDeletedElsewhereWhileItWasChangedStays()
    {
        const QString day = u"2026-11-17"_s;
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"Tonleiter"_s), task(u"Etüde"_s) }, false));
        const QVariantList loaded = m_data->tasksOn(m_membership, day);
        const auto id = [&loaded](int i) { return loaded.at(i).toMap().value(u"id"_s).toString(); };
        QVERIFY(m_store->remove(u"task"_s, id(0)) && m_store->remove(u"task"_s, id(1)));
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"Tonleiter in Terzen"_s, {}, 0, id(0)), task(u"Etüde"_s, {}, 0, id(1)) }, false, loaded));
        const QVariantList now = m_data->tasksOn(m_membership, day);
        QCOMPARE(now.size(), 1);   // what was typed is there; the untouched one stays deleted
        QCOMPARE(now.first().toMap().value(u"title"_s).toString(), u"Tonleiter in Terzen"_s);
    }

    void anEarlierTaskTakenAlongElsewhereIsNotDeleted_data()
    {
        QTest::addColumn<bool>("done");
        QTest::newRow("done") << true;
        QTest::newRow("not taken along") << false;
    }
    void anEarlierTaskTakenAlongElsewhereIsNotDeleted()
    {
        // The editor of today's lesson is open with an open task of an earlier one. The iPad's change comes:
        // the task is today's now. Then it is ticked off here, or taken out of the window: neither says
        // "delete" (review round 5 of PR #33)
        QFETCH(bool, done);
        const QString day = u"2026-11-17"_s;
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-10"_s, { task(u"Tonleiter"_s) }, false));
        const QVariantList loaded = m_data->openTasksBefore(m_membership, day);
        QCOMPARE(loaded.size(), 1);
        const QString id = loaded.first().toMap().value(u"id"_s).toString();
        QVERIFY(m_store->update(u"task"_s, id, { { u"date"_s, day }, { u"since"_s, u"2026-11-10"_s } }));
        QVERIFY(!done || m_data->closeTask(id, true));
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"Etüde"_s) }, false, loaded));
        const QVariantMap t = m_store->get(u"task"_s, id);
        QCOMPARE(t.value(u"deleted"_s).toInt(), 0);
        QCOMPARE(t.value(u"title"_s).toString(), u"Tonleiter"_s);
        QCOMPARE(!t.value(u"closed"_s).toString().isEmpty(), done);
    }

    void anEarlierTaskEditedAndDoneKeepsBoth_data()
    {
        QTest::addColumn<QString>("title");
        QTest::addColumn<QStringList>("hints");
        QTest::addColumn<bool>("movedElsewhere");
        for (const bool moved : { false, true }) {
            const char *by = moved ? ", taken along on another device meanwhile" : "";
            QTest::addRow("another hint%s", by) << u"Tonleiter"_s << QStringList { u"Metronom 80"_s } << moved;
            QTest::addRow("another title%s", by) << u"Tonleiter in Terzen"_s << QStringList { u"langsam"_s } << moved;
            QTest::addRow("nothing else%s", by) << u"Tonleiter"_s << QStringList { u"langsam"_s } << moved;
            QTest::addRow("emptied%s", by) << QString() << QStringList() << moved;
        }
    }
    void anEarlierTaskEditedAndDoneKeepsBoth()
    {
        // Changed and ticked off in one window: it stays in the lesson it was given in, closed, with what was
        // typed. One device is enough (review round 6 of PR #33)
        QFETCH(QString, title);
        QFETCH(QStringList, hints);
        QFETCH(bool, movedElsewhere);
        const QString given = u"2026-11-10"_s, day = u"2026-11-17"_s;
        QVERIFY(m_data->saveTasks(m_membership, given, { task(u"Tonleiter"_s, { u"langsam"_s }) }, false));
        const QVariantList loaded = m_data->openTasksBefore(m_membership, day);
        const QString id = loaded.value(0).toMap().value(u"id"_s).toString();
        QVERIFY(!movedElsewhere || m_store->update(u"task"_s, id, { { u"date"_s, day }, { u"since"_s, given } }));
        QVERIFY(m_store->update(u"task"_s, id, { { u"kind"_s, 1 } }));   // changed elsewhere, untouched here
        QVariantMap done = task(title, hints, 0, id);
        done.insert(u"closed"_s, true);
        done.insert(u"stays"_s, true);
        QVERIFY(m_data->saveTasks(m_membership, day, { done, task(u"Etüde"_s) }, false, loaded));
        const QVariantMap t = m_store->get(u"task"_s, id);
        QCOMPARE(t.value(u"title"_s).toString(), title.isEmpty() ? u"Tonleiter"_s : title);
        QCOMPARE(t.value(u"hints"_s).toString(), hints.isEmpty() ? u"langsam"_s : hints.join(u'\n'));
        QCOMPARE(t.value(u"kind"_s).toInt(), 1);
        QCOMPARE(t.value(u"closed"_s).toString(), Clock::today().toString(Qt::ISODate));
        QCOMPARE(t.value(u"date"_s).toString(), movedElsewhere ? day : given);
        QCOMPARE(t.value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->select(u"task"_s, u"deleted = 0"_s).size(), 2);
    }

    void anEarlierGroupTaskDoneByOneStaysOpenForTheOthers()
    {
        // As before: "done" is said of the student the window is open for, a new hint is for all of them
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 3 }, { u"start_time"_s, u"16:00"_s } });
        const QString a = join(group, addStudent(u"Ada"_s)), b = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(a, u"2026-11-10"_s, { task(u"Tonleiter"_s, { u"langsam"_s }) }, true));
        const QVariantList loaded = m_data->openTasksBefore(a, u"2026-11-17"_s);
        QVariantMap done = task(u"Tonleiter"_s, { u"Metronom 80"_s }, 0, loaded.value(0).toMap().value(u"id"_s).toString());
        done.insert(u"closed"_s, true);
        done.insert(u"stays"_s, true);
        QVERIFY(m_data->saveTasks(a, u"2026-11-17"_s, { done }, true, loaded));
        for (const QString &m : { a, b }) {
            const QVariantMap t = m_store->select(u"task"_s, u"membership_id = ?"_s, { m }).value(0);
            QCOMPARE(t.value(u"hints"_s).toString(), u"Metronom 80"_s);
            QCOMPARE(t.value(u"date"_s).toString(), u"2026-11-10"_s);
            QCOMPARE(t.value(u"closed"_s).toString().isEmpty(), m == b);
        }
    }

    void aRestoredGroupEventIsInTheRemainingPlayersBooklet()
    {
        // The item names Ada's copy. She was deleted while the event was; the event is there again: Ben plays,
        // and reads of it, with his own title (review round 6 of PR #33)
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 }, { u"irregular"_s, 1 } });
        const QString ada = addStudent(u"Ada"_s), ben = addStudent(u"Ben"_s);
        const QString adas = join(lesson, ada), bens = join(lesson, ben);
        const QString hers = m_store->create(u"piece"_s, { { u"membership_id"_s, adas }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo, nur für Ada"_s } });
        const QString his = m_store->create(u"piece"_s, { { u"membership_id"_s, bens }, { u"group_key"_s, u"duo"_s }, { u"title"_s, u"Duo"_s } });
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(20).toString(Qt::ISODate) } });
        QVERIFY(m_data->addToProgramme(event, { hers }));
        QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, ben }, { u"created"_s, u"2026-01-01"_s } }).isEmpty());
        QVERIFY(m_data->deleteEvent(event) && m_data->deleteStudent(ada));
        const auto events = [&] { return m_data->bookletContent(ben).value(u"events"_s).toArray(); };
        QCOMPARE(events().size(), 0);
        QVERIFY(m_store->update(u"event"_s, event, { { u"deleted"_s, 0 } }));   // as after a sync
        const QVariantList programme = m_data->event(event).value(u"programme"_s).toList();
        QCOMPARE(programme.size(), 1);
        QCOMPARE(programme.first().toMap().value(u"pieceId"_s).toString(), his);
        QCOMPARE(events().size(), 1);
        QCOMPARE(events().first().toObject().value(u"contribution"_s).toString(), u"Duo"_s);
        QVERIFY(m_store->remove(u"piece"_s, his));   // nobody plays it now
        QCOMPARE(events().size(), 0);
    }

    void aGroupsPieceStaysInTheProgramme_data()
    {
        QTest::addColumn<int>("days");
        QTest::addColumn<int>("named");   // whose copy is taken out: the one the item names, or another
        for (const int days : { -20, 20 })
            for (const int named : { 0, 1 })
                QTest::addRow("%s, %s", days < 0 ? "past" : "to come", named == 0 ? "the copy the item names" : "another copy") << days << named;
    }
    void aGroupsPieceStaysInTheProgramme()
    {
        // One of three does not play: their copy is taken out. The item names one of the copies, by chance
        // (fresh check of 31.12.2026)
        QFETCH(int, days);
        QFETCH(int, named);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        QStringList members;
        for (const QString &name : { u"Anna"_s, u"Ben"_s, u"Cleo"_s })
            members << join(group, addStudent(name));
        const QString first = m_data->addPiece(members.first(), { { u"title"_s, u"Trio"_s } }, true);
        const QString key = m_store->get(u"piece"_s, first).value(u"group_key"_s).toString();
        const auto copyOf = [&](int i) { return m_store->select(u"piece"_s, u"group_key = ? AND membership_id = ?"_s, { key, members.at(i) }).value(0).value(u"id"_s).toString(); };
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(days).toString(Qt::ISODate) } });
        QVERIFY(m_data->addToProgramme(event, { first }));
        QVERIFY(m_data->deletePiece(copyOf(named), false));
        const auto programme = [&] { return m_data->event(event).value(u"programme"_s).toList(); };
        QCOMPARE(programme().size(), 1);
        const QString names = programme().first().toMap().value(u"performers"_s).toString();
        QCOMPARE(names.contains(u"Anna"_s), named != 0);
        QCOMPARE(names.contains(u"Ben"_s), named != 1);
        QVERIFY(names.contains(u"Cleo"_s));
        // The last ones: now nobody plays it
        QVERIFY(m_data->deletePiece(copyOf(2), false) && m_data->deletePiece(copyOf(1 - named), false));
        QCOMPARE(programme().size(), 0);
        // The item of a past event is only not shown: another device may have written in what was played
        QCOMPARE(m_store->select(u"event_item"_s, u"deleted = 0"_s).size(), days < 0 ? 1 : 0);
    }

    void aPlanForAllReachesEverybody_data()
    {
        QTest::addColumn<bool>("note");
        QTest::addColumn<int>("who");   // who has one of their own on that day
        for (const bool note : { false, true })
            for (const int who : { 0, 1, 3 })
                QTest::addRow("%s, %s", note ? "the private part of a plan, into the note" : "a new plan", who == 0 ? "the one it is written at has one" : who == 1 ? "another has one" : "nobody has one") << note << who;
    }
    void aPlanForAllReachesEverybody()
    {
        // Who has a plan (or a note) of their own on that day gets it added there, the others get a new one.
        // Before, only the one with their own got anything (fresh check of 31.12.2026)
        QFETCH(bool, note);
        QFETCH(int, who);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-17"_s;
        QStringList members;
        for (const QString &name : { u"Anna"_s, u"Ben"_s, u"Cleo"_s })
            members << join(group, addStudent(name));
        const QString table = note ? u"note"_s : u"plan"_s;
        if (who < 3)
            QVERIFY(!m_store->create(table, { { u"membership_id"_s, members.at(who) }, { u"date"_s, day }, { u"content"_s, u"Eigenes"_s } }).isEmpty());
        if (note) {   // as planToTasks does with what is marked private
            const QString plan = m_data->savePlan(members.first(), {}, day, u"Etüde"_s, true, {});
            QVERIFY(m_data->planToTasks(plan, u"Etüde"_s, {}, true, u"Vibrato"_s, u"Etüde"_s));
        } else {
            const QString id = m_data->savePlan(members.first(), {}, day, u"Vibrato"_s, true, {});
            QCOMPARE(m_store->get(u"plan"_s, id).value(u"membership_id"_s).toString(), members.first());
        }
        for (int i = 0; i < 3; ++i) {
            const auto there = m_store->select(table, u"deleted = 0 AND membership_id = ? AND date = ?"_s, { members.at(i), day });
            QCOMPARE(there.size(), 1);
            QVERIFY(there.first().value(u"content"_s).toString().contains(u"Vibrato"_s));
            QCOMPARE(there.first().value(u"content"_s).toString().contains(u"Eigenes"_s), i == who);
        }
    }

    void aPieceOfWhoLeftDoesNotKeepAProgrammeToCome_data()
    {
        QTest::addColumn<bool>("forAll");
        QTest::addColumn<bool>("namesWhoLeft");
        for (const bool all : { false, true })
            for (const bool left : { false, true })
                QTest::addRow("%s, the item names %s", all ? "for all" : "the last one alone", left ? "who left" : "who is there") << all << left;
    }
    void aPieceOfWhoLeftDoesNotKeepAProgrammeToCome()
    {
        // Whichever copy the item names: nobody of the group has the piece any more, so it is in no programme
        // to come, and stays where it was played (fresh check of 31.12.2026)
        QFETCH(bool, forAll);
        QFETCH(bool, namesWhoLeft);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        const QString annas = m_data->addPiece(anna, { { u"title"_s, u"Duo"_s } }, true);
        const QString bens = m_store->select(u"piece"_s, u"membership_id = ?"_s, { ben }).value(0).value(u"id"_s).toString();
        QStringList events;
        for (const int days : { -20, 20 }) {
            events << m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(days).toString(Qt::ISODate) } });
            QVERIFY(m_data->addToProgramme(events.last(), { namesWhoLeft ? annas : bens }));
        }
        QVERIFY(m_store->update(u"membership"_s, anna, { { u"end_date"_s, Clock::today().addDays(-5).toString(Qt::ISODate) } }));
        QVERIFY(m_data->deletePiece(bens, forAll));
        QCOMPARE(m_data->event(events.last()).value(u"programme"_s).toList().size(), 0);
        QCOMPARE(m_data->event(events.first()).value(u"programme"_s).toList().size(), 1);
    }

    void whoCameBackIsInTheGroup()
    {
        // Cleo left and is there again, with a membership of her own: "for all" is for her too, also what she
        // had from the first time (fresh check of 31.12.2026)
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString cleo = addStudent(u"Cleo"_s), anna = join(group, addStudent(u"Anna"_s)), first = join(group, cleo);
        const QString piece = m_data->addPiece(anna, { { u"title"_s, u"Duo"_s }, { u"state"_s, 1 } }, true);
        const QString hers = m_store->select(u"piece"_s, u"membership_id = ?"_s, { first }).value(0).value(u"id"_s).toString();
        QVERIFY(m_store->update(u"membership"_s, first, { { u"end_date"_s, u"2026-10-01"_s } }));
        QVERIFY(m_data->updatePiece(piece, { { u"state"_s, 2 } }, true));
        QCOMPARE(m_store->get(u"piece"_s, hers).value(u"state"_s).toInt(), 1);
        QVERIFY(!join(group, cleo).isEmpty());
        QVERIFY(m_data->updatePiece(piece, { { u"state"_s, 3 } }, true));
        QCOMPARE(m_store->get(u"piece"_s, hers).value(u"state"_s).toInt(), 3);
    }

    void aPieceDeletedForAllLeavesTheProgrammesToCome()
    {
        // Cleo left and keeps her copy: she played it in June, and will not play it alone next month
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString anna = join(group, addStudent(u"Anna"_s)), cleo = join(group, addStudent(u"Cleo"_s));
        const QString piece = m_data->addPiece(anna, { { u"title"_s, u"Duo"_s } }, true);
        QStringList events;
        for (const int days : { -20, 20 }) {
            events << m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(days).toString(Qt::ISODate) } });
            QVERIFY(m_data->addToProgramme(events.last(), { piece }));
        }
        QVERIFY(m_store->update(u"membership"_s, cleo, { { u"end_date"_s, Clock::today().addDays(-5).toString(Qt::ISODate) } }));
        QVERIFY(m_data->deletePiece(piece, true));
        const QVariantList past = m_data->event(events.first()).value(u"programme"_s).toList();
        QCOMPARE(past.size(), 1);
        QVERIFY(past.first().toMap().value(u"performers"_s).toString().contains(u"Cleo"_s));
        QCOMPARE(m_data->event(events.last()).value(u"programme"_s).toList().size(), 0);
    }

    void forAllMeansWhoIsInTheGroupNow_data()
    {
        QTest::addColumn<QString>("entity");
        QTest::addColumn<bool>("remove");
        QTest::addColumn<bool>("fromFormer");
        for (const QString &entity : { u"note"_s, u"piece"_s, u"task"_s })
            for (const bool remove : { false, true })
                for (const bool former : { false, true })
                    QTest::addRow("%s, %s, %s", qPrintable(entity), remove ? "deleted" : "changed", former ? "at the former student" : "at one of the group") << entity << remove << former;
    }
    void forAllMeansWhoIsInTheGroupNow()
    {
        // "For all 2 students" says the window: Cleo left the group, what is written at her stays as it was
        // (user's decision of 31.12.2026). Opened at her, her own is meant as well
        QFETCH(QString, entity);
        QFETCH(bool, remove);
        QFETCH(bool, fromFormer);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-10"_s;
        QStringList members;
        for (const QString &name : { u"Anna"_s, u"Ben"_s, u"Cleo"_s })
            members << join(group, addStudent(name));
        const QString field = entity == u"note"_s ? u"content"_s : u"title"_s;
        QString id;
        if (entity == u"note"_s)
            id = m_data->addNote(members.first(), day, u"Vibrato"_s, true);
        else if (entity == u"piece"_s)
            id = m_data->addPiece(members.first(), { { u"title"_s, u"Vibrato"_s } }, true);
        else
            QVERIFY(m_data->saveTasks(members.first(), day, { task(u"Vibrato"_s) }, true));
        QVERIFY(m_store->update(u"membership"_s, members.last(), { { u"end_date"_s, u"2026-11-30"_s } }));
        QStringList ids;
        for (const QString &m : std::as_const(members))
            ids << m_store->select(entity, u"membership_id = ?"_s, { m }).value(0).value(u"id"_s).toString();
        const auto at = [&](int i) { return m_store->get(entity, ids.at(i)); };
        id = at(fromFormer ? 2 : 0).value(u"id"_s).toString();
        const QString opened = members.at(fromFormer ? 2 : 0);
        const QVariantList shown = entity == u"note"_s ? m_data->notes(opened) : entity == u"piece"_s ? m_data->pieces(opened) : m_data->tasksOn(opened, day);
        QCOMPARE(shown.value(0).toMap().value(u"shared"_s).toInt(), fromFormer ? 3 : 2);
        if (entity == u"note"_s)
            QVERIFY(remove ? m_data->deleteNote(id, true) : m_data->updateNote(id, {}, u"Triller"_s, true, u"Vibrato"_s, false));
        else if (entity == u"piece"_s)
            QVERIFY(remove ? m_data->deletePiece(id, true) : m_data->updatePiece(id, { { u"title"_s, u"Triller"_s } }, true));
        else
            QVERIFY(remove ? m_data->deleteTask(id, true) : m_data->saveTasks(opened, day, { task(u"Triller"_s, {}, 0, id) }, true, shown));
        for (int i = 0; i < 3; ++i) {
            const bool meant = i < 2 || fromFormer;
            QCOMPARE(at(i).value(u"deleted"_s).toInt() != 0, meant && remove);
            QCOMPARE(at(i).value(field).toString(), meant && !remove ? u"Triller"_s : u"Vibrato"_s);
        }
    }

    void whoIsNewGetsNothingOld()
    {
        // Cleo joins later: the window of what is there says 2 and changes 2; something new is for all 3
        // (user's decision of 31.12.2026, review round 7 of PR #33)
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-10"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        const QString note = m_data->addNote(anna, day, u"Vibrato"_s, true), piece = m_data->addPiece(anna, { { u"title"_s, u"Duo"_s } }, true);
        const QString plan = m_data->savePlan(anna, {}, day, u"Etüde"_s, true, {});
        const QString cleo = join(group, addStudent(u"Cleo"_s));
        QCOMPARE(m_data->groupSize(anna), 3);
        QCOMPARE(m_data->reached(u"note"_s, note), 2);
        QCOMPARE(m_data->reached(u"piece"_s, piece), 2);
        QCOMPARE(m_data->reached(u"plan"_s, plan), 2);
        QVERIFY(m_data->updateNote(note, {}, u"Triller"_s, true, u"Vibrato"_s, false) && m_data->updatePiece(piece, { { u"title"_s, u"Duett"_s } }, true));
        QVERIFY(m_data->notes(cleo).isEmpty() && m_data->pieces(cleo).isEmpty() && m_data->plans(cleo).isEmpty());
        QCOMPARE(m_data->notes(ben).value(0).toMap().value(u"content"_s).toString(), u"Triller"_s);
        QCOMPARE(m_data->reached(u"note"_s, m_data->addNote(anna, u"2026-11-17"_s, u"Neu"_s, true)), 3);
        QCOMPARE(m_data->notes(cleo).size(), 1);
    }

    void theLastCopyOfWhoLeftTakesTheItemAlong()
    {
        // Only Ben has the piece, and he left: deleted, it is out of the programme to come, with its item
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        const QString ben = join(group, addStudent(u"Ben"_s));
        const QString piece = m_data->addPiece(ben, { { u"title"_s, u"Duo"_s } }, false);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(20).toString(Qt::ISODate) } });
        QVERIFY(m_data->addToProgramme(event, { piece }));
        QVERIFY(m_store->update(u"membership"_s, ben, { { u"end_date"_s, Clock::today().addDays(-3).toString(Qt::ISODate) } }));
        QVERIFY(m_data->deletePiece(piece, false));
        QCOMPARE(m_store->select(u"event_item"_s, u"deleted = 0"_s).size(), 0);
    }

    void aPieceFinishedBeforeKeepsItsEnd()
    {
        // "Finish the pieces" of an event: one that was finished in July was not finished today
        const QString piece = m_data->addPiece(m_membership, { { u"title"_s, u"Menuett"_s }, { u"state"_s, 4 }, { u"end_date"_s, u"2026-07-01"_s } }, false);
        const QString other = m_data->addPiece(m_membership, { { u"title"_s, u"Marsch"_s }, { u"state"_s, 3 } }, false);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-20"_s } });
        QVERIFY(m_data->addToProgramme(event, { piece, other }) && m_data->setEventState(event, 1, false, true));
        QCOMPARE(m_store->get(u"piece"_s, piece).value(u"end_date"_s).toString(), u"2026-07-01"_s);
        QCOMPARE(m_store->get(u"piece"_s, other).value(u"end_date"_s).toString(), Clock::today().toString(Qt::ISODate));
        QCOMPARE(m_store->get(u"piece"_s, other).value(u"state"_s).toInt(), 4);
    }

    void aTaskDeletedForOneStaysForTheOthers_data()
    {
        QTest::addColumn<bool>("taken");
        QTest::newRow("the window still has it") << false;
        QTest::newRow("taken out of the window") << true;
    }
    void aClosedCopyKeepsItsPlaceInItsLesson()
    {
        // Ben closed the last of three; Anna takes hers along, where it is the first. In the lesson of before
        // Ben's stays the third (review round 10 of PR #33)
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-10"_s, next = u"2026-11-17"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Tonleiter"_s), task(u"Etüde"_s), task(u"Menuett"_s) }, true));
        const QString hers = m_data->tasksOn(anna, day).value(2).toMap().value(u"id"_s).toString(), his = m_data->tasksOn(ben, day).value(2).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->update(u"task"_s, his, { { u"closed"_s, day } }));
        for (int i : { 0, 1 })
            QVERIFY(m_store->update(u"task"_s, m_data->tasksOn(anna, day).value(i).toMap().value(u"id"_s).toString(), { { u"closed"_s, day } }));
        const QVariantList loaded = m_data->openTasksBefore(anna, next);
        QCOMPARE(loaded.size(), 1);
        QVERIFY(m_data->saveTasks(anna, next, { task(u"Menuett"_s, {}, 0, hers) }, true, loaded));
        QCOMPARE(m_store->get(u"task"_s, hers).value(u"date"_s).toString(), next);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"date"_s).toString(), day);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"position"_s).toInt(), 2);
    }

    void aTaskClosedElsewhereStaysInItsLesson_data()
    {
        QTest::addColumn<bool>("typed");
        QTest::newRow("nothing typed") << false;
        QTest::newRow("a word more") << true;
    }
    void aTaskClosedElsewhereStaysInItsLesson()
    {
        // The window of the next lesson is open with a task of the one before; it is ticked off on another
        // device meanwhile. It stays closed where it was, with what was typed (OP-127)
        QFETCH(bool, typed);
        const QString day = u"2026-11-10"_s, next = u"2026-11-17"_s;
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"Tonleiter"_s), task(u"Etüde"_s) }, false));
        const QVariantList loaded = m_data->openTasksBefore(m_membership, next);
        QCOMPARE(loaded.size(), 2);
        QCOMPARE(loaded.value(1).toMap().value(u"title"_s).toString(), u"Etüde"_s);   // in the order they were given in
        const QString id = loaded.value(1).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->update(u"task"_s, id, { { u"closed"_s, day } }));
        QVERIFY(m_data->saveTasks(m_membership, next, { task(typed ? u"Etüde langsam"_s : u"Etüde"_s, {}, 0, id) }, false, { loaded.value(1) }));
        const QVariantMap t = m_store->get(u"task"_s, id);
        QCOMPARE(t.value(u"date"_s).toString(), day);
        QCOMPARE(t.value(u"closed"_s).toString(), day);
        QCOMPARE(t.value(u"position"_s).toInt(), 1);
        QCOMPARE(t.value(u"title"_s).toString(), typed ? u"Etüde langsam"_s : u"Etüde"_s);
    }

    void aCopyInALaterLessonKeepsItsPlace()
    {
        // Ben's copy is in the lesson after already, as the second there. Ordered anew for all in Anna's
        // earlier lesson, it keeps its place (OP-127)
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-10"_s, next = u"2026-11-17"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Tonleiter"_s), task(u"Etüde"_s) }, true));
        const QVariantList loaded = m_data->tasksOn(anna, day);
        const QString his = m_data->tasksOn(ben, day).value(1).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->update(u"task"_s, his, { { u"date"_s, next }, { u"since"_s, day }, { u"position"_s, 1 } }));
        const QString first = loaded.value(0).toMap().value(u"id"_s).toString(), second = loaded.value(1).toMap().value(u"id"_s).toString();
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Etüde"_s, {}, 0, second), task(u"Tonleiter"_s, {}, 0, first) }, true, loaded));
        QCOMPARE(m_store->get(u"task"_s, second).value(u"position"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"date"_s).toString(), next);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"position"_s).toInt(), 1);
    }

    void aTaskDeletedForOneStaysForTheOthers()
    {
        // The window is open at Anna; her copy is deleted on another device, for her alone. Saved here for all,
        // Ben keeps his: nobody took the task out of the window (review round 7 of PR #33)
        QFETCH(bool, taken);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-17"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Tonleiter"_s) }, true));
        const QVariantList loaded = m_data->tasksOn(anna, day);
        const QString hers = loaded.value(0).toMap().value(u"id"_s).toString(), his = m_data->tasksOn(ben, day).value(0).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->remove(u"task"_s, hers));
        QVariantList list { task(u"Etüde"_s) };
        if (!taken)
            list.prepend(task(u"Tonleiter"_s, {}, 0, hers));
        QVERIFY(m_data->saveTasks(anna, day, list, true, loaded));
        QCOMPARE(m_store->get(u"task"_s, his).value(u"deleted"_s).toInt() != 0, taken);
        QVERIFY(m_store->get(u"task"_s, hers).value(u"deleted"_s).toInt() != 0);
        QCOMPARE(m_data->tasksOn(ben, day).size(), taken ? 1 : 2);
    }

    void whatWasTypedReachesWhoStillHasTheTask_data()
    {
        QTest::addColumn<bool>("earlier");
        QTest::newRow("of this lesson") << false;
        QTest::newRow("of an earlier lesson") << true;
    }
    void whatWasTypedReachesWhoStillHasTheTask()
    {
        // As above, and here its title was changed: Ben's task gets it and stays the same one, with what he
        // answered. Anna gets hers anew; Cleo, who joined later, nothing old (check before review round 8 of PR #33)
        QFETCH(bool, earlier);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-17"_s, given = earlier ? u"2026-11-10"_s : day;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(anna, given, { task(u"Tonleiter"_s) }, true));
        const QString cleo = join(group, addStudent(u"Cleo"_s));
        const QVariantList loaded = earlier ? m_data->openTasksBefore(anna, day) : m_data->tasksOn(anna, day);
        const QString hers = loaded.value(0).toMap().value(u"id"_s).toString(), his = m_data->tasksOn(ben, given).value(0).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->remove(u"task"_s, hers));
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Tonleiter in Terzen"_s, {}, 0, hers) }, true, loaded));
        const QVariantMap kept = m_store->get(u"task"_s, his);
        QCOMPARE(kept.value(u"deleted"_s).toInt(), 0);
        QCOMPARE(kept.value(u"title"_s).toString(), u"Tonleiter in Terzen"_s);
        QCOMPARE(kept.value(u"date"_s).toString(), day);
        QCOMPARE(m_store->select(u"task"_s, u"membership_id = ?"_s, { ben }).size(), 1);
        const QVariantList anew = m_data->tasksOn(anna, day);
        QCOMPARE(anew.size(), 1);
        QCOMPARE(m_store->get(u"task"_s, anew.first().toMap().value(u"id"_s).toString()).value(u"group_key"_s), kept.value(u"group_key"_s));
        QVERIFY(m_data->tasksOn(cleo, day).isEmpty());
    }

    void aKindChangedReachesWhoStillHasTheTask()
    {
        // As above, only the kind was changed: to do instead of to practise (review round 8 of PR #33)
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-17"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Saiten kaufen"_s) }, true));
        const QVariantList loaded = m_data->tasksOn(anna, day);
        const QString hers = loaded.value(0).toMap().value(u"id"_s).toString(), his = m_data->tasksOn(ben, day).value(0).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->remove(u"task"_s, hers));
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Saiten kaufen"_s, {}, 1, hers) }, true, loaded));
        QCOMPARE(m_store->get(u"task"_s, his).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"kind"_s).toInt(), 1);
        QCOMPARE(m_data->tasksOn(anna, day).value(0).toMap().value(u"kind"_s).toInt(), 1);
    }

    void aNoteFromOnesPlanIsForAllWhenSaid()
    {
        // The plan is Anna's alone; the window of the note from it says "for all 2" and is switched on
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), day = u"2026-11-17"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        const QString plan = m_data->savePlan(anna, {}, day, u"Etüde"_s, false, {});
        QVERIFY(!m_data->planToNote(plan, u"Etüde"_s, QString(), true, u"Etüde"_s).isEmpty());
        QCOMPARE(m_data->notes(anna).size(), 1);
        QCOMPARE(m_data->notes(ben).size(), 1);
    }

    void aClosedCopyStaysInItsLesson()
    {
        // Ben is done with it, Anna takes hers along to the next lesson, for all: his stays where it was closed
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } }), given = u"2026-11-10"_s, day = u"2026-11-17"_s;
        const QString anna = join(group, addStudent(u"Anna"_s)), ben = join(group, addStudent(u"Ben"_s));
        QVERIFY(m_data->saveTasks(anna, given, { task(u"Tonleiter"_s) }, true));
        const QString his = m_data->tasksOn(ben, given).value(0).toMap().value(u"id"_s).toString();
        QVERIFY(m_store->update(u"task"_s, his, { { u"closed"_s, given } }));
        const QVariantList loaded = m_data->openTasksBefore(anna, day);
        const QString hers = loaded.value(0).toMap().value(u"id"_s).toString();
        QVERIFY(m_data->saveTasks(anna, day, { task(u"Tonleiter in Terzen"_s, {}, 0, hers) }, true, loaded));
        QCOMPARE(m_store->get(u"task"_s, hers).value(u"date"_s).toString(), day);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"date"_s).toString(), given);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"closed"_s).toString(), given);
        QCOMPARE(m_store->get(u"task"_s, his).value(u"title"_s).toString(), u"Tonleiter in Terzen"_s);
    }

    void aFormSendsOnlyWhatItsUserChanged()
    {
        // OP-108: the student form is open, the tablet brings a note about the student, the form
        // is saved with a new phone number
        QVERIFY(m_store->update(u"student"_s, m_student, { { u"notes"_s, u"alt"_s }, { u"phone"_s, u"1"_s }, { u"rental"_s, 0 } }));
        const QVariantMap loaded = m_data->student(m_student);
        QVERIFY(m_store->update(u"student"_s, m_student, { { u"notes"_s, u"Neue Geige ab Januar"_s } }));
        const QVariantMap sent = DataService::changedFields(loaded, { { u"notes"_s, u"alt"_s }, { u"phone"_s, u"2"_s }, { u"rental"_s, 0.0 } });
        QCOMPARE(sent.keys(), QStringList { u"phone"_s });
        QVERIFY(m_data->update(u"student"_s, m_student, sent));
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"notes"_s).toString(), u"Neue Geige ab Januar"_s);
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"phone"_s).toString(), u"2"_s);
        QCOMPARE(DataService::changedFields({}, sent), sent);   // a new record: everything
        // Compared is what the form would have sent when it was opened, so it is exact: a space counts
        QCOMPARE(DataService::changedFields({ { u"notes"_s, u"Text "_s } }, { { u"notes"_s, u"Text"_s } }).size(), 1);
    }

    void anUnchangedNoteOrPlanIsNotWritten()
    {
        // The task window shows the note of the day and saves with it; the tablet's longer note and
        // its other day stay (S1, review round 1 of PR #33)
        const QString old = u"2026-11-17"_s, other = u"2026-11-18"_s;
        const QString note = m_data->addNote(m_membership, old, u"Tonleiter"_s, false);
        const QString plan = m_data->savePlan(m_membership, {}, old, u"Vibrato"_s, false, {});
        QVERIFY(m_store->update(u"note"_s, note, { { u"content"_s, u"Tonleiter in Terzen"_s }, { u"date"_s, other } }));
        QVERIFY(m_store->update(u"plan"_s, plan, { { u"content"_s, u"Vibrato langsam"_s }, { u"date"_s, other } }));
        QVERIFY(m_data->updateNote(note, {}, u"Tonleiter"_s, false, u"Tonleiter"_s, false));
        QCOMPARE(m_data->savePlan(m_membership, plan, {}, u"Vibrato"_s, false, u"Vibrato"_s), plan);
        const auto is = [&](const QString &entity, const QString &id, const QString &text, const QString &date) {
            const QVariantMap r = m_store->get(entity, id);
            return r.value(u"content"_s).toString() == text && r.value(u"date"_s).toString() == date;
        };
        QVERIFY(is(u"note"_s, note, u"Tonleiter in Terzen"_s, other));
        QVERIFY(is(u"plan"_s, plan, u"Vibrato langsam"_s, other));
        // Only the day changed, only the text changed; and the last change wins as before
        QVERIFY(m_data->updateNote(note, old, u"Tonleiter"_s, false, u"Tonleiter"_s, false));
        QVERIFY(is(u"note"_s, note, u"Tonleiter in Terzen"_s, old));
        QVERIFY(m_data->updateNote(note, {}, u"Etüde"_s, false, u"Tonleiter"_s, false));
        QVERIFY(is(u"note"_s, note, u"Etüde"_s, old));
        QCOMPARE(m_data->savePlan(m_membership, plan, {}, u"Triller"_s, false, u"Vibrato"_s), plan);
        QVERIFY(is(u"plan"_s, plan, u"Triller"_s, other));
    }

    void whatThePlanGotMeanwhileIsNotTakenOff_data()
    {
        QTest::addColumn<QString>("way");
        QTest::addColumn<QString>("rest");
        for (const char *way : { "note", "tasks", "finish" })
            for (const char *rest : { "", "Etüde" })
                QTest::addRow("%s, rest '%s'", way, rest) << QString::fromLatin1(way) << QString::fromUtf8(rest);
    }

    void whatThePlanGotMeanwhileIsNotTakenOff()
    {
        // The window made its note or tasks of the plan as it knew it. The tablet added a point:
        // nobody saw it here, so the plan stays (S1, fresh check of 29.12.2026)
        QFETCH(QString, way);
        QFETCH(QString, rest);
        const QString day = u"2026-11-17"_s, loaded = u"Tonleiter"_s, longer = u"Tonleiter\n\n**Vibrato**\nTakt 5"_s;
        const auto take = [&](const QString &plan, const QString &known) {
            return way == u"note"_s ? !m_data->planToNote(plan, u"Tonleiter"_s, rest, false, known).isEmpty()
                 : way == u"tasks"_s ? m_data->planToTasks(plan, u"Tonleiter"_s, rest, false, {}, known) : m_data->finishPlan(plan, rest, false, known);
        };
        const auto text = [&](const QString &plan) {
            const QVariantMap p = m_store->get(u"plan"_s, plan);
            return p.value(u"deleted"_s).toInt() != 0 ? QString() : p.value(u"content"_s).toString();
        };
        const QString plan = m_data->savePlan(m_membership, {}, day, loaded, false, {});
        QVERIFY(m_store->update(u"plan"_s, plan, { { u"content"_s, longer } }));
        QVERIFY(take(plan, loaded));
        QCOMPARE(text(plan), longer);
        QCOMPARE(m_store->get(u"plan"_s, plan).value(u"date"_s).toString(), day);
        if (way != u"finish"_s)   // what was written here is there as well
            QVERIFY(!m_data->notes(m_membership).isEmpty() || !m_data->tasksOn(m_membership, day).isEmpty());
        // Known as it is: taken off as always
        QVERIFY(take(plan, longer));
        QCOMPARE(text(plan), QString());
        // What is left is a plan of its own for the next lesson
        const auto left = m_store->select(u"plan"_s, u"date = ?"_s, { m_data->nextLessonDate(m_membership, day) });
        QCOMPARE(left.size(), rest.isEmpty() ? 0 : 1);
        QCOMPARE(left.value(0).value(u"content"_s).toString(), rest);
    }

    void aPointThatBeginsWithLessThan()
    {
        // "<f": getting louder up to forte. Each point is read on its own; taken for HTML it was
        // empty, and the plan went with it (S1, fresh check of 29.12.2026)
        const QString day = u"2026-11-17"_s, point = u"<f in Takt 8, dann leiser"_s;
        const QString plan = m_data->savePlan(m_membership, {}, day, u"Etüde\n\n"_s + point, false, {});
        QVERIFY(!m_data->planToNote(plan, u"Etüde"_s, point, false, m_store->get(u"plan"_s, plan).value(u"content"_s).toString()).isEmpty());
        const auto left = m_store->select(u"plan"_s, u"date = ?"_s, { m_data->nextLessonDate(m_membership, day) });
        QCOMPARE(left.size(), 1);
        QVERIFY(left.first().value(u"content"_s).toString().contains(point));
        const QVariantList tasks { QVariantMap { { u"title"_s, u"Etüde"_s }, { u"hints"_s, QStringList { u"<f in Takt 8"_s, u"<p> am Ende"_s, u"langsam"_s } } },
                                   QVariantMap { { u"title"_s, QString() }, { u"hints"_s, QStringList { u"<b> ab Takt 9"_s } } } };
        const QVariantList back = m_data->blocksAsTasks(m_data->tasksAsBlocks(tasks));
        QCOMPARE(back.size(), 2);
        QCOMPARE(back.first().toMap().value(u"hints"_s), tasks.first().toMap().value(u"hints"_s));
        QCOMPARE(back.last().toMap().value(u"title"_s).toString() + back.last().toMap().value(u"hints"_s).toStringList().join(QString()), u"<b> ab Takt 9"_s);
        // The very first thing of a plan, and closed again: only the mark says that it is text
        const QString loud = u"<b>forte</b> ab Takt 9"_s;
        const QVariantMap alone = m_data->blocksAsTasks(m_data->tasksAsBlocks({ QVariantMap { { u"title"_s, QString() }, { u"hints"_s, QStringList { loud } } } })).value(0).toMap();
        QCOMPARE(alone.value(u"title"_s).toString() + alone.value(u"hints"_s).toStringList().join(QString()), loud);
        // Written like that by an earlier Qupil, without the mark (review round 2 of PR #33)
        for (const QString &line : { u"<b> ab Takt 9"_s, u"<p> am Ende"_s, u"<b>forte</b>"_s, u"<i>"_s }) {
            const QString old = u"**Etüde**\n"_s + line;
            QCOMPARE(m_data->blocksAsTasks(old).value(0).toMap().value(u"hints"_s).toStringList(), QStringList { line });
            QCOMPARE(NoteFormat::toPlainText(m_data->blocks(u"Etüde\n"_s + line).value(1).toMap().value(u"text"_s).toString()), line);
            const QString kept = m_data->savePlan(m_membership, {}, u"2026-12-01"_s, u"Etüde\n"_s + line, false, {});
            const QString note = m_data->planToNote(kept, m_data->blocks(u"Etüde\n"_s + line).value(1).toMap().value(u"text"_s).toString(), {}, false,
                                                    m_store->get(u"plan"_s, kept).value(u"content"_s).toString());
            QCOMPARE(NoteFormat::toPlainText(m_store->get(u"note"_s, note).value(u"content"_s).toString()), line);
        }
        // Private parts in such a point stay private (test mode only)
        NoteFormat::setPrivateRanges(true);
        const auto off = qScopeGuard([] { NoteFormat::setPrivateRanges(false); });
        for (const QString &text : { u"<f> Takt 8 %%Mutter anrufen%%"_s, u"\\<b> Takt 8 %%Mutter anrufen%%"_s }) {
            QVERIFY(NoteFormat::hasPrivate(text));
            for (const QVariant &v : m_data->blocksAsTasks(u"Etüde\n\n"_s + text))
                QVERIFY(!v.toMap().value(u"title"_s).toString().contains(u"Mutter"_s) && !v.toMap().value(u"hints"_s).toStringList().join(u' ').contains(u"Mutter"_s));
        }
    }

    void theOrderOfTasksIsAChangeOnlyWhenItWasChanged()
    {
        const QString day = u"2026-11-17"_s;
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"A"_s), task(u"B"_s), task(u"C"_s) }, false));
        const QVariantList loaded = m_data->tasksOn(m_membership, day);
        const auto id = [&loaded](int i) { return loaded.at(i).toMap().value(u"id"_s).toString(); };
        const auto titles = [&] {
            QStringList out;
            for (const QVariant &v : m_data->tasksOn(m_membership, day))
                out << v.toMap().value(u"title"_s).toString();
            return out.join(u' ');
        };
        // The tablet puts C first; here a hint is written, B taken out and a task added
        QVERIFY(m_store->update(u"task"_s, id(2), { { u"position"_s, 0 } }) && m_store->update(u"task"_s, id(0), { { u"position"_s, 1 } })
                && m_store->update(u"task"_s, id(1), { { u"position"_s, 2 } }));
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"A"_s, { u"langsam"_s }, 0, id(0)), task(u"C"_s, {}, 0, id(2)), task(u"D"_s) }, false, loaded));
        QCOMPARE(titles(), u"C A D"_s);
        // One of an earlier lesson, done now, does not come along: it says nothing about the order
        {
            QVariantList withEarlier { task(u"Früher"_s, {}, 0, u"earlier"_s) };
            QVariantMap earlier = withEarlier.first().toMap();
            earlier.insert(u"date"_s, u"2026-11-10"_s);
            withEarlier = QVariantList { earlier } + m_data->tasksOn(m_membership, day);
            const QString a = withEarlier.at(2).toMap().value(u"id"_s).toString(), c = withEarlier.at(1).toMap().value(u"id"_s).toString(),
                          last = withEarlier.at(3).toMap().value(u"id"_s).toString();
            const QVariantList list { task(u"C"_s, {}, 0, c), task(u"A"_s, { u"langsam"_s }, 0, a), task(u"D"_s, {}, 0, last) };
            QVERIFY(m_store->update(u"task"_s, a, { { u"position"_s, 0 } }) && m_store->update(u"task"_s, c, { { u"position"_s, 1 } }));
            QVERIFY(m_data->saveTasks(m_membership, day, list, false, withEarlier));
            QCOMPARE(titles(), u"A C D"_s);
            QVERIFY(m_store->update(u"task"_s, a, { { u"position"_s, 1 } }) && m_store->update(u"task"_s, c, { { u"position"_s, 0 } }));
        }
        // Moved in the window: that is a change
        const QVariantList now = m_data->tasksOn(m_membership, day);
        QVERIFY(m_data->saveTasks(m_membership, day, { task(u"D"_s, {}, 0, now.at(2).toMap().value(u"id"_s).toString()), task(u"C"_s, {}, 0, id(2)),
                                                       task(u"A"_s, { u"langsam"_s }, 0, id(0)) }, false, now));
        QCOMPARE(titles(), u"D C A"_s);
        // A new one before the others as well
        const QVariantList then = m_data->tasksOn(m_membership, day);
        QVariantList list { task(u"E"_s) };
        for (const QVariant &v : then)
            list << task(v.toMap().value(u"title"_s).toString(), v.toMap().value(u"hints"_s).toStringList(), 0, v.toMap().value(u"id"_s).toString());
        QVERIFY(m_data->saveTasks(m_membership, day, list, false, then));
        QCOMPARE(titles(), u"E D C A"_s);
    }

    void aTimeChangedHereAndElsewhereIsNotMixed()
    {
        // The tablet moved the lesson from 14:00 to 16:00, here it is made longer in a form that still
        // shows 14:00: 16:00 to 15:00 is no lesson, and 13:00 to 15:00 none anybody wanted (review round 2 of PR #33)
        const QVariantMap loaded { { u"kind"_s, 2 }, { u"auto_name"_s, 0 }, { u"name"_s, u"Ensemble"_s }, { u"irregular"_s, false }, { u"weekday"_s, 1 },
                                   { u"start_time"_s, u"14:00"_s }, { u"end_time"_s, u"14:45"_s }, { u"location"_s, u"Raum 1"_s } };
        struct Case { QVariantMap theirs, ours; bool refused; };
        for (const Case &c : { Case { { { u"start_time"_s, u"16:00"_s }, { u"end_time"_s, u"16:45"_s } }, { { u"end_time"_s, u"15:00"_s } }, true },
                               Case { { { u"start_time"_s, u"13:00"_s }, { u"end_time"_s, u"13:45"_s } }, { { u"end_time"_s, u"15:00"_s } }, true },
                               Case { { { u"weekday"_s, 3 } }, { { u"start_time"_s, u"13:45"_s } }, true },
                               Case { { { u"irregular"_s, 1 }, { u"start_time"_s, QString() }, { u"end_time"_s, QString() } }, { { u"end_time"_s, u"15:00"_s } }, true },
                               Case { { { u"end_time"_s, u"15:00"_s } }, { { u"end_time"_s, u"15:00"_s } }, false },   // the same on both
                               Case { { { u"start_time"_s, u"16:00"_s }, { u"end_time"_s, u"16:45"_s } }, { { u"location"_s, u"Raum 2"_s } }, false },
                               Case { { { u"location"_s, u"Raum 3"_s } }, { { u"end_time"_s, u"15:00"_s } }, false } }) {
            QVariantMap record = loaded;
            record.insert(u"irregular"_s, 0);
            record.insert(u"active"_s, 1);
            const QString id = m_store->create(u"lesson"_s, record);
            QVERIFY(m_store->update(u"lesson"_s, id, c.theirs));
            const QVariantMap before = m_store->get(u"lesson"_s, id);
            QVariantMap fields = loaded;
            for (auto it = c.ours.cbegin(); it != c.ours.cend(); ++it)
                fields.insert(it.key(), it.value());
            const QString result = m_data->saveLesson(id, fields, {}, loaded, {});
            QCOMPARE(!result.isEmpty(), c.refused);
            const QVariantMap now = m_store->get(u"lesson"_s, id);
            if (c.refused) {
                QCOMPARE(now, before);   // nothing of the form is written
                continue;
            }
            for (const QVariantMap &changed : { c.theirs, c.ours })
                for (auto it = changed.cbegin(); it != changed.cend(); ++it)
                    QCOMPARE(now.value(it.key()).toString(), it.value().toString());
        }
    }

    void aFormShowsWhatWasChangedElsewhere_data()
    {
        QTest::addColumn<QString>("entity");
        QTest::addColumn<QVariantMap>("loaded");
        QTest::addColumn<QVariantMap>("theirs");
        QTest::addColumn<QVariantMap>("ours");
        QTest::addColumn<QStringList>("now");       // refused: what the form is told
        const QVariantMap event { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, u"2026-06-13"_s }, { u"time"_s, u"18:00"_s }, { u"location"_s, u"Aula"_s } };
        const QVariantMap activity { { u"description"_s, u"Orchester"_s }, { u"continuous"_s, 1 }, { u"weekday"_s, 1 }, { u"time"_s, u"17:00"_s }, { u"end_date"_s, QString() } };
        const QVariantMap reminder { { u"text"_s, u"Noten"_s }, { u"mode"_s, 2 }, { u"student_id"_s, u"anna"_s }, { u"lesson_id"_s, QString() }, { u"sound"_s, 0 } };
        QTest::newRow("event: day there, hour here") << u"event"_s << event << QVariantMap { { u"date"_s, u"2026-06-20"_s } } << QVariantMap { { u"time"_s, u"17:00"_s } }
                                                     << QStringList { u"date"_s, u"time"_s };
        QTest::newRow("event: day there, place here") << u"event"_s << event << QVariantMap { { u"date"_s, u"2026-06-20"_s } } << QVariantMap { { u"location"_s, u"Saal"_s } } << QStringList();
        QTest::newRow("event: place there, hour here") << u"event"_s << event << QVariantMap { { u"location"_s, u"Saal"_s } } << QVariantMap { { u"time"_s, u"17:00"_s } } << QStringList();
        QTest::newRow("event: the same on both") << u"event"_s << event << QVariantMap { { u"time"_s, u"17:00"_s } } << QVariantMap { { u"time"_s, u"17:00"_s } } << QStringList();
        QTest::newRow("activity: day there, hour here") << u"activity"_s << activity << QVariantMap { { u"weekday"_s, 4 } } << QVariantMap { { u"time"_s, u"19:00"_s } }
                                                        << QStringList { u"weekday"_s, u"time"_s };
        QTest::newRow("activity: ended there, hour here") << u"activity"_s << activity << QVariantMap { { u"end_date"_s, u"2026-12-20"_s } } << QVariantMap { { u"time"_s, u"19:00"_s } } << QStringList();
        QTest::newRow("reminder: a lesson's there, Ben's here") << u"reminder"_s << reminder << QVariantMap { { u"mode"_s, 3 }, { u"student_id"_s, QString() }, { u"lesson_id"_s, u"ensemble"_s } }
                                                               << QVariantMap { { u"student_id"_s, u"ben"_s } } << QStringList { u"mode"_s, u"student_id"_s, u"lesson_id"_s };
        QTest::newRow("reminder: a lesson's there, the text here") << u"reminder"_s << reminder << QVariantMap { { u"mode"_s, 3 }, { u"student_id"_s, QString() }, { u"lesson_id"_s, u"ensemble"_s } }
                                                                  << QVariantMap { { u"text"_s, u"Saiten"_s }, { u"sound"_s, 1 } } << QStringList();
    }
    void aFormShowsWhatWasChangedElsewhere()
    {
        // One window stays open over a sync: a mix of both is what nobody saw (review round 3 of PR #33)
        QFETCH(QString, entity);
        QFETCH(QVariantMap, loaded);
        QFETCH(QVariantMap, theirs);
        QFETCH(QVariantMap, ours);
        QFETCH(QStringList, now);
        const QString id = m_store->create(entity, loaded);
        QVERIFY(m_store->update(entity, id, theirs));
        const QVariantMap before = m_store->get(entity, id);
        QVariantMap fields = loaded, shown = loaded;
        for (auto it = ours.cbegin(); it != ours.cend(); ++it)
            fields.insert(it.key(), it.value());
        QVariantMap answer = m_data->saveForm(entity, id, loaded, fields);
        QCOMPARE(answer.value(u"error"_s).toString().isEmpty(), now.isEmpty());
        if (!now.isEmpty()) {
            QCOMPARE(m_store->get(entity, id), before);   // nothing of the form is written
            const QVariantMap told = answer.value(u"now"_s).toMap();
            QCOMPARE(told.size(), now.size());
            for (const QString &f : now) {
                QCOMPARE(told.value(f).toString(), before.value(f).toString());
                fields.insert(f, told.value(f));
                shown.insert(f, told.value(f));
            }
            // Looked at, changed and saved again
            ours = entity == u"reminder"_s ? QVariantMap { { u"mode"_s, 2 }, { u"student_id"_s, u"ben"_s }, { u"lesson_id"_s, QString() } } : ours;
            for (auto it = ours.cbegin(); it != ours.cend(); ++it)
                fields.insert(it.key(), it.value());
            QCOMPARE(m_data->saveForm(entity, id, shown, fields).value(u"error"_s).toString(), QString());
            for (auto it = ours.cbegin(); it != ours.cend(); ++it)
                theirs.insert(it.key(), it.value());
        }
        for (const QVariantMap &changed : { theirs, ours })
            for (auto it = changed.cbegin(); it != changed.cend(); ++it)
                QCOMPARE(m_store->get(entity, id).value(it.key()).toString(), it.value().toString());
        // It cannot be written: said in the user's words, not in those of the database (review round 4 of PR #33)
        QSqlQuery q(m_store->database()->connection());
        QVERIFY(q.exec(u"CREATE TRIGGER full BEFORE UPDATE ON %1 BEGIN SELECT RAISE(ABORT, 'disk full'); END"_s.arg(entity)));
        QVariantMap more = fields;
        more.insert(entity == u"event"_s ? u"location"_s : entity == u"activity"_s ? u"description"_s : u"text"_s, u"Neu"_s);
        QCOMPARE(m_data->saveForm(entity, id, fields, more).value(u"error"_s).toString(), qtTrId("booklet.error.save"));
        QVERIFY(q.exec(u"DROP TRIGGER full"_s));
        QCOMPARE(m_data->saveForm(entity, id, fields, more).value(u"error"_s).toString(), QString());
        // Deleted elsewhere meanwhile: said, and what was typed stays in the window
        QVERIFY(m_store->remove(entity, id));
        QVERIFY(!m_data->saveForm(entity, id, loaded, fields).value(u"error"_s).toString().isEmpty());
    }

    void aCopyOnAnotherDayGoesToTheSameLesson()
    {
        // Two copies of a group's plan, one moved to another day by itself: put off for all, both go to the
        // lesson that was meant (review round 4 of PR #33)
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Clock::pretend(QDate(2026, 11, 10), QTime(12, 0));   // both days are still to come
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s } });
        QStringList members;
        for (const QString &s : { m_student, m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } }) })
            members << m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, s }, { u"start_date"_s, u"2025-09-01"_s } });
        const QString first = m_data->savePlan(members.first(), {}, u"2026-11-17"_s, u"Duo"_s, true, {});
        const QString second = m_store->select(u"plan"_s, u"membership_id = ?"_s, { members.last() }).value(0).value(u"id"_s).toString();
        QVERIFY(m_store->update(u"plan"_s, second, { { u"date"_s, u"2026-12-08"_s } }));
        const QString target = m_data->nextLessonDate(members.first(), u"2026-11-17"_s);
        const QString there = m_store->create(u"plan"_s, { { u"membership_id"_s, members.last() }, { u"date"_s, target }, { u"content"_s, u"Bogen"_s } });
        QCOMPARE(m_data->postponePlan(first, true), target);
        QCOMPARE(m_store->get(u"plan"_s, there).value(u"content"_s).toString(), u"Bogen\nDuo"_s);
        QCOMPARE(m_store->select(u"plan"_s, u"membership_id = ?"_s, { members.last() }).size(), 1);
    }

    void anInstrumentRentedAnewIsRented()
    {
        // Given back on the tablet while the form here shows it as rented and gets another description:
        // rented, or nothing would show it. And neither text takes the other along (fresh check of 30.12.2026)
        const QVariantMap loaded { { u"rental"_s, 1 }, { u"rental_desc"_s, u"Geige 3/4"_s }, { u"rental_since"_s, u"2025-09-01"_s }, { u"notes"_s, QString() } };
        QVERIFY(m_store->update(u"student"_s, m_student, loaded));
        QVERIFY(m_store->update(u"student"_s, m_student, { { u"rental"_s, 0 }, { u"rental_since"_s, u"2026-10-01"_s } }));
        QVariantMap fields = loaded;
        fields.insert(u"notes"_s, u"Probe"_s);
        QCOMPARE(m_data->saveForm(u"student"_s, m_student, loaded, fields).value(u"error"_s).toString(), QString());
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"rental"_s).toInt(), 0);
        fields.insert(u"rental_desc"_s, u"Geige 4/4"_s);
        QCOMPARE(m_data->saveForm(u"student"_s, m_student, loaded, fields).value(u"error"_s).toString(), QString());
        const QVariantMap s = m_store->get(u"student"_s, m_student);
        QCOMPARE(s.value(u"rental"_s).toInt(), 1);
        QCOMPARE(s.value(u"rental_desc"_s).toString(), u"Geige 4/4"_s);
        QCOMPARE(s.value(u"rental_since"_s).toString(), u"2026-10-01"_s);
    }

    void aGroupsPieceIsInEveryBooklet()
    {
        // The programme names one copy of a group's piece: both play, both read of it (fresh check of 30.12.2026)
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 }, { u"irregular"_s, 1 } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        QStringList members;
        for (const QString &s : { m_student, ben })
            members << m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, s }, { u"start_date"_s, u"2025-09-01"_s } });
        const QString duo = m_data->addPiece(members.first(), { { u"title"_s, u"Duo"_s } }, true);
        const QString solo = m_data->addPiece(members.first(), { { u"title"_s, u"Solo"_s } }, false);
        const QString event = m_store->create(u"event"_s, { { u"title"_s, u"Vorspiel"_s }, { u"date"_s, Clock::today().addDays(20).toString(Qt::ISODate) } });
        QVERIFY(m_data->addToProgramme(event, { duo, solo }));
        for (const QString &s : { m_student, ben })
            QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, s }, { u"created"_s, u"2026-01-01"_s } }).isEmpty());
        const auto played = [&](const QString &student) {
            QStringList out;
            for (const QJsonValue &e : m_data->bookletContent(student).value(u"events"_s).toArray())
                out << e.toObject().value(u"contribution"_s).toString();
            return out;
        };
        QCOMPARE(played(m_student), QStringList({ u"Duo"_s, u"Solo"_s }));
        QCOMPARE(played(ben), QStringList { u"Duo"_s });
        // Written at one copy for one of them: the other does not read it (S4)
        QVERIFY(m_data->updatePiece(duo, { { u"title"_s, u"Duo, nur leere Saiten"_s } }, false));
        QCOMPARE(played(m_student).first(), u"Duo, nur leere Saiten"_s);
        QCOMPARE(played(ben), QStringList { u"Duo"_s });
        // In two lessons: the event is there once
        QVERIFY(!m_store->create(u"piece"_s, { { u"membership_id"_s, m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, ben }, { u"start_date"_s, u"2025-10-01"_s } }) },
                                               { u"group_key"_s, m_store->get(u"piece"_s, duo).value(u"group_key"_s) }, { u"title"_s, u"Duo"_s }, { u"state"_s, 1 } }).isEmpty());
        QCOMPARE(played(ben), QStringList { u"Duo"_s });
    }

    void timesTheLessonFormProposesAreNoChange()
    {
        // A lesson without a time: the form proposes 14:00. The tablet makes it a regular one at
        // 9:00, here only the room is changed (review round 1 of PR #33)
        const QVariantMap loaded { { u"kind"_s, 2 }, { u"auto_name"_s, 0 }, { u"name"_s, u"Ensemble"_s }, { u"irregular"_s, true }, { u"weekday"_s, 1 },
                                   { u"start_time"_s, u"14:00"_s }, { u"end_time"_s, u"14:45"_s }, { u"location"_s, u"Raum 1"_s } };
        const auto lesson = [&] {
            return m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"name"_s, u"Ensemble"_s }, { u"irregular"_s, 1 }, { u"weekday"_s, 1 },
                                                  { u"location"_s, u"Raum 1"_s }, { u"active"_s, 1 } });
        };
        const QString id = lesson();
        QVERIFY(m_store->update(u"lesson"_s, id, { { u"irregular"_s, 0 }, { u"start_time"_s, u"09:00"_s }, { u"end_time"_s, u"09:45"_s } }));
        QVariantMap fields = loaded;
        fields.insert(u"location"_s, u"Raum 2"_s);
        QCOMPARE(m_data->saveLesson(id, fields, {}, loaded, {}), QString());
        QVariantMap now = m_store->get(u"lesson"_s, id);
        QCOMPARE(now.value(u"start_time"_s).toString(), u"09:00"_s);
        QCOMPARE(now.value(u"end_time"_s).toString(), u"09:45"_s);
        QCOMPARE(now.value(u"location"_s).toString(), u"Raum 2"_s);
        // Made regular in the form with the proposed times: they count, an empty one would be no time
        const QString own = lesson();
        fields = loaded;
        fields.insert(u"irregular"_s, false);
        QCOMPARE(m_data->saveLesson(own, fields, {}, loaded, {}), QString());
        now = m_store->get(u"lesson"_s, own);
        QCOMPARE(now.value(u"start_time"_s).toString(), u"14:00"_s);
        QCOMPARE(now.value(u"end_time"_s).toString(), u"14:45"_s);
        // An own name left empty by Qupil 1.x: the form shows the made-up one, that is saved
        QVERIFY(m_store->update(u"lesson"_s, own, { { u"name"_s, QString() }, { u"auto_name"_s, 0 } }));
        QVariantMap automatic = loaded;
        automatic.insert(u"auto_name"_s, 1);
        automatic.insert(u"name"_s, QString());
        fields = automatic;
        fields.insert(u"location"_s, u"Raum 3"_s);
        QCOMPARE(m_data->saveLesson(own, fields, {}, automatic, {}), QString());
        QVERIFY(!m_store->get(u"lesson"_s, own).value(u"name"_s).toString().isEmpty());
    }

    void theLessonFormTouchesOnlyWhatItsUserChanged()
    {
        // The lesson form is open; from the tablet come another room and a new student. Saved with
        // another time: room and student stay, and the made-up name fits all of it
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"16:00"_s },
                                                             { u"end_time"_s, u"16:45"_s }, { u"location"_s, u"Raum 1"_s }, { u"auto_name"_s, 1 }, { u"active"_s, 1 } });
        const QString nora = addStudent(u"Nora"_s), ole = addStudent(u"Ole"_s), pia = addStudent(u"Pia"_s);
        join(group, nora);
        const QString oles = join(group, ole);
        const QVariantMap loaded { { u"kind"_s, 2 }, { u"auto_name"_s, 1 }, { u"name"_s, QString() }, { u"irregular"_s, false }, { u"weekday"_s, 1 },
                                   { u"start_time"_s, u"16:00"_s }, { u"end_time"_s, u"16:45"_s }, { u"location"_s, u"Raum 1"_s } };
        QVERIFY(m_store->update(u"lesson"_s, group, { { u"location"_s, u"Raum 2"_s } }));
        const QString pias = join(group, pia);
        QVariantMap fields = loaded;
        fields.insert(u"end_time"_s, u"17:00"_s);
        QCOMPARE(m_data->saveLesson(group, fields, { nora }, loaded, { nora, ole }), QString());   // Ole was taken out
        const QVariantMap now = m_store->get(u"lesson"_s, group);
        QCOMPARE(now.value(u"location"_s).toString(), u"Raum 2"_s);
        QCOMPARE(now.value(u"end_time"_s).toString(), u"17:00"_s);
        QCOMPARE(now.value(u"start_time"_s).toString(), u"16:00"_s);
        QCOMPARE(now.value(u"name"_s).toString(), m_data->autoLessonName(2, false, u"16:00"_s, u"17:00"_s, u"Raum 2"_s, { nora, pia }));
        const QVariantMap left = m_store->get(u"membership"_s, oles), stays = m_store->get(u"membership"_s, pias);
        QVERIFY(left.value(u"deleted"_s).toInt() == 1 || !left.value(u"end_date"_s).toString().isEmpty());
        QVERIFY(stays.value(u"deleted"_s).toInt() == 0 && stays.value(u"end_date"_s).toString().isEmpty());
    }

    void aDeletedPlanIsNotPostponed()
    {
        const QString plan = m_store->create(u"plan"_s, { { u"membership_id"_s, m_membership }, { u"date"_s, u"2026-11-17"_s }, { u"content"_s, u"Vibrato"_s } });
        QVERIFY(m_store->remove(u"plan"_s, plan));
        QCOMPARE(m_data->postponePlan(plan, false), QString());
    }

    void openTasksMoveOn()
    {
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-10"_s, { task(u"Tonleiter"_s), task(u"Noten besorgen"_s, {}, 1) }, false));
        const QVariantList before = m_data->tasksOn(m_membership, u"2026-11-10"_s);
        const QString scale = before.at(0).toMap().value(u"id"_s).toString();
        const QString music = before.at(1).toMap().value(u"id"_s).toString();
        QVERIFY(m_data->closeTask(music, true));

        // The next lesson: only the open one is offered
        const QVariantList open = m_data->openTasksBefore(m_membership, u"2026-11-17"_s);
        QCOMPARE(open.size(), 1);
        QCOMPARE(open.at(0).toMap().value(u"id"_s).toString(), scale);

        // Kept in the next lesson: it moves there and remembers where it came from
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-17"_s, { task(u"Tonleiter"_s, {}, 0, scale), task(u"Etüde"_s) }, false));
        QCOMPARE(m_data->tasksOn(m_membership, u"2026-11-10"_s).size(), 1);   // the closed one stays
        const QVariantMap moved = m_data->tasksOn(m_membership, u"2026-11-17"_s).value(0).toMap();
        QCOMPARE(moved.value(u"id"_s).toString(), scale);
        QCOMPARE(moved.value(u"since"_s).toString(), u"2026-11-10"_s);
        // Moved once more: still the first lesson
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-24"_s, { task(u"Tonleiter"_s, {}, 0, scale) }, false));
        QCOMPARE(m_data->tasksOn(m_membership, u"2026-11-24"_s).value(0).toMap().value(u"since"_s).toString(), u"2026-11-10"_s);
        QCOMPARE(m_data->openTasksBefore(m_membership, u"2026-12-01"_s).size(), 2);   // Etüde and Tonleiter

        // Closed in the editor
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-24"_s,
                                  { QVariantMap { { u"id"_s, scale }, { u"title"_s, u"Tonleiter"_s }, { u"closed"_s, true } } }, false));
        QVERIFY(!m_data->tasksOn(m_membership, u"2026-11-24"_s).value(0).toMap().value(u"closed"_s).toString().isEmpty());
        QVERIFY(m_data->closeTask(scale, false));
        QVERIFY(m_data->tasksOn(m_membership, u"2026-11-24"_s).value(0).toMap().value(u"closed"_s).toString().isEmpty());
    }

    void groupCopies()
    {
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 3 }, { u"start_time"_s, u"16:00"_s } });
        const QString a = join(group, addStudent(u"Ben"_s));
        const QString b = join(group, addStudent(u"Cleo"_s));
        QVERIFY(m_data->saveTasks(a, u"2026-11-19"_s, { task(u"Kanon"_s, { u"Einsatz zählen"_s }) }, true));
        const QVariantMap ta = m_data->tasksOn(a, u"2026-11-19"_s).value(0).toMap();
        const QVariantMap tb = m_data->tasksOn(b, u"2026-11-19"_s).value(0).toMap();
        QVERIFY(ta.value(u"id"_s) != tb.value(u"id"_s));   // each their own (own feedback)
        QCOMPARE(ta.value(u"shared"_s).toInt(), 2);
        // Changed for all
        QVERIFY(m_data->saveTasks(a, u"2026-11-19"_s, { task(u"Kanon in D"_s, {}, 0, ta.value(u"id"_s).toString()) }, true));
        QCOMPARE(m_data->tasksOn(b, u"2026-11-19"_s).value(0).toMap().value(u"title"_s).toString(), u"Kanon in D"_s);
        // Deleted for one only
        QVERIFY(m_data->deleteTask(tb.value(u"id"_s).toString(), false));
        QCOMPARE(m_data->tasksOn(b, u"2026-11-19"_s).size(), 0);
        QCOMPARE(m_data->tasksOn(a, u"2026-11-19"_s).size(), 1);
    }

    void feedback()
    {
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-17"_s, { task(u"Tonleiter"_s) }, false));
        const QString id = m_data->tasksOn(m_membership, u"2026-11-17"_s).value(0).toMap().value(u"id"_s).toString();
        const QString other = addStudent(u"Ole"_s);
        const QString otherMembership = join(m_lesson, other);
        QVERIFY(m_data->saveTasks(otherMembership, u"2026-11-17"_s, { task(u"Fremd"_s) }, false));
        const QString foreign = m_data->tasksOn(otherMembership, u"2026-11-17"_s).value(0).toMap().value(u"id"_s).toString();

        // Not coupled: nothing taken
        QVERIFY(!m_data->applyFeedback(m_student, { { id, QVariantMap { { u"practiced"_s, 3 } } } }, {}));
        QVERIFY(m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s } }) != QString());
        QVERIFY(m_data->isCoupled(m_student));

        const QVariantMap answer { { u"practiced"_s, 3 }, { u"works"_s, 2 }, { u"done"_s, false }, { u"at"_s, 2000.0 } };
        QVERIFY(m_data->applyFeedback(m_student, { { id, answer }, { foreign, answer } },
                                      { QVariantMap { { u"id"_s, u"q1"_s }, { u"text"_s, u"Wie schnell?"_s } } }));
        QCOMPARE(m_data->tasksOn(m_membership, u"2026-11-17"_s).value(0).toMap().value(u"feedback"_s).toMap().value(u"practiced"_s).toInt(), 3);
        // Another student's task is not touched through this coupling
        QVERIFY(m_data->tasksOn(otherMembership, u"2026-11-17"_s).value(0).toMap().value(u"feedback"_s).toMap().isEmpty());
        QVERIFY(m_data->coupling(m_student).value(u"questions"_s).toString().contains(u"Wie schnell?"_s));
        // An older answer does not win
        QVERIFY(!m_data->applyFeedback(m_student, { { id, QVariantMap { { u"practiced"_s, 1 }, { u"at"_s, 1000.0 } } } },
                                       QJsonDocument::fromJson(m_data->coupling(m_student).value(u"questions"_s).toString().toUtf8()).toVariant().toList()));
        QCOMPARE(m_data->tasksOn(m_membership, u"2026-11-17"_s).value(0).toMap().value(u"feedback"_s).toMap().value(u"practiced"_s).toInt(), 3);

        // A part another device had said earlier is found later: the same newest time, more in it
        // (review round 2 of phase 4); the same once more is nothing new
        QVariantMap more = answer;
        more.insert(u"done"_s, true);
        QVERIFY(m_data->applyFeedback(m_student, { { id, more } }, {}));
        QVERIFY(m_data->tasksOn(m_membership, u"2026-11-17"_s).value(0).toMap().value(u"feedback"_s).toMap().value(u"done"_s).toBool());
        QVERIFY(!m_data->applyFeedback(m_student, { { id, more } }, {}));
        // How old each part is, noted for the first time: stored, no news, and not for the student
        more.insert(u"partTimes"_s, QVariantMap { { u"works"_s, 1500.0 }, { u"done"_s, 2000.0 } });
        QVERIFY(!m_data->applyFeedback(m_student, { { id, more } }, {}));
        const QVariantMap noted = m_data->tasksOn(m_membership, u"2026-11-17"_s).value(0).toMap().value(u"feedback"_s).toMap();
        QCOMPARE(noted.value(u"partTimes"_s).toMap().value(u"works"_s).toDouble(), 1500.0);
        const QJsonObject sentBack = m_data->bookletContent(m_student).value(u"feedback"_s).toObject().value(id).toObject();
        QCOMPARE(sentBack.value(u"works"_s).toInt(), 2);
        QVERIFY(!sentBack.contains(u"partTimes"_s));
        QCOMPARE(sentBack.size(), 4);   // the answer as always: an app of before copies it into its next one
        // Beside it, for the app of now (review round 5)
        const QJsonObject ages = m_data->bookletContent(m_student).value(u"feedbackTimes"_s).toObject().value(id).toObject();
        QCOMPARE(ages.value(u"works"_s).toDouble(), 1500.0);

        // An answer for a task another device of the teacher just made: not stored yet, its file has
        // to stay. For one that was removed, of another student, or of long ago nothing waits
        const auto keeps = [this](const QString &task, double at) {
            bool kept = false;
            m_data->applyFeedback(m_student, { { task, QVariantMap { { u"practiced"_s, 1 }, { u"at"_s, at } } } },
                                  QJsonDocument::fromJson(m_data->coupling(m_student).value(u"questions"_s).toString().toUtf8()).toVariant().toList(), &kept);
            return kept;
        };
        const double now = double(Qupil::Clock::now().toMSecsSinceEpoch());
        QVERIFY(!keeps(u"0199a0b1-c2d3-7e4f-8a5b-6c7d8e9f0a1b"_s, now));
        QVERIFY(keeps(u"0199a0b1-c2d3-7e4f-8a5b-6c7d8e9f0a1b"_s, now - 121.0 * 24 * 3600 * 1000));
        QVERIFY(keeps(foreign, now));
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-16"_s, { task(u"Weg"_s) }, false));
        const QString removed = m_data->tasksOn(m_membership, u"2026-11-16"_s).value(0).toMap().value(u"id"_s).toString();
        QVERIFY(!removed.isEmpty() && m_data->deleteTask(removed, false));
        QVERIFY(keeps(removed, now));
        // A task that is not all here yet: a change of it came first, or its lesson is missing. It does
        // not say that it is another student's (review round 9)
        const QString half = m_store->create(u"task"_s, { { u"title"_s, u"Halb"_s } });
        QVERIFY(!keeps(half, now));
        QVERIFY(m_store->update(u"task"_s, half, { { u"membership_id"_s, u"not here yet"_s } }));
        QVERIFY(!keeps(half, now));
        QVERIFY(m_store->remove(u"task"_s, half));
        QVERIFY(keeps(half, now));
        // Answers of the new book, which this data cannot store (schema 8): not taken in, so their
        // files stay for the device that can. With none there, nothing is held up
        bool kept = true;
        const QVariantList later { QVariantMap { { u"task"_s, id }, { u"round"_s, u"r1"_s }, { u"works"_s, 2 }, { u"at"_s, now } } };
        QVERIFY(!m_data->applyAnswers(m_student, later, {}, &kept));
        QVERIFY(!kept);
        QVERIFY(!m_data->applyAnswers(m_student, {}, {}, &kept));
        QVERIFY(kept);

        // For the pop-up at the start of the lesson
        const QString summary = m_data->bookletSummary(m_student);
        QVERIFY(summary.contains(u"Tonleiter"_s));
        QVERIFY(!summary.contains(u"Fremd"_s));
        // Ended: no longer coupled
        QVERIFY(m_store->update(u"coupling"_s, m_data->coupling(m_student).value(u"id"_s).toString(), { { u"ended"_s, u"2026-11-20"_s } }));
        QVERIFY(!m_data->isCoupled(m_student));
    }

    void deleteNeedsEndedCoupling()
    {
        // S1/D-33: a coupled student is not deleted while the link to the booklet is active;
        // nothing of the student is touched by the refused attempt
        QVERIFY(m_data->saveTasks(m_membership, u"2026-11-17"_s, { task(u"Tonleiter"_s) }, false));
        const QString coupling = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s },
                                                                  { u"share_id"_s, u"17"_s } });
        QVERIFY(!coupling.isEmpty());
        QVERIFY(!m_data->deleteStudent(m_student));
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"membership"_s, m_membership).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_data->tasks(m_membership).size(), 1);
        // Ended without the Nextcloud: the share may still be there, so still not deleted
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"ended"_s, u"2026-12-16"_s } }));
        QVERIFY(!m_data->isCoupled(m_student));
        QVERIFY(m_data->linkMayRemain(m_student));
        QVERIFY(!m_data->deleteStudent(m_student));
        QCOMPARE(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt(), 0);
        // Once the share is confirmed gone (its id cleared), deleting works
        QVERIFY(m_store->update(u"coupling"_s, coupling, { { u"share_id"_s, QString() } }));
        QVERIFY(!m_data->linkMayRemain(m_student));
        QVERIFY(m_data->deleteStudent(m_student));
        QVERIFY(m_store->get(u"student"_s, m_student).value(u"deleted"_s).toInt() != 0);
    }

    void allOpenLinksAreEndedTogether()
    {
        // A student coupled again after an ending without the Nextcloud has two links that may
        // work: both are ended in one attempt, so deleting does not fail on the older one
        const QString older = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-10-01"_s },
                                                               { u"share_id"_s, u"11"_s }, { u"ended"_s, u"2026-10-20"_s } });
        const QString active = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s },
                                                                { u"share_id"_s, u"12"_s } });
        const QString confirmed = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-09-01"_s },
                                                                   { u"ended"_s, u"2026-09-10"_s } });
        QStringList ids;
        for (const QVariant &v : m_data->openLinks(m_student))
            ids << v.toMap().value(u"id"_s).toString();
        QCOMPARE(ids, (QStringList { active, older }));   // newest first; the confirmed one is done
        QVERIFY(!confirmed.isEmpty());
    }

    void sameNextcloud()
    {
        // A share is removed only on the Nextcloud it was made on (a "not found" elsewhere
        // must not count as removed)
        using Qupil::NextcloudShares;
        const QUrl account(u"https://cloud.example.org/nextcloud"_s);
        QVERIFY(NextcloudShares::sameServer(u"https://cloud.example.org/nextcloud"_s, account));
        QVERIFY(NextcloudShares::sameServer(u"https://Cloud.Example.org/nextcloud/"_s, account));
        QVERIFY(NextcloudShares::sameServer(u"https://cloud.example.org:443/nextcloud"_s, account));
        QVERIFY(!NextcloudShares::sameServer(u"https://other.example.org/nextcloud"_s, account));
        QVERIFY(!NextcloudShares::sameServer(u"https://cloud.example.org"_s, account));
        QVERIFY(!NextcloudShares::sameServer(u"http://cloud.example.org/nextcloud"_s, account));
        QVERIFY(!NextcloudShares::sameServer(u"https://cloud.example.org:8443/nextcloud"_s, account));
        QVERIFY(!NextcloudShares::sameServer(u"kaputt"_s, account));
    }

    void endingConfirmedByTheLinkItself()
    {
        // D-33: a student is deleted only when the link no longer works. Removing with this
        // account is tried on its own Nextcloud; whether it is gone, only the link says
        // (a "not found" on removing may mean another account or another Nextcloud)
        using State = NextcloudShares::LinkState;
        FakeNextcloud nc;
        QVERIFY(nc.isListening());
        const QString shares = u"DELETE /nc/ocs/v2.php/apps/files_sharing/api/v1/shares/"_s;
        NextcloudShares api(QUrl(nc.url(u"/nc"_s)), u"lehrer"_s, u"app-passwort"_s);

        // Removed here: the link answers "gone" (new public WebDAV 404, older one 401)
        nc.answers = { { shares + u"7"_s, 200 }, { u"PROPFIND /nc/public.php/dav/files/TOKSEVEN/"_s, 404 },
                       { u"PROPFIND /nc/public.php/webdav/"_s, 401 } };
        QCOMPARE(api.endLink(nc.url(u"/nc"_s), u"7"_s, u"TOKSEVEN"_s, u"pw"_s), State::Gone);
        QVERIFY(nc.requests.contains(shares + u"7"_s));

        // Another account on the same Nextcloud: removing says "not found", the link still
        // works, so it is not gone
        nc.requests.clear();
        nc.answers = { { shares + u"8"_s, 404 }, { u"PROPFIND /nc/public.php/dav/files/TOKEIGHT/"_s, 207 } };
        QCOMPARE(api.endLink(nc.url(u"/nc"_s), u"8"_s, u"TOKEIGHT"_s, u"pw"_s), State::Works);

        // Another Nextcloud: nothing is removed there with this account; the link still works
        nc.requests.clear();
        nc.answers = { { u"PROPFIND /other/public.php/dav/files/TOKNINE/"_s, 207 } };
        QCOMPARE(api.endLink(nc.url(u"/other"_s), u"9"_s, u"TOKNINE"_s, u"pw"_s), State::Works);
        QVERIFY(std::none_of(nc.requests.cbegin(), nc.requests.cend(), [](const QString &r) { return r.startsWith(u"DELETE"_s); }));
        // … and when it was ended there before, it counts as gone, still without removing here
        nc.answers = { { u"PROPFIND /other/public.php/dav/files/TOKNINE/"_s, 404 }, { u"PROPFIND /other/public.php/webdav/"_s, 401 } };
        QCOMPARE(api.endLink(nc.url(u"/other"_s), u"9"_s, u"TOKNINE"_s, u"pw"_s), State::Gone);

        // A Nextcloud before 29: the older public WebDAV answers
        nc.answers = { { u"PROPFIND /nc/public.php/dav/files/TOKOLD/"_s, 405 }, { u"PROPFIND /nc/public.php/webdav/"_s, 207 } };
        QCOMPARE(NextcloudShares::publicLinkState(nc.url(u"/nc"_s), u"TOKOLD"_s, u"pw"_s), State::Works);

        // Not reachable or a server error: unknown, never gone
        nc.answers = { { u"PROPFIND /nc/public.php/dav/files/TOKDOWN/"_s, 503 } };
        QCOMPARE(NextcloudShares::publicLinkState(nc.url(u"/nc"_s), u"TOKDOWN"_s, u"pw"_s), State::Unknown);
        QCOMPARE(NextcloudShares::publicLinkState(u"http://127.0.0.1:1/nc"_s, u"TOK"_s, u"pw"_s), State::Unknown);
        QCOMPARE(NextcloudShares::publicLinkState(QString(), u"TOK"_s, u"pw"_s), State::Unknown);
    }

    void endMembershipKeepsTasks()
    {
        // A membership added "by mistake" (younger than 30 days) is removed only when it has no
        // content; a practice-book task is content, so it keeps the membership (no orphan)
        const QString today = Qupil::Clock::today().toString(Qt::ISODate);
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 2 }, { u"start_time"_s, u"16:00"_s },
                                                             { u"end_time"_s, u"17:00"_s }, { u"active"_s, 1 } });
        const QString withTask = m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, addStudent(u"Ben"_s) },
                                                                    { u"start_date"_s, today } });
        const QString empty = m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, addStudent(u"Ida"_s) },
                                                                 { u"start_date"_s, today } });
        QVERIFY(m_data->saveTasks(withTask, today, { task(u"Etüde"_s) }, false));
        QVERIFY(m_data->deleteLesson(group));
        QCOMPARE(m_store->get(u"membership"_s, withTask).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"membership"_s, withTask).value(u"end_date"_s).toString(), today);
        QCOMPARE(m_data->tasks(withTask).size(), 1);
        // Without any content it still goes, as before
        QCOMPARE(m_store->get(u"membership"_s, empty).value(u"deleted"_s).toInt(), 1);
    }

    void questionsAndRead()
    {
        // What the student asks: listed with its date, unread until marked; a read mark
        // survives the next fetch of the answers (which brings the same questions again)
        QVERIFY(m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s } }) != QString());
        const double now = double(Qupil::Clock::now().toMSecsSinceEpoch());
        const double day = 24.0 * 3600 * 1000;
        const QVariantMap q1 { { u"id"_s, u"q1"_s }, { u"text"_s, u"Wie schnell?"_s }, { u"at"_s, now - 2 * day } };
        const QVariantMap q2 { { u"id"_s, u"q2"_s }, { u"text"_s, u"Welcher Fingersatz?"_s }, { u"at"_s, now - day } };
        QVERIFY(m_data->applyFeedback(m_student, {}, { q1, q2 }));
        QCOMPARE(m_data->questions(m_student).size(), 2);
        QCOMPARE(m_data->questions(m_student).value(0).toMap().value(u"text"_s).toString(), u"Welcher Fingersatz?"_s);   // newest first
        QCOMPARE(m_data->questions(m_student).value(0).toMap().value(u"date"_s).toString(),
                 QDateTime::fromMSecsSinceEpoch(qint64(now - day)).date().toString(Qt::ISODate));
        QCOMPARE(m_data->openQuestions(m_student).size(), 2);
        QCOMPARE(m_data->openQuestions(m_student).value(0).toMap().value(u"text"_s).toString(), u"Wie schnell?"_s);      // oldest first
        // The pop-up at the start of the lesson: a line per unread question (no texts loaded
        // here, so the lines are counted)
        const auto lines = [this] { return m_data->bookletSummary(m_student).split(u'\n', Qt::SkipEmptyParts).size(); };
        QCOMPARE(lines(), 2);

        QVERIFY(m_data->markQuestionsRead(m_student));
        QVERIFY(m_data->openQuestions(m_student).isEmpty());
        QCOMPARE(m_data->questions(m_student).size(), 2);
        QCOMPARE(lines(), 0);

        // The next fetch: the two again (as the student's file has them), and a new one
        const QVariantMap q3 { { u"id"_s, u"q3"_s }, { u"text"_s, u"Und das Tempo?"_s }, { u"at"_s, now } };
        QVERIFY(m_data->applyFeedback(m_student, {}, { q1, q2, q3 }));
        QCOMPARE(m_data->questions(m_student).size(), 3);
        QCOMPARE(m_data->openQuestions(m_student).size(), 1);
        QCOMPARE(m_data->openQuestions(m_student).value(0).toMap().value(u"id"_s).toString(), u"q3"_s);
        QCOMPARE(lines(), 1);
        // Coupled on another device of the teacher too: the same questions go to the newer coupling,
        // the teacher has nothing new (fresh check of phase 4, round 6)
        const QString newer = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-02"_s } });
        QVERIFY(!newer.isEmpty());
        QCOMPARE(m_data->questions(m_student).size(), 3);
        QVERIFY(!m_data->applyFeedback(m_student, {}, m_data->storedQuestions(m_student).toVariantList()));
        QCOMPARE(QJsonDocument::fromJson(m_store->get(u"coupling"_s, newer).value(u"questions"_s).toString().toUtf8()).array().size(), 3);
        QCOMPARE(m_data->questions(m_student).size(), 3);
        QCOMPARE(lines(), 1);
        // Read in the newer coupling, then that one ends: what was read there stays read
        QVERIFY(m_data->markQuestionsRead(m_student));
        QCOMPARE(lines(), 0);
        QJsonArray there = QJsonDocument::fromJson(m_store->get(u"coupling"_s, newer).value(u"questions"_s).toString().toUtf8()).array();
        there.append(QJsonObject { { u"id"_s, u"q4"_s }, { u"text"_s, u"Nur dort"_s }, { u"at"_s, now } });
        QVERIFY(m_store->update(u"coupling"_s, newer, { { u"ended"_s, u"2026-11-20"_s },
                                                        { u"questions"_s, QString::fromUtf8(QJsonDocument(there).toJson(QJsonDocument::Compact)) } }));
        // … and what was asked only there is asked still: both were there at once (review round 8)
        QCOMPARE(m_data->questions(m_student).size(), 4);
        QCOMPARE(lines(), 1);
        QVERIFY(m_data->markQuestionsRead(m_student));
        QCOMPARE(lines(), 0);
        // Coupled anew: a question of before that comes once more was read already, whichever of the
        // ended ones says so (review round 9)
        QStringList all;
        for (const QVariant &v : m_data->couplings())
            all << v.toMap().value(u"id"_s).toString();
        QVERIFY(m_data->endCouplings(m_student, all, true));
        const QString anew = m_data->startCoupling(m_student, { { u"created"_s, u"2026-11-21"_s } });
        QVERIFY(m_data->questions(m_student).isEmpty());
        QVERIFY(m_store->update(u"coupling"_s, anew, { { u"questions"_s, u"[{\"id\":\"q4\",\"text\":\"Nur dort\",\"at\":1763600000000}]"_s } }));
        QCOMPARE(m_data->questions(m_student).size(), 1);
        QVERIFY(m_data->openQuestions(m_student).isEmpty());
        // Not coupled: nothing
        QVERIFY(m_data->questions(u"nobody"_s).isEmpty());
        QVERIFY(!m_data->markQuestionsRead(u"nobody"_s));
    }

    void couplingDevices()
    {
        // Which devices have the booklet (counts and days for the coupling sheet), kept on
        // this device only: the coupling record and with it the sync stay as they are
        const QString coupling = m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s } });
        QVERIFY(!coupling.isEmpty());
        const QVariantMap before = m_store->get(u"coupling"_s, coupling);
        QVariantMap d = m_data->couplingDevices(m_student);
        QCOMPARE(d.value(u"connected"_s).toInt(), 0);
        QCOMPARE(d.value(u"left"_s).toInt(), 0);
        QCOMPARE(d.value(u"lastAnswer"_s).toString(), QString());

        const QDateTime monday(QDate(2026, 11, 16), QTime(15, 0));
        const double ms = double(monday.toMSecsSinceEpoch());
        const double day = 24.0 * 3600 * 1000;
        const QVariantMap phone { { u"device"_s, u"a"_s }, { u"at"_s, ms }, { u"since"_s, ms } };
        const QVariantMap tablet { { u"device"_s, u"b"_s }, { u"at"_s, ms + day }, { u"since"_s, ms + day } };
        const QVariantMap old { { u"device"_s, u"c"_s }, { u"at"_s, ms + day } };   // an app before "since"
        const int revision = m_data->revision();
        QVERIFY(m_data->setCouplingDevices(m_student, { phone }));
        QVERIFY(m_data->revision() > revision);   // the sheet updates
        d = m_data->couplingDevices(m_student);
        QCOMPARE(d.value(u"connected"_s).toInt(), 1);
        QCOMPARE(d.value(u"since"_s).toString(), u"2026-11-16"_s);
        // The same again: nothing changes
        const int same = m_data->revision();
        QVERIFY(m_data->setCouplingDevices(m_student, { phone }));
        QCOMPARE(m_data->revision(), same);

        QVERIFY(m_data->setCouplingDevices(m_student, { phone, tablet, old }));
        d = m_data->couplingDevices(m_student);
        QCOMPARE(d.value(u"connected"_s).toInt(), 3);
        QCOMPARE(d.value(u"since"_s).toString(), u"2026-11-16"_s);   // the first of them

        QVariantMap tabletGone = tablet, phoneGone = phone;
        tabletGone.insert(u"left"_s, ms + 2 * day);
        phoneGone.insert(u"left"_s, ms + 3 * day);
        QVERIFY(m_data->setCouplingDevices(m_student, { phone, tabletGone }));
        d = m_data->couplingDevices(m_student);
        QCOMPARE(d.value(u"connected"_s).toInt(), 1);
        QCOMPARE(d.value(u"left"_s).toInt(), 1);
        QCOMPARE(d.value(u"leftDate"_s).toString(), u"2026-11-18"_s);
        QVERIFY(m_data->setCouplingDevices(m_student, { phoneGone, tabletGone }));
        d = m_data->couplingDevices(m_student);
        QCOMPARE(d.value(u"connected"_s).toInt(), 0);
        QCOMPARE(d.value(u"left"_s).toInt(), 2);
        QCOMPARE(d.value(u"leftDate"_s).toString(), u"2026-11-19"_s);   // the last one
        QVERIFY(m_data->isCoupled(m_student));   // ending stays the teacher's decision

        // The coupling record has no trace of the devices (nothing new syncs)
        QCOMPARE(m_store->get(u"coupling"_s, coupling), before);

        // The last answer: what is here anyway (a question)
        QVERIFY(m_data->applyFeedback(m_student, {}, { QVariantMap { { u"id"_s, u"q"_s }, { u"text"_s, u"?"_s }, { u"at"_s, ms + day } } }));
        QCOMPARE(m_data->couplingDevices(m_student).value(u"lastAnswer"_s).toString(), u"2026-11-17"_s);
        // The booklet says whether uploads work at all (the app's "here" and "gone" need them)
        QCOMPARE(m_data->bookletContent(m_student).value(u"uploads"_s).toBool(), true);
        // Not coupled: nothing
        QVERIFY(m_data->couplingDevices(u"nobody"_s).isEmpty());
        QVERIFY(!m_data->setCouplingDevices(u"nobody"_s, { phone }));
    }

    void planToTasks()
    {
        const QString plan = m_data->savePlan(m_membership, QString(), u"2026-11-17"_s,
                                              u"**Bach**\nTakt 1–8\nPedal später\n\n**Etüde**\nNr. 3\n\n**Jazz**\nBlues in F"_s, false, QString());
        QVERIFY(!plan.isEmpty());
        QVERIFY(m_data->planToTasks(plan, u"**Bach**\nTakt 1–8\nPedal später\n\n**Etüde**\nNr. 3"_s, u"**Jazz**\nBlues in F"_s, false,
                                    QString(), m_data->get(u"plan"_s, plan).value(u"content"_s).toString()));
        const QVariantList list = m_data->tasksOn(m_membership, u"2026-11-17"_s);
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(0).toMap().value(u"title"_s).toString(), u"Bach"_s);
        QCOMPARE(list.at(0).toMap().value(u"hints"_s).toStringList(), (QStringList { u"Takt 1–8"_s, u"Pedal später"_s }));
        QCOMPARE(list.at(1).toMap().value(u"title"_s).toString(), u"Etüde"_s);
        // The rest stays planned, for the next lesson
        const QVariantList plans = m_data->plans(m_membership);
        QCOMPARE(plans.size(), 1);
        QVERIFY(plans.at(0).toMap().value(u"content"_s).toString().contains(u"Blues in F"_s));
        QVERIFY(plans.at(0).toMap().value(u"date"_s).toString() > u"2026-11-17"_s);
    }

    void blocksAndTasks()
    {
        const QVariantList t = m_data->blocksAsTasks(u"**Bach:**\nTakt *1–8*\n\n**Etüde**\n\nNur eine Zeile"_s);
        QCOMPARE(t.size(), 3);
        QCOMPARE(t.at(0).toMap().value(u"title"_s).toString(), u"Bach"_s);
        QCOMPARE(t.at(0).toMap().value(u"hints"_s).toStringList(), QStringList { u"Takt 1–8"_s });
        QCOMPARE(t.at(1).toMap().value(u"title"_s).toString(), u"Etüde"_s);
        QCOMPARE(t.at(2).toMap().value(u"title"_s).toString(), u"Nur eine Zeile"_s);
        // And back: the same blocks again
        const QString blocks = m_data->tasksAsBlocks(t);
        QCOMPARE(blocks, u"**Bach**\nTakt 1–8\n\n**Etüde**\n\n**Nur eine Zeile**"_s);
        QCOMPARE(m_data->blocksAsTasks(blocks).size(), 3);
        // Saved as a plan, unchanged
        const QString plan = m_data->savePlan(m_membership, QString(), u"2026-12-01"_s, blocks, false, QString());
        QCOMPARE(m_data->plans(m_membership).value(0).toMap().value(u"content"_s).toString(), blocks);
        Q_UNUSED(plan)
    }

    void planPrivatePart()
    {
        const QString plan = m_data->savePlan(m_membership, QString(), u"2026-11-17"_s,
                                              u"**Bach**\nTakt 1–8\n\n**Gespräch**\nLeihinstrument"_s, false, QString());
        QVERIFY(m_data->planToTasks(plan, u"**Bach**\nTakt 1–8"_s, QString(), false, u"**Gespräch**\nLeihinstrument"_s,
                                    m_data->get(u"plan"_s, plan).value(u"content"_s).toString()));
        QCOMPARE(m_data->tasksOn(m_membership, u"2026-11-17"_s).size(), 1);
        const QVariantList notes = m_data->notes(m_membership);
        QCOMPARE(notes.size(), 1);
        QVERIFY(notes.at(0).toMap().value(u"content"_s).toString().contains(u"Leihinstrument"_s));
        QCOMPARE(m_data->plans(m_membership).size(), 0);   // nothing left: the plan is done
    }

    void bookletContent()
    {
        QVERIFY(m_data->bookletContent(m_student).isEmpty());   // not coupled
        m_store->update(u"student"_s, m_student, { { u"instrument"_s, u"Viola"_s }, { u"notes"_s, u"privat"_s },
                                                   { u"mother_phone"_s, u"0123 / Test-Nummer"_s } });
        m_data->setSetting(u"booklet_teacher_name"_s, u"Frau Rau"_s);
        QVERIFY(!m_store->create(u"coupling"_s, { { u"student_id"_s, m_student }, { u"created"_s, u"2026-11-01"_s },
                                                  { u"allow_questions"_s, 0 } }).isEmpty());
        const QString today = Clock::today().toString(Qt::ISODate);
        QVERIFY(m_data->saveTasks(m_membership, today, { task(u"Tonleiter"_s, { u"langsam"_s }), task(u"Noten besorgen"_s, {}, 1) }, false));
        const QVariantList list = m_data->tasksOn(m_membership, today);
        QVERIFY(m_data->closeTask(list.at(1).toMap().value(u"id"_s).toString(), true));
        m_data->addNote(m_membership, today, u"Privat: müde heute"_s, false);
        m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Bourrée"_s },
                                      { u"composer"_s, u"Bach"_s }, { u"state"_s, 3 } });
        m_store->create(u"piece"_s, { { u"membership_id"_s, m_membership }, { u"title"_s, u"Alt"_s }, { u"state"_s, 4 } });

        const QJsonObject b = m_data->bookletContent(m_student);
        QCOMPARE(b.value(u"format"_s).toInt(), 1);
        QCOMPARE(b.value(u"teacher"_s).toString(), u"Frau Rau"_s);
        QCOMPARE(b.value(u"student"_s).toString(), u"Mia"_s);
        QCOMPARE(b.value(u"instrument"_s).toString(), u"Viola"_s);
        QCOMPARE(b.value(u"allow"_s).toObject().value(u"questions"_s).toBool(), false);
        // Only the open task, with its hints
        const QJsonArray tasks = b.value(u"tasks"_s).toArray();
        QCOMPARE(tasks.size(), 1);
        QCOMPARE(tasks.at(0).toObject().value(u"title"_s).toString(), u"Tonleiter"_s);
        QCOMPARE(tasks.at(0).toObject().value(u"hints"_s).toArray().at(0).toString(), u"langsam"_s);
        QCOMPARE(tasks.at(0).toObject().value(u"kind"_s).toString(), u"practice"_s);
        // Pieces in progress or ready only
        QCOMPARE(b.value(u"pieces"_s).toArray().size(), 1);
        QVERIFY(b.value(u"pieces"_s).toArray().at(0).toObject().value(u"ready"_s).toBool());
        // The next lessons on the lesson's weekday
        const QJsonArray next = b.value(u"next"_s).toArray();
        QCOMPARE(next.size(), 3);
        QCOMPARE(QDate::fromString(next.at(0).toObject().value(u"date"_s).toString(), Qt::ISODate).dayOfWeek(), 2);
        QCOMPARE(next.at(0).toObject().value(u"start"_s).toString(), u"15:00"_s);
        // Nothing private
        const QByteArray json = QJsonDocument(b).toJson();
        QVERIFY(!json.contains("müde"));
        QVERIFY(!json.contains("Test-Nummer"));   // no digits alone: an id can have them by chance
        QVERIFY(!json.contains("privat"));
    }
};

QTEST_MAIN(TestTasks)
#include "tst_tasks.moc"
