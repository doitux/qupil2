// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

// Phase 3: what the teacher's history says about each lesson (decision 17.12.2026: the
// history shows per lesson what came new, what was done – single points too – what goes
// on, and the feedback of the practice phase after it) and the feedback level "not at all"
// (decision 17.12.2026). Written before the code (guidelines, rule 2). Invented data only.

#include <QJsonDocument>
#include <QRandomGenerator>
#include <QScopeGuard>
#include <QSemaphore>
#include <QThread>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include "ArchiveFormat.h"
#include "Clock.h"
#include "DataService.h"
#include "DocumentService.h"
#include "NoteFormat.h"
#include "Database.h"
#include "Practice.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace Qupil {
class DatabaseTestAccess
{
public:
    static bool openTestMode(Database &db, const QString &path, QString *error) { return db.openInternal(path, 9, true, error); }
};
} // namespace Qupil

using namespace Qupil;

class TestPracticeHistory : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Database *m_db = nullptr;
    Store *m_store = nullptr;
    DataService *m_data = nullptr;
    Practice *m_practice = nullptr;

    QString singleCard(const QString &name, QString *student, QString *membership = nullptr)
    {
        *student = m_store->create(u"student"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s } });
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 },
                                                             { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s } });
        const QString m = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, *student },
                                                             { u"start_date"_s, u"2026-09-01"_s } });
        if (membership)
            *membership = m;
        return m_practice->ensureCard(m);
    }
    static QDateTime at(const QString &day) { return QDateTime(QDate::fromString(day, Qt::ISODate), QTime(16, 0)); }
    //! A row's stored text now (a write "elsewhere" loaded what is there)
    QString stored(const QString &entity, const QString &id) const
    {
        return m_data->get(entity, id).value(u"content"_s).toString();
    }
    QString hold(const QString &card, const QString &day)
    {
        return m_practice->closeLesson(m_practice->addLesson(card, day), at(day)).value(0);
    }
    //! A single lesson of a new student for the screen functions: its membership
    QString screenLesson(const QString &name, QString *student)
    {
        QString membership;
        singleCard(name, student, &membership);
        return membership;
    }
    static QVariant fromJson(const QString &json) { return QJsonDocument::fromJson(json.toUtf8()).toVariant(); }

    static QVariantMap byId(const QVariantList &list, const QString &id)
    {
        for (const QVariant &v : list)
            if (v.toMap().value(u"id"_s).toString() == id)
                return v.toMap();
        return {};
    }
    static QVariantMap line(const QVariantMap &entry, const QString &taskId, const char *field = "lines")
    {
        for (const QVariant &v : entry.value(QLatin1StringView(field)).toList())
            if (v.toMap().value(u"task_id"_s).toString() == taskId)
                return v.toMap();
        return {};
    }
    //! The changes of a line as "kind text", in order
    static QStringList changes(const QVariantMap &l)
    {
        QStringList out;
        for (const QVariant &v : l.value(u"changes"_s).toList())
            out << v.toMap().value(u"kind"_s).toString() + u' ' + v.toMap().value(u"text"_s).toString();
        return out;
    }

private slots:
    void init()
    {
        Clock::pretend(QDate());   // a case before may have failed with another day
        delete m_practice;
        delete m_data;
        delete m_store;
        delete m_db;
        QFile::remove(m_dir.filePath(u"history.db"_s));
        m_db = new Database;
        QString error;
        QVERIFY2(DatabaseTestAccess::openTestMode(*m_db, m_dir.filePath(u"history.db"_s), &error), qPrintable(error));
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

    void historyShowsWhatHappenedInEachLesson()
    {
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString scale = m_practice->addTask(card, lena, u"G-Dur-Tonleiter"_s);
        const QString m60 = m_practice->addPoint(scale, u"Metronom 60"_s);
        const QString bow = m_practice->addPoint(scale, u"Bogen locker"_s);
        const QString etude = m_practice->addTask(card, lena, u"Etüde Nr. 3"_s);
        const QString first = hold(card, u"2026-11-24"_s);

        QVERIFY(m_practice->tickPoint(m60, u"2026-12-01"_s));
        const QString m72 = m_practice->addPoint(scale, u"Metronom 72"_s);
        const QString bourree = m_practice->addTask(card, lena, u"Bourrée"_s);
        const QString bars = m_practice->addPoint(bourree, u"Takt 9–16"_s);
        QVERIFY(m_practice->setTaskState(etude, Practice::Paused, u"2027-01-05"_s));
        const QString second = hold(card, u"2026-12-01"_s);

        QVERIFY(m_practice->tickPoint(bow, u"2026-12-08"_s));
        QVERIFY(m_practice->tickPoint(m72, u"2026-12-08"_s));
        QVERIFY(m_practice->setTaskState(scale, Practice::Finished));
        QVERIFY(m_practice->setTaskState(etude, Practice::Active));
        const QString third = hold(card, u"2026-12-08"_s);

        const QVariantList history = m_practice->history(lena, card);
        QCOMPARE(history.size(), 3);
        const QVariantMap e3 = history.value(0).toMap();   // newest first
        const QVariantMap e2 = history.value(1).toMap();
        const QVariantMap e1 = history.value(2).toMap();
        QCOMPARE(e1.value(u"id"_s).toString(), first);
        QCOMPARE(e2.value(u"id"_s).toString(), second);
        QCOMPARE(e3.value(u"id"_s).toString(), third);
        QCOMPARE(e1.value(u"date"_s).toString(), u"2026-11-24"_s);
        QCOMPARE(e1.value(u"round"_s).toString(), first);

        // First lesson: both tasks new, with their points
        QCOMPARE(line(e1, scale).value(u"kind"_s).toString(), u"new"_s);
        QCOMPARE(changes(line(e1, scale)), (QStringList { u"+ Metronom 60"_s, u"+ Bogen locker"_s }));
        QCOMPARE(line(e1, etude).value(u"kind"_s).toString(), u"new"_s);
        QCOMPARE(e1.value(u"lines"_s).toList().size(), 2);

        // Second lesson: a point done and one new at a running task, one point unchanged; a new
        // task; a task paused until about a day
        QCOMPARE(line(e2, scale).value(u"kind"_s).toString(), u"on"_s);
        QCOMPARE(changes(line(e2, scale)), (QStringList { u"✓ Metronom 60"_s, u"+ Metronom 72"_s }));
        QCOMPARE(line(e2, scale).value(u"open"_s).toInt(), 1);   // "Bogen locker" goes on unchanged
        QCOMPARE(line(e2, bourree).value(u"kind"_s).toString(), u"new"_s);
        QCOMPARE(changes(line(e2, bourree)), QStringList { u"+ Takt 9–16"_s });
        QCOMPARE(line(e2, etude).value(u"kind"_s).toString(), u"paused"_s);
        QCOMPARE(line(e2, etude).value(u"until"_s).toString(), u"2027-01-05"_s);

        // Third lesson: the task finished with its last points; the paused one resumed; a task
        // without a change goes on with its open points
        QCOMPARE(line(e3, scale).value(u"kind"_s).toString(), u"done"_s);
        QCOMPARE(changes(line(e3, scale)), (QStringList { u"✓ Bogen locker"_s, u"✓ Metronom 72"_s }));
        QCOMPARE(line(e3, etude).value(u"kind"_s).toString(), u"resumed"_s);
        QCOMPARE(line(e3, bourree).value(u"kind"_s).toString(), u"on"_s);
        QVERIFY(line(e3, bourree).value(u"changes"_s).toList().isEmpty());
        QCOMPARE(line(e3, bourree).value(u"open"_s).toInt(), 1);
        Q_UNUSED(bars)

        // The lines keep the teacher's order
        QCOMPARE(e2.value(u"lines"_s).toList().first().toMap().value(u"task_id"_s).toString(), scale);
    }

    void finishedAndPausedTasksAreNotRepeated()
    {
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString a = m_practice->addTask(card, lena, u"Lied"_s);
        const QString b = m_practice->addTask(card, lena, u"Etüde"_s);
        hold(card, u"2026-11-24"_s);
        QVERIFY(m_practice->setTaskState(a, Practice::Finished));
        QVERIFY(m_practice->setTaskState(b, Practice::Paused));
        hold(card, u"2026-12-01"_s);
        hold(card, u"2026-12-08"_s);
        const QVariantMap newest = m_practice->history(lena, card).value(0).toMap();
        QVERIFY(line(newest, a).isEmpty());   // finished a week ago: nothing new about it
        QVERIFY(line(newest, b).isEmpty());   // still paused: nothing new about it
    }

    void plannedTaskIsNewWhenItStarts()
    {
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString later = m_practice->addTask(card, lena, u"Sonatine"_s, Practice::Practise, Practice::Planned);
        hold(card, u"2026-11-24"_s);
        QVERIFY(line(m_practice->history(lena, card).value(0).toMap(), later).isEmpty());   // planned: not given
        QVERIFY(m_practice->setTaskState(later, Practice::Active));
        hold(card, u"2026-12-01"_s);
        QCOMPARE(line(m_practice->history(lena, card).value(0).toMap(), later).value(u"kind"_s).toString(), u"new"_s);
    }

    void historyShowsTheCorrectedVersionAndKeepsTheOriginal()
    {
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        m_practice->addPoint(t, u"Takt 5 langsam"_s);
        const QString wrong = m_practice->addPoint(t, u"Vibrato"_s);
        const QString original = hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->removePoint(wrong));
        const QString forgotten = m_practice->addPoint(t, u"Auftakt zählen"_s);
        m_practice->addPoint(t, u"Mit Metronom 80"_s);   // an idea for next week, not a correction
        QVERIFY(!m_practice->correct(mia, card, at(u"2026-11-05"_s), { forgotten }).isEmpty());

        const QVariantList history = m_practice->history(mia, card);
        QCOMPARE(history.size(), 1);   // a correction is no lesson of its own
        const QVariantMap e = history.first().toMap();
        QCOMPARE(e.value(u"id"_s).toString(), original);
        QVERIFY(e.value(u"corrected_at"_s).toString().startsWith(u"2026-11-05"_s));
        QCOMPARE(changes(line(e, t)), (QStringList { u"+ Takt 5 langsam"_s, u"+ Auftakt zählen"_s }));
        // The version before the correction
        QCOMPARE(changes(line(e, t, "original")), (QStringList { u"+ Takt 5 langsam"_s, u"+ Vibrato"_s }));
    }

    void uncorrectedLessonHasNoOriginal()
    {
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Menuett"_s);
        hold(card, u"2026-11-04"_s);
        const QVariantMap e = m_practice->history(mia, card).value(0).toMap();
        QVERIFY(e.value(u"corrected_at"_s).toString().isEmpty());
        QVERIFY(e.value(u"original"_s).toList().isEmpty());
    }

    void historyReadsAsTheTaskReadsNow()
    {
        // A typing error put right at the task is right in the history too; a task that is gone
        // keeps the words it had
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString typo = m_practice->addTask(card, mia, u"Menuet"_s);
        const QString gone = m_practice->addTask(card, mia, u"Etüde"_s);
        hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->setTaskTitle(typo, u"Menuett"_s));
        QVERIFY(m_practice->removeTask(gone));
        const QVariantMap e = m_practice->history(mia, card).value(0).toMap();
        QCOMPARE(line(e, typo).value(u"title"_s).toString(), u"Menuett"_s);
        QCOMPARE(line(e, gone).value(u"title"_s).toString(), u"Etüde"_s);
    }

    void restingLessonIsMarked()
    {
        QString paul;
        const QString card = singleCard(u"Paul"_s, &paul);
        m_practice->addTask(card, paul, u"Lied"_s);
        hold(card, u"2026-11-03"_s);
        QVERIFY(m_practice->setTasksEnabled(card, false));
        hold(card, u"2026-11-10"_s);
        const QVariantMap e = m_practice->history(paul, card).value(0).toMap();
        QVERIFY(e.value(u"resting"_s).toBool());
        QVERIFY(e.value(u"lines"_s).toList().isEmpty());
        QVERIFY(e.value(u"round"_s).toString().isEmpty());
        QVERIFY(!m_practice->history(paul, card).value(1).toMap().value(u"resting"_s).toBool());
    }

    void privatePartsAreMarkedForTheTeacher()
    {
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString mine = m_practice->addPoint(t, u"Auf die Schulter achten"_s, true);
        const QString own = m_practice->addTask(card, mia, u"Vorspiel vorbereiten"_s, Practice::Practise, Practice::Active, true);
        hold(card, u"2026-11-04"_s);
        const QVariantMap e = m_practice->history(mia, card).value(0).toMap();
        const QVariantList c = line(e, t).value(u"changes"_s).toList();
        QCOMPARE(c.size(), 1);
        QCOMPARE(c.first().toMap().value(u"point_id"_s).toString(), mine);
        QVERIFY(c.first().toMap().value(u"private"_s).toBool());
        QVERIFY(line(e, own).value(u"private"_s).toBool());
        QVERIFY(!line(e, t).value(u"private"_s).toBool());
    }

    void historyCarriesTheFeedbackOfItsRound()
    {
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString first = hold(card, u"2026-11-24"_s);
        QVERIFY(m_practice->recordFeedback(t, lena, first, 2, 1, false, 1000));
        const QString second = hold(card, u"2026-12-01"_s);
        const QVariantList history = m_practice->history(lena, card);
        const QVariantMap fb1 = history.value(1).toMap().value(u"feedback"_s).toMap().value(t).toMap();
        QCOMPARE(fb1.value(u"practised"_s).toInt(), 2);
        QCOMPARE(fb1.value(u"works"_s).toInt(), 1);
        QVERIFY(!history.value(0).toMap().value(u"feedback"_s).toMap().contains(t));   // not answered yet
        QCOMPARE(history.value(0).toMap().value(u"round"_s).toString(), second);
    }

    void notPractisedIsAnAnswerOfItsOwn()
    {
        // "gar nicht" (decision 17.12.2026) is a fourth level; old student apps send 1 … 3, and
        // 0 stays "nothing chosen"
        QString lena;
        const QString card = singleCard(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString round = hold(card, u"2026-11-24"_s);
        QVERIFY(m_practice->recordFeedback(t, lena, round, Practice::NotAtAll, 0, false, 1000));
        QCOMPARE(m_practice->feedback(t, lena).value(0).toMap().value(u"practised"_s).toInt(), int(Practice::NotAtAll));
        // Values outside the scales are refused
        QVERIFY(!m_practice->recordFeedback(t, lena, round, 5, 1, false, 2000));
        QVERIFY(!m_practice->recordFeedback(t, lena, round, -1, 1, false, 3000));
        QVERIFY(!m_practice->recordFeedback(t, lena, round, 2, 4, false, 4000));
        QVERIFY(!m_practice->recordFeedback(t, lena, round, 2, -1, false, 5000));
        QCOMPARE(m_practice->feedback(t, lena).size(), 1);
        QCOMPARE(m_practice->feedback(t, lena).value(0).toMap().value(u"practised"_s).toInt(), int(Practice::NotAtAll));
        // The fill of the bars: not at all 0, little 1, some 2, much 3; nothing chosen: none
        QCOMPARE(Practice::practisedFill(Practice::NotAtAll), 0);
        QCOMPARE(Practice::practisedFill(1), 1);
        QCOMPARE(Practice::practisedFill(3), 3);
        QCOMPARE(Practice::practisedFill(0), -1);
    }

    void historyFollowsTheVersionThatCounts()
    {
        // Two devices closed offline from the same state: until the teacher chooses, the history
        // ends at the last undisputed lesson; then it shows the chosen version, once
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        QVariantMap other = m_practice->currentState(mia, card);
        const QString here = (m_practice->addPoint(t, u"Takt 9–16"_s), hold(card, u"2026-11-10"_s));
        QVariantList tasks = other.value(u"tasks"_s).toList();
        QVariantMap first = tasks.first().toMap();
        first.insert(u"title"_s, u"Menuett (anderes Gerät)"_s);
        tasks.replace(0, first);
        other.insert(u"tasks"_s, tasks);
        const QString there = m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(other).toJson()) },
              { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QVERIFY(!there.isEmpty());
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVariantList history = m_practice->history(mia, card);
        QCOMPARE(history.size(), 1);
        QCOMPARE(history.first().toMap().value(u"id"_s).toString(), base);

        QVERIFY(!m_practice->choose(mia, card, here, at(u"2026-11-11"_s)).isEmpty());
        history = m_practice->history(mia, card);
        QCOMPARE(history.size(), 2);
        const QVariantMap chosen = history.first().toMap();
        QCOMPARE(chosen.value(u"id"_s).toString(), here);
        QCOMPARE(changes(line(chosen, t)), QStringList { u"+ Takt 9–16"_s });
        QVERIFY(chosen.value(u"corrected_at"_s).toString().isEmpty());   // a choice is no correction
    }

    void historyIsEachStudentsOwn()
    {
        // A group card: every member has their own history, with their own ticks
        const QString emma = m_store->create(u"student"_s, { { u"forename"_s, u"Emma"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 2 } });
        const QString emmaIn = m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, emma },
                                                                 { u"start_date"_s, u"2026-09-01"_s } });
        m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, ben }, { u"start_date"_s, u"2026-09-01"_s } });
        const QString card = m_practice->ensureCard(emmaIn);
        const QString key = m_practice->addGroupTask(card, u"Kanon"_s);
        const QString benCopy = m_practice->groupCopy(key, ben);
        const QString benPoint = m_practice->addPoint(benCopy, u"Einsatz zählen"_s);
        m_practice->addPoint(m_practice->groupCopy(key, emma), u"Einsatz zählen"_s);
        hold(card, u"2026-11-11"_s);
        QVERIFY(m_practice->tickPoint(benPoint, u"2026-11-18"_s));
        hold(card, u"2026-11-18"_s);
        QCOMPARE(changes(line(m_practice->history(ben, card).value(0).toMap(), benCopy)), QStringList { u"✓ Einsatz zählen"_s });
        const QVariantMap emmaNewest = m_practice->history(emma, card).value(0).toMap();
        QVERIFY(line(emmaNewest, benCopy).isEmpty());   // Ben's task is not in Emma's history
        QVERIFY(line(emmaNewest, m_practice->groupCopy(key, emma)).value(u"changes"_s).toList().isEmpty());
    }

    void joiningTwoCardsIsNoLesson()
    {
        // A change of lesson joins the new lesson's card: the join is no lesson in the history,
        // and the next lesson builds on the joined state (nothing shows as new again)
        QString lena;
        QString memberOld;
        const QString card = singleCard(u"Lena"_s, &lena, &memberOld);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        hold(card, u"2026-11-03"_s);
        const QString lesson2 = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 3 } });
        const QString memberNew = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson2 }, { u"student_id"_s, lena },
                                                                    { u"start_date"_s, u"2026-11-04"_s } });   // its first lesson that day
        const QString other = m_practice->ensureCard(memberNew);
        const QString u = m_practice->addTask(other, lena, u"Lied"_s);
        hold(other, u"2026-11-04"_s);
        QCOMPARE(m_practice->moveStudent(memberOld, memberNew), int(Practice::Merged));
        const QString remaining = m_practice->cardOf(memberNew);
        hold(remaining, u"2026-11-12"_s);
        const QVariantList history = m_practice->history(lena, remaining);
        QCOMPARE(history.size(), 3);   // three lessons, the join is none
        const QVariantMap newest = history.first().toMap();
        QCOMPARE(line(newest, t).value(u"kind"_s).toString(), u"on"_s);
        QCOMPARE(line(newest, u).value(u"kind"_s).toString(), u"on"_s);
    }

    // ------------------------------------------------------------ the screen's functions (DataService)

    void lessonWindowSavesWithoutClosing()
    {
        // "Speichern" only saves (decision 17.12.2026): ticks, new points and tasks, a pause;
        // no closing, nothing published; saving again the same day keeps one lesson
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString scale = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString m60 = m_practice->addPoint(scale, u"Metronom 60"_s);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString noteId = m_data->addNote(m, u"2026-12-15"_s, u"Ruhiger Ton."_s, false);
        const QVariantMap draft { { u"tasks"_s, QVariantList {
            QVariantMap { { u"id"_s, scale }, { u"title"_s, u"Tonleiter"_s }, { u"ticked"_s, false }, { u"state"_s, u"run"_s },
                          { u"points"_s, QVariantList { QVariantMap { { u"id"_s, m60 }, { u"text"_s, u"Metronom 60"_s }, { u"done"_s, true } },
                                                        QVariantMap { { u"id"_s, QString() }, { u"text"_s, u"Metronom 72"_s } } } } },
            QVariantMap { { u"id"_s, etude }, { u"title"_s, u"Etüde"_s }, { u"state"_s, u"pause"_s }, { u"until"_s, u"2027-01-12"_s },
                          { u"points"_s, QVariantList() } },
            QVariantMap { { u"id"_s, u"new:1"_s }, { u"title"_s, u"Bourrée"_s }, { u"state"_s, u"run"_s },
                          { u"points"_s, QVariantList { QVariantMap { { u"text"_s, u"Takt 9–16"_s } } } } } } } };
        const QString entry = m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, noteId, false);
        QVERIFY(!entry.isEmpty());
        QVERIFY(m_practice->closings(lena, card).isEmpty());   // nothing closed
        QVERIFY(!m_practice->point(m60).value(u"done_on"_s).toString().isEmpty());
        QCOMPARE(m_practice->task(etude).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(etude).value(u"paused_until"_s).toString(), u"2027-01-12"_s);
        const QVariantList tasks = m_practice->tasks(card, lena);
        QCOMPARE(tasks.size(), 3);
        QCOMPARE(tasks.last().toMap().value(u"title"_s).toString(), u"Bourrée"_s);
        QCOMPARE(tasks.last().toMap().value(u"points"_s).toList().size(), 1);
        QCOMPARE(byId(tasks, scale).value(u"points"_s).toList().size(), 2);
        QCOMPARE(m_practice->lesson(entry).value(u"date"_s).toString(), u"2026-12-15"_s);
        QCOMPARE(m_data->practiceLesson(m, u"2026-12-15"_s).value(u"note_id"_s).toString(), noteId);
        QCOMPARE(m_data->practiceLesson(m, u"2026-12-15"_s).value(u"closed"_s).toBool(), false);
        // Saving again: the same lesson, no second Bourrée (it has its id now)
        QVariantMap again = draft;
        QVariantList againTasks = again.value(u"tasks"_s).toList();
        againTasks.removeLast();
        again.insert(u"tasks"_s, againTasks);
        QCOMPARE(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, again, noteId, false), entry);
        QCOMPARE(m_practice->tasks(card, lena).size(), 3);
    }

    void lessonWindowClosesAndPublishes()
    {
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString scale = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString noteId = m_data->addNote(m, u"2026-12-15"_s, u"Ruhiger Ton."_s, false);
        const QVariantMap draft { { u"tasks"_s, QVariantList {
            QVariantMap { { u"id"_s, scale }, { u"title"_s, u"Tonleiter"_s }, { u"ticked"_s, true }, { u"state"_s, u"run"_s },
                          { u"points"_s, QVariantList() } },
            QVariantMap { { u"id"_s, u"new:1"_s }, { u"title"_s, u"Bourrée"_s }, { u"state"_s, u"run"_s }, { u"points"_s, QVariantList() } } } } };
        const QString entry = m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, noteId, true);
        QVERIFY(!entry.isEmpty());
        QCOMPARE(m_practice->closings(lena, card).size(), 1);
        QCOMPARE(m_practice->task(scale).value(u"state"_s).toInt(), int(Practice::Finished));
        QVERIFY(m_data->practiceLesson(m, u"2026-12-15"_s).value(u"closed"_s).toBool());
        const QVariantList history = m_data->practiceHistory(m);
        QCOMPARE(history.size(), 1);
        const QVariantMap e = history.first().toMap();
        QCOMPARE(e.value(u"date"_s).toString(), u"2026-12-15"_s);
        QCOMPARE(e.value(u"note"_s).toMap().value(u"content"_s).toString(), u"Ruhiger Ton."_s);
        QVERIFY(e.value(u"correctable"_s).toBool());
        QCOMPARE(e.value(u"lines"_s).toList().size(), 1);   // the new task; the finished one was never given
        // Closing again the same day makes nothing new (I-09)
        QCOMPARE(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, noteId, true), entry);
        QCOMPARE(m_practice->closings(lena, card).size(), 1);
        // Only the newest lesson can be corrected
        m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, QString(), true);
        const QVariantList two = m_data->practiceHistory(m);
        QVERIFY(two.value(0).toMap().value(u"correctable"_s).toBool());
        QVERIFY(!two.value(1).toMap().value(u"correctable"_s).toBool());
    }

    void lessonWindowRefusesAnotherStudentsTask()
    {
        QString lena;
        QString mia;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Menuett"_s);
        const QVariantMap draft { { u"tasks"_s, QVariantList { QVariantMap { { u"id"_s, foreign }, { u"title"_s, u"Menuett"_s },
                                                                              { u"ticked"_s, true }, { u"points"_s, QVariantList() } } } } };
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, QString(), true).isEmpty());
        QCOMPARE(m_practice->task(foreign).value(u"state"_s).toInt(), int(Practice::Active));
        QVERIFY(m_practice->closings(lena, m_practice->cardOf(m)).isEmpty());   // nothing half done
        QVERIFY(m_data->savePracticeLesson(mia, m, u"2026-12-15"_s, QVariantMap(), QString(), false).isEmpty());   // wrong student
        QVERIFY(!m_data->setPracticeTaskState(m, foreign, u"done"_s));
        // A point of another student's task inside one's own task, or another student's note
        const QString own = m_practice->addTask(m_practice->cardOf(m), lena, u"Tonleiter"_s);
        const QString foreignPoint = m_practice->addPoint(foreign, u"Takt 1–8"_s);
        const QVariantMap smuggled { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, own }, { u"title"_s, u"Tonleiter"_s }, { u"state"_s, u"run"_s },
            { u"points"_s, QVariantList { QVariantMap { { u"id"_s, foreignPoint }, { u"text"_s, u"Takt 1–8"_s }, { u"done"_s, true } } } } } } } };
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, smuggled, QString(), false).isEmpty());
        QVERIFY(m_practice->point(foreignPoint).value(u"done_on"_s).toString().isEmpty());
        const QString miasNote = m_data->addNote(other, u"2026-12-15"_s, u"Mias Notiz"_s, false);
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, QVariantMap(), miasNote, false).isEmpty());
        QVERIFY(m_data->practiceLesson(m, u"2026-12-15"_s).value(u"entry_id"_s).toString().isEmpty());   // no lesson made
    }

    void taskCardChangesStates()
    {
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Etüde"_s);
        QVERIFY(m_data->setPracticeTaskState(m, t, u"pause"_s, u"2027-01-12"_s));
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), u"2027-01-12"_s);
        QVERIFY(m_data->setPracticeTaskState(m, t, u"run"_s));
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Active));
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s));
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Finished));
        QVERIFY(!m_data->setPracticeTaskState(m, t, u"something"_s));
    }

    void cardInfoTellsWhatTheCardNeeds()
    {
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2000-01-01"_s));   // long over
        hold(card, u"2026-12-15"_s);
        QVariantMap info = m_data->practiceCardInfo(m);
        QVERIFY(info.value(u"available"_s).toBool());
        QVERIFY(info.value(u"enabled"_s).toBool());
        QVERIFY(info.value(u"managed"_s).toBool());
        QVERIFY(!info.value(u"coupled"_s).toBool());
        QVERIFY(!info.value(u"conflict"_s).toBool());
        QCOMPARE(info.value(u"pauseOver"_s).toStringList(), QStringList { t });
        QVERIFY(m_data->setPracticeTasksEnabled(m, false));
        info = m_data->practiceCardInfo(m);
        QVERIFY(!info.value(u"enabled"_s).toBool());
        QVERIFY(!info.value(u"managed"_s).toBool());
    }

    void forgottenClosingIsPointedOut()
    {
        // "Speichern" without "Stunde abschließen": a gentle hint on the card (roadmap phase 3)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QVariantMap empty { { u"tasks"_s, QVariantList() } };
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(), QString());
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, empty, QString(), false).isEmpty());
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(), u"2026-12-15"_s);
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, empty, QString(), true).isEmpty());
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(), QString());
        // A lesson prepared for later is no forgotten closing
        QVERIFY(m_data->savePracticePreparation(m, u"2099-01-05"_s, {}, QString()));
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(), QString());
    }

    void sinceIsTheDayTheRoundBegan()
    {
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        m_practice->addTask(card, lena, u"Etüde"_s);
        hold(card, u"2026-12-08"_s);
        hold(card, u"2026-12-15"_s);
        QCOMPARE(m_data->practiceCardInfo(m).value(u"since"_s).toString(), u"2026-12-15"_s);
    }

    void preparationKeepsWhatIsDue()
    {
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-22"_s, u"Vorspielstück aussuchen"_s, false, QString());
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, { t }, plan));
        const QVariantMap lesson = m_data->practiceLesson(m, u"2026-12-22"_s);
        QCOMPARE(lesson.value(u"due"_s).toStringList(), QStringList { t });
        QCOMPARE(lesson.value(u"plan_id"_s).toString(), plan);
        QCOMPARE(lesson.value(u"state"_s).toInt(), 0);   // prepared, not held
        // The lesson window of that day uses the prepared lesson
        const QString entry = m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, QVariantMap { { u"tasks"_s, QVariantList() } },
                                                         QString(), true);
        QCOMPARE(entry, lesson.value(u"entry_id"_s).toString());
        // A task of another card is never due here
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Menuett"_s);
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-12-29"_s, { foreign }, QString()));
    }

    //! A draft of the lesson window with marks: what it shows as due and what it loaded
    static QVariantMap marks(const QStringList &due, const QStringList &loaded)
    {
        return { { u"tasks"_s, QVariantList() }, { u"due"_s, due }, { u"baseDue"_s, loaded } };
    }
    QStringList dueOn(const QString &membership, const QString &day, const QString &entry = {}) const
    {
        return m_data->practiceLesson(membership, day, entry).value(u"due"_s).toStringList();
    }

    void dueMarkSurvivesLessonClosing()
    {
        // OP-60 (D-09): a mark stays over the closing until the teacher takes it back; one taken
        // back does not come again, neither in the next lesson nor in one prepared already
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString scale = m_practice->addTask(card, lena, u"Tonleiter"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { menuett, scale }, QString()));
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, marks({ menuett, scale }, { menuett, scale }), {}, true).isEmpty());
        QCOMPARE(dueOn(m, u"2026-12-22"_s), (QStringList { menuett, scale }));   // no lesson there yet
        // An older window that knows no marks keeps them
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, {}, false).isEmpty());
        QCOMPARE(dueOn(m, u"2026-12-22"_s), (QStringList { menuett, scale }));
        // Prepared for the week after; then one mark is taken back and one set in the lesson before
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-29"_s, { menuett, scale }, QString()));
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, marks({ scale, etude }, { menuett, scale }), {}, true).isEmpty());
        QCOMPARE(dueOn(m, u"2026-12-22"_s), (QStringList { scale, etude }));
        QCOMPARE(dueOn(m, u"2026-12-29"_s), (QStringList { scale, etude }));
        QCOMPARE(dueOn(m, u"2027-01-05"_s), (QStringList { scale, etude }));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), (QStringList { menuett, scale }));   // the past stays
        // None left is an answer too: nothing of an earlier lesson comes back
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-29"_s, marks({}, { scale, etude }), {}, true).isEmpty());
        QCOMPARE(dueOn(m, u"2027-01-05"_s), QStringList());
    }

    void dueMarkHidesWithTheTick()
    {
        // Question 3, variant A (22.12.2026): the mark goes with "geschafft" and comes back when
        // that is taken back; a deleted task is no longer due
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString gone = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { t, gone }, QString()));
        QVERIFY(m_practice->removeTask(gone));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList { t });
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, {}));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList());
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList());
        // Saving the window meanwhile (it does not show the finished one) keeps the mark
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, marks({}, {}), {}, false).isEmpty());
        QVERIFY(m_data->setPracticeTaskState(m, t, u"run"_s, {}));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList { t });
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { t });
    }

    void aMarkOfAnotherDeviceStays()
    {
        // Two devices: the window sends what it changed, a mark set elsewhere meanwhile stays
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString a = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString b = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, { a }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, { a, b }, QString()));   // elsewhere
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, {}, QString(), QString(), QStringList { a }));
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { b });
        // A task of another card is refused in the lesson window as well, nothing is saved
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Lied"_s);
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-29"_s, marks({ b, foreign }, { b }), {}, false).isEmpty());
        QVERIFY(m_data->practiceLesson(m, u"2026-12-29"_s).value(u"entry_id"_s).toString().isEmpty());
    }

    void aSecondLessonOnTheSameDay()
    {
        // OP-59: today's lesson is closed; "another lesson" is one of its own with its own note
        // and closing, the marks still standing come along; the first stays as it was
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString day = u"2026-12-22"_s;
        const QString firstNote = m_data->addNote(m, day, u"Bogenhaltung"_s, false);
        const QString first = m_data->savePracticeLesson(lena, m, day, marks({ t }, {}), firstNote, true);
        QVERIFY(!first.isEmpty());
        // Without asking for another one, the day's lesson is the closed one (as before)
        QCOMPARE(m_data->practiceLesson(m, day).value(u"entry_id"_s).toString(), first);
        const QVariantMap fresh = m_data->practiceLesson(m, day, u"new"_s);
        QCOMPARE(fresh.value(u"entry_id"_s).toString(), QString());
        QVERIFY(!fresh.value(u"closed"_s).toBool());
        QCOMPARE(fresh.value(u"note_id"_s).toString(), QString());
        QCOMPARE(fresh.value(u"due"_s).toStringList(), QStringList { t });
        const QString secondNote = m_data->addNote(m, day, u"Vorspiel geprobt"_s, false);
        const QString second = m_data->savePracticeLesson(lena, m, day, marks({ t }, { t }), secondNote, true, u"new"_s);
        QVERIFY(!second.isEmpty() && second != first);
        QCOMPARE(m_data->practiceLesson(m, day, first).value(u"note_id"_s).toString(), firstNote);
        QCOMPARE(m_data->practiceLesson(m, day, second).value(u"note_id"_s).toString(), secondNote);
        const QVariantList history = m_data->practiceHistory(m);
        QCOMPARE(history.size(), 2);
        QCOMPARE(history.at(0).toMap().value(u"entry_id"_s).toString(), second);
        QCOMPARE(history.at(0).toMap().value(u"of_day"_s).toInt(), 2);
        QCOMPARE(history.at(1).toMap().value(u"of_day"_s).toInt(), 1);
        QVERIFY(history.at(0).toMap().value(u"round"_s).toString() != history.at(1).toMap().value(u"round"_s).toString());
        // Opening the first again makes no third
        QCOMPARE(m_data->savePracticeLesson(lena, m, day, marks({ t }, { t }), firstNote, true, first), first);
        QCOMPARE(m_data->practiceHistory(m).size(), 2);
        // A day with one lesson carries no number
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, marks({}, {}), {}, true).isEmpty());
        for (const QVariant &v : m_data->practiceHistory(m))
            if (v.toMap().value(u"date"_s).toString() == u"2026-12-15"_s)
                QCOMPARE(v.toMap().value(u"of_day"_s).toInt(), 0);
    }

    void theHintWaitsForTheLesson()
    {
        // OP-61: prepared in the morning for today is no forgotten closing; from the lesson's
        // start on (15:00) it is. A lesson written down before its time counts at once
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        const QString day = u"2026-12-22"_s;
        const auto unclosed = [&] { return m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(); };
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, QString()));
        Clock::pretend(QDate(2026, 12, 22), QTime(9, 0));
        const QString morning = unclosed();
        Clock::pretend(QDate(2026, 12, 22), QTime(15, 0));
        const QString begun = unclosed();
        Clock::pretend(QDate(2026, 12, 23), QTime(9, 0));
        const QString nextMorning = unclosed();
        // An older one still open is pointed out also while today's waits
        Clock::pretend(QDate(2026, 12, 22), QTime(9, 0));
        const QString old = m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, marks({ t }, {}), {}, false);
        const QString earlier = unclosed();
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, marks({ t }, { t }), {}, true, old).isEmpty());
        const QString note = m_data->addNote(m, day, u"Heute früher"_s, false);
        QVERIFY(!m_data->savePracticeLesson(lena, m, day, marks({ t }, { t }), note, false).isEmpty());
        const QString written = unclosed();
        Clock::pretend(QDate());
        QCOMPARE(morning, QString());
        QCOMPARE(begun, day);
        QCOMPARE(nextMorning, day);
        QCOMPARE(earlier, u"2026-12-15"_s);
        QCOMPARE(written, day);
    }

    void preparationsShowTheChosenTasks()
    {
        // OP-58: the card of a preparation shows the chosen tasks with their open points, also
        // when nothing was written; what becomes of it depends on the day and on the closing
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString bars = m_practice->addPoint(menuett, u"Takt 1–8"_s);
        m_practice->addPoint(menuett, u"Bogen locker"_s);
        m_practice->addTask(card, lena, u"Etüde"_s);
        const QString day = u"2026-12-22"_s;
        const auto cards = [&](const QTime &time) {
            Clock::pretend(QDate(2026, 12, 22), time);
            const QVariantList out = m_data->practicePreparations(m);
            Clock::pretend(QDate());
            return out;
        };
        QVERIFY(cards(QTime(9, 0)).isEmpty());
        // Tasks only: a card of its own
        QVERIFY(m_data->savePracticePreparation(m, day, { menuett }, QString()));
        QVERIFY(m_practice->tickPoint(bars, u"2026-12-15"_s));
        QVariantList list = cards(QTime(9, 0));
        QCOMPARE(list.size(), 1);
        QVariantMap p = list.first().toMap();
        QCOMPARE(p.value(u"id"_s).toString(), QString());
        QCOMPARE(p.value(u"date"_s).toString(), day);
        QVERIFY(!p.value(u"entry"_s).toString().isEmpty());
        QCOMPARE(p.value(u"next"_s).toString(), u"lesson"_s);   // today, also before it begins
        QVERIFY(p.value(u"blocks"_s).toList().isEmpty());
        QVariantList tasks = p.value(u"tasks"_s).toList();
        QCOMPARE(tasks.size(), 1);
        QCOMPARE(tasks.first().toMap().value(u"title"_s).toString(), u"Menuett"_s);
        QCOMPARE(tasks.first().toMap().value(u"points"_s).toList().size(), 1);   // the open one
        // With text: one card, not two
        const QString plan = m_data->savePlan(m, QString(), day, u"Mutter fragen"_s, false, QString());
        QVERIFY(m_data->savePracticePreparation(m, day, { menuett }, plan));
        list = cards(QTime(9, 0));
        QCOMPARE(list.size(), 1);
        p = list.first().toMap();
        QCOMPARE(p.value(u"id"_s).toString(), plan);
        QCOMPARE(p.value(u"tasks"_s).toList().size(), 1);
        // Next week's is only prepared
        const QString later = m_data->savePlan(m, QString(), u"2026-12-29"_s, u"Vorspiel"_s, false, QString());
        list = cards(QTime(9, 0));
        QCOMPARE(list.size(), 2);
        QCOMPARE(list.at(1).toMap().value(u"id"_s).toString(), later);
        QCOMPARE(list.at(1).toMap().value(u"next"_s).toString(), QString());
        // Question 2, variant A: the lesson was closed without it – to the next lesson
        QVERIFY(!m_data->savePracticeLesson(lena, m, day, marks({ menuett }, { menuett }), {}, true).isEmpty());
        p = cards(QTime(16, 0)).first().toMap();
        QCOMPARE(p.value(u"id"_s).toString(), plan);
        QCOMPARE(p.value(u"next"_s).toString(), u"postpone"_s);
        // A saved lesson without text is no preparation any more: no card for it
        QVERIFY(m_data->deletePlan(plan, false) && m_data->deletePlan(later, false));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-29"_s, { menuett }, QString()));
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-29"_s, marks({ menuett }, { menuett }), {}, false).isEmpty());
        QVERIFY(cards(QTime(16, 0)).isEmpty());
    }

    void preparationBecomesALesson()
    {
        // OP-58, question 1, variant A: what is taken over goes below the note the lesson has; it
        // is used up, the rest is planned for the next lesson
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));   // the lesson of 15:00 has begun
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString day = u"2026-12-15"_s;
        const QString text = u"Mutter fragen\nVorspieltermin nennen"_s;
        const QString plan = m_data->savePlan(m, QString(), day, text, false, QString());
        const QString note = m_data->addNote(m, day, u"Bogenhaltung"_s, false);
        const QString joined = m_data->joinedNote(u"Bogenhaltung"_s, u"Mutter fragen"_s);
        QCOMPARE(joined, NoteFormat::joined(u"Bogenhaltung"_s, u"Mutter fragen"_s));
        const auto take = [&](const QString &loadedNote, const QString &loadedPlan) {
            return m_data->planIntoNote(plan, note, joined, u"Vorspieltermin nennen"_s, loadedPlan, loadedNote, false);
        };
        // The plan or the note deleted elsewhere: refused as a whole, nothing half done
        QVERIFY(m_store->remove(u"note"_s, note));
        QVERIFY(!take(u"Bogenhaltung"_s, text));
        QCOMPARE(stored(u"plan"_s, plan), text);
        const QString note2 = m_data->addNote(m, day, u"Bogenhaltung"_s, false);
        // The plan deleted, the plan or the note made private in part meanwhile: the same, and the
        // other row stays as it was
        const auto refused = [&](const QString &p) {
            return !m_data->planIntoNote(p, note2, joined, u"Vorspieltermin nennen"_s, text, u"Bogenhaltung"_s, false)
                   && stored(u"note"_s, note2) == u"Bogenhaltung"_s;
        };
        QVERIFY(m_store->update(u"plan"_s, plan, { { u"deleted"_s, 1 } }));
        const bool goneRefused = refused(plan);
        QVERIFY(m_store->update(u"plan"_s, plan, { { u"deleted"_s, 0 } }));
        NoteFormat::setPrivateRanges(true);
        const QString hidden = u"%%Mutter fragen%%\nVorspieltermin nennen"_s;
        QVERIFY(m_store->update(u"plan"_s, plan, { { u"content"_s, hidden } }));
        const bool planRefused = refused(plan) && stored(u"plan"_s, plan) == hidden;
        QVERIFY(m_store->update(u"plan"_s, plan, { { u"content"_s, text } }));
        QVERIFY(m_store->update(u"note"_s, note2, { { u"content"_s, u"%%Bogenhaltung%%"_s } }));
        const bool noteRefused = !m_data->planIntoNote(plan, note2, joined, u"Vorspieltermin nennen"_s, text, u"Bogenhaltung"_s, false)
                                 && stored(u"note"_s, note2) == u"%%Bogenhaltung%%"_s && stored(u"plan"_s, plan) == text;
        QVERIFY(m_store->update(u"note"_s, note2, { { u"content"_s, u"Bogenhaltung"_s } }));
        NoteFormat::setPrivateRanges(false);
        QVERIFY(goneRefused);
        QVERIFY(planRefused);
        QVERIFY(noteRefused);
        QVERIFY(m_data->planIntoNote(plan, note2, joined, u"Vorspieltermin nennen"_s, text, u"Bogenhaltung"_s, false));
        QCOMPARE(stored(u"note"_s, note2), joined);
        QCOMPARE(m_data->notes(m).size(), 1);
        const QVariantList plans = m_data->plans(m);
        QCOMPARE(plans.size(), 1);
        QCOMPARE(plans.first().toMap().value(u"content"_s).toString(), u"Vorspieltermin nennen"_s);
        QVERIFY(plans.first().toMap().value(u"date"_s).toString() > day);
        // All of it: the plan is gone
        const QString rest = plans.first().toMap().value(u"id"_s).toString();
        QVERIFY(m_data->planIntoNote(rest, note2, joined, QString(), u"Vorspieltermin nennen"_s, joined, false));
        QVERIFY(m_data->plans(m).isEmpty());
        // Another student's note is never written
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_data->addNote(other, day, u"Mia"_s, false);
        const QString again = m_data->savePlan(m, QString(), day, text, false, QString());
        QVERIFY(!m_data->planIntoNote(again, foreign, joined, QString(), text, u"Mia"_s, false));
        QCOMPARE(stored(u"note"_s, foreign), u"Mia"_s);
    }

    void preparationMovesWithItsTasks()
    {
        // "Auf nächste Stunde schieben" and "Verwerfen" for a preparation: text and prepared
        // lesson together; nothing stays behind that asks to be closed
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));   // the lesson of 15:00 has begun
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        const QString plan = m_data->savePlan(m, QString(), day, u"Mutter fragen"_s, false, QString());
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, plan));
        const QString next = m_data->postponePreparation(m, day, plan);
        QVERIFY(!next.isEmpty() && next > day);
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(), QString());
        QCOMPARE(m_data->plans(m).size(), 1);
        QCOMPARE(m_data->plans(m).first().toMap().value(u"date"_s).toString(), next);
        QCOMPARE(dueOn(m, next), QStringList { t });
        // Tasks only: the prepared lesson moves alone
        QVERIFY(m_data->deletePlan(plan, false));
        const QString after = m_data->postponePreparation(m, next, QString());
        QVERIFY(after > next);
        QCOMPARE(m_data->practicePreparations(m).size(), 1);
        QCOMPARE(m_data->practicePreparations(m).first().toMap().value(u"date"_s).toString(), after);
        // Discarded: text, prepared lesson and the marks the card showed
        QVERIFY(m_data->discardPreparation(m, after, QString()));
        QVERIFY(m_data->practicePreparations(m).isEmpty());
        QCOMPARE(dueOn(m, after), QStringList());
        QCOMPARE(dueOn(m, u"2099-01-06"_s), QStringList());
        // A lesson that is closed or written down is never moved or cancelled: only the text goes
        const QString note = m_data->addNote(m, u"2026-12-08"_s, u"Notiz"_s, false);
        const QString held = m_data->savePracticeLesson(lena, m, u"2026-12-08"_s, marks({ t }, {}), note, true);
        const QString text = m_data->savePlan(m, QString(), u"2026-12-08"_s, u"Rest"_s, false, QString());
        QVERIFY(m_data->postponePreparation(m, u"2026-12-08"_s, text) > u"2026-12-08"_s);
        QCOMPARE(m_practice->lesson(held).value(u"date"_s).toString(), u"2026-12-08"_s);
        QCOMPARE(m_practice->lesson(held).value(u"state"_s).toInt(), 1);
        QCOMPARE(m_data->practiceHistory(m).size(), 1);
    }

    void theGateHoldsWhileTheSyncWrites_data()
    {
        QTest::addColumn<QString>("what");
        QTest::addColumn<QString>("change");
        for (const QString &what : { u"updateNote"_s, u"savePlan"_s, u"finishPlan"_s, u"planToNote"_s, u"planToTasks"_s, u"planIntoNote"_s })
            for (const QString &change : { u"private"_s, u"gone"_s })
                QTest::newRow(qPrintable(what + u' ' + change)) << what << change;
    }

    void theGateHoldsWhileTheSyncWrites()
    {
        // The sync brings "Nur für mich", or that the text was deleted, from its own connection just
        // as the window saves. The gate and the write are one step: the save waits, and the gate
        // sees what came – not the state from before the wait (S1/S4, after review round 13)
        QFETCH(QString, what);
        QFETCH(QString, change);
        NoteFormat::setPrivateRanges(true);
        const auto back = qScopeGuard([] { NoteFormat::setPrivateRanges(false); });
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena), day = u"2026-12-15"_s, old = u"Vorspiel"_s;
        const QString plan = m_data->savePlan(m, QString(), day, old, false, QString());
        const QString note = m_data->addNote(m, day, old, false);
        QVERIFY(!plan.isEmpty() && !note.isEmpty());
        const QString entity = what == u"updateNote"_s ? u"note"_s : u"plan"_s, id = entity == u"note"_s ? note : plan;
        const QString hidden = u"%%Vorspiel, aber die Eltern trennen sich%%"_s;
        const QVariantMap fields = change == u"gone"_s ? QVariantMap { { u"deleted"_s, 1 } } : QVariantMap { { u"content"_s, hidden } };

        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            QString error;
            if (DatabaseTestAccess::openTestMode(other, m_dir.filePath(u"history.db"_s), &error)) {
                Store theirs(&other);
                theirs.beginBatch();
                const bool ok = theirs.applyRemote({ Change { u"0190a0b0-0000-7000-8000-0000000000d4"_s, 1,
                                                              HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 1000, 0), entity, id, fields } }) == 1;
                written.release();
                QThread::msleep(200);
                synced = theirs.endBatch(ok);
            } else {
                written.release();
            }
        }));
        sync->start();
        written.acquire();
        bool saved = true;
        if (what == u"updateNote"_s)
            saved = m_data->updateNote(note, day, u"Vorspiel üben"_s, false, old, false);
        else if (what == u"savePlan"_s)
            saved = !m_data->savePlan(m, plan, day, u"Vorspiel üben"_s, false, old).isEmpty();
        else if (what == u"finishPlan"_s)
            saved = m_data->finishPlan(plan, u"Vorspiel üben"_s, false, old);
        else if (what == u"planToNote"_s)
            saved = !m_data->planToNote(plan, old, QString(), false, old).isEmpty();
        else if (what == u"planToTasks"_s)
            saved = m_data->planToTasks(plan, old, QString(), false, QString(), old);
        else
            saved = m_data->planIntoNote(plan, note, old + u"\n\n"_s + old, QString(), old, old, false);
        QVERIFY(sync->wait());
        QVERIFY(synced);
        QVERIFY(!saved);
        // Nothing of the window was written, what came is there
        const QVariantMap row = m_store->get(entity, id);
        QCOMPARE(row.value(u"content"_s).toString(), change == u"gone"_s ? old : hidden);
        QCOMPARE(row.value(u"deleted"_s).toInt(), change == u"gone"_s ? 1 : 0);
        if (entity == u"plan"_s)
            QCOMPARE(stored(u"note"_s, note), old);
        QCOMPARE(m_data->notes(m).size(), what == u"updateNote"_s && change == u"gone"_s ? 0 : 1);
        QVERIFY(m_practice->tasks(m_practice->cardOf(m), lena).isEmpty());
        // The next save works as always
        QVERIFY(!m_data->addNote(m, u"2026-12-16"_s, u"Etüde"_s, false).isEmpty());
    }

    void aPointDeletedJustNowIsNotTicked()
    {
        // The sync brings that a point was deleted just as it is ticked: refused, not a tick on
        // something nobody sees (review round 14; tasks are not synced before phase 6)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString task = m_practice->addTask(m_practice->ensureCard(m), lena, u"Bourrée"_s), point = m_practice->addPoint(task, u"auswendig"_s);
        QVERIFY(!point.isEmpty());
        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            QString error;
            if (DatabaseTestAccess::openTestMode(other, m_dir.filePath(u"history.db"_s), &error)) {
                Store theirs(&other);
                theirs.beginBatch();
                const bool ok = theirs.applyRemote({ Change { u"0190a0b0-0000-7000-8000-0000000000d4"_s, 1,
                                                              HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 1000, 0), u"task_point"_s, point,
                                                              { { u"deleted"_s, 1 } } } }) == 1;
                written.release();
                QThread::msleep(200);
                synced = theirs.endBatch(ok);
            } else {
                written.release();
            }
        }));
        sync->start();
        written.acquire();
        const bool ticked = m_practice->tickPoint(point, u"2026-12-15"_s);
        QVERIFY(sync->wait());
        QVERIFY(synced);
        QVERIFY(!ticked);
        QCOMPARE(m_store->get(u"task_point"_s, point).value(u"deleted"_s).toInt(), 1);
        QCOMPARE(m_store->get(u"task_point"_s, point).value(u"done_on"_s).toString(), QString());
    }

    void anAdditionGoesToWhatIsThereNow_data()
    {
        QTest::addColumn<bool>("toNote");
        QTest::newRow("plan of the same day") << false;
        QTest::newRow("note of the same day") << true;
    }

    void anAdditionGoesToWhatIsThereNow()
    {
        // A new plan for a day that has one goes into it, a block goes into the note of the day. When
        // the sync brings more text for it at that moment, both are there afterwards (fresh check
        // after review round 13)
        QFETCH(bool, toNote);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena), day = u"2026-12-15"_s;
        const QString entity = toNote ? u"note"_s : u"plan"_s;
        const QString id = toNote ? m_data->addNote(m, day, u"Tonleiter"_s, false) : m_data->savePlan(m, QString(), day, u"Tonleiter"_s, false, QString());
        QVERIFY(!id.isEmpty());
        QSemaphore written;
        bool synced = false;
        std::unique_ptr<QThread> sync(QThread::create([&] {
            Database other;
            QString error;
            if (DatabaseTestAccess::openTestMode(other, m_dir.filePath(u"history.db"_s), &error)) {
                Store theirs(&other);
                theirs.beginBatch();
                const bool ok = theirs.applyRemote({ Change { u"0190a0b0-0000-7000-8000-0000000000d4"_s, 1,
                                                              HybridClock::make(QDateTime::currentMSecsSinceEpoch() + 1000, 0), entity, id,
                                                              { { u"content"_s, u"Tonleiter\nBogenhaltung"_s } } } }) == 1;
                written.release();
                QThread::msleep(200);
                synced = theirs.endBatch(ok);
            } else {
                written.release();
            }
        }));
        sync->start();
        written.acquire();
        const bool saved = toNote ? m_data->appendToNote(m, day, u"Etüde"_s, false) : m_data->savePlan(m, QString(), day, u"Etüde"_s, false, QString()) == id;
        QVERIFY(sync->wait());
        QVERIFY(synced && saved);
        for (const QString &part : { u"Tonleiter"_s, u"Bogenhaltung"_s, u"Etüde"_s })
            QVERIFY2(stored(entity, id).contains(part), qPrintable(stored(entity, id)));
    }

    void aPlanWithoutACard()
    {
        // The lesson card is made with the first task or lesson; a plan written before that (the
        // sample data, "Für die nächste Stunde planen") offers the same (pre-check, 22.12.2026)
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        const QString student = m_store->create(u"student"_s, { { u"forename"_s, u"Paul"_s }, { u"surname"_s, u"Beispiel"_s } });
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 },
                                                             { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s } });
        const QString m = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
                                                             { u"start_date"_s, u"2026-09-01"_s } });
        const QString day = u"2026-12-15"_s;
        const QString plan = m_data->savePlan(m, QString(), day, u"Vorspiel"_s, false, QString());
        QVERIFY(m_practice->cardOf(m).isEmpty());
        const QVariantMap card = m_data->practicePreparations(m).value(0).toMap();
        QCOMPARE(card.value(u"id"_s).toString(), plan);
        QVERIFY(card.contains(u"next"_s));
        QCOMPARE(card.value(u"next"_s).toString(), u"lesson"_s);
        QVERIFY(card.value(u"tasks"_s).toList().isEmpty());
        const QString next = m_data->postponePreparation(m, day, plan);
        QVERIFY(next > day);
        QCOMPARE(stored(u"plan"_s, plan), u"Vorspiel"_s);
        QVERIFY(m_data->discardPreparation(m, next, plan));
        QVERIFY(m_data->plans(m).isEmpty());
    }

    void movingAnOldPreparationKeepsLaterMarks()
    {
        // Prepared for the 1st, which did not take place; on the 8th a mark was added and one
        // taken back. Moving the old card brings neither back nor drops the new one
        Clock::pretend(QDate(2026, 12, 8), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString a = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString b = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString c = m_practice->addTask(card, lena, u"Lied"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-01"_s, { a, c }, QString()));
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-08"_s, marks({ a, b }, { a, c }), {}, true).isEmpty());
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-01"_s, QString()), u"2026-12-15"_s);
        QCOMPARE(dueOn(m, u"2026-12-15"_s), (QStringList { a, b }));
        QCOMPARE(dueOn(m, u"2026-12-08"_s), (QStringList { a, b }));
        // The same when the next lesson is there already
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-01"_s, { c }, QString(), QString(), QStringList {}));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), (QStringList { a, b, c }));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { a }, QString()));
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-01"_s, QString()), u"2026-12-15"_s);
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList { a });
    }

    void movingAPreparationToADayWithADiscardedOne()
    {
        // The preparation for the 15th was discarded, the one of the 8th is moved there: it keeps
        // its tasks – what was discarded was the other one (second look, 22.12.2026)
        Clock::pretend(QDate(2026, 12, 8), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { t }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { t }, QString()));
        QVERIFY(m_data->discardPreparation(m, u"2026-12-15"_s, QString()));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList());
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), u"2026-12-15"_s);
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList { t });
        QCOMPARE(m_data->practicePreparations(m).size(), 1);
    }

    void movingKeepsAMarkLeftByTheDiscardedOne()
    {
        // The discarded preparation of the 15th left the mark of a paused task (its card did not
        // show it). Moving the one of the 8th there keeps that mark too, on the day itself and in
        // the next lesson; what was discarded and is in neither stays away (review round 1, B2)
        Clock::pretend(QDate(2026, 12, 8), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString scale = m_practice->addTask(card, lena, u"Tonleiter"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { menuett }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { menuett, etude, scale }, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, etude, u"pause"_s, {}));
        QVERIFY(m_data->discardPreparation(m, u"2026-12-15"_s, QString()));
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), u"2026-12-15"_s);
        QVERIFY(m_data->setPracticeTaskState(m, etude, u"run"_s, {}));
        QCOMPARE(dueOn(m, u"2026-12-15"_s), (QStringList { menuett, etude }));
        QCOMPARE(dueOn(m, u"2026-12-22"_s), (QStringList { menuett, etude }));
    }

    void movingPastALessonWhereItWasTakenBack()
    {
        // A mark taken back in the preparation of the 15th (discarded afterwards) stays away when
        // the older one moves past it to the 22nd; one only discarded with that preparation goes
        // along: the card moved still shows it (review round 2 of PR #30)
        Clock::pretend(QDate(2026, 12, 8), QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { menuett, etude }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { etude }, QString()));   // menuett taken back
        QVERIFY(m_data->discardPreparation(m, u"2026-12-15"_s, QString()));                    // with the étude
        Clock::pretend(QDate(2026, 12, 15), QTime(20, 0));
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), u"2026-12-22"_s);
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { etude });
        QCOMPARE(dueOn(m, u"2026-12-29"_s), QStringList { etude });
        // The same into a lesson that is prepared already
        QString mia;
        const QString n = screenLesson(u"Mia"_s, &mia);
        const QString cardOfMia = m_practice->cardOf(n);
        const QString waltz = m_practice->addTask(cardOfMia, mia, u"Walzer"_s);
        const QString song = m_practice->addTask(cardOfMia, mia, u"Lied"_s);
        QVERIFY(m_data->savePracticePreparation(n, u"2026-12-08"_s, { waltz, song }, QString()));
        QVERIFY(m_data->savePracticePreparation(n, u"2026-12-15"_s, { waltz }, QString()));
        QVERIFY(m_data->savePracticePreparation(n, u"2026-12-22"_s, { waltz }, QString()));
        QVERIFY(m_data->discardPreparation(n, u"2026-12-15"_s, QString()));
        QCOMPARE(m_data->postponePreparation(n, u"2026-12-08"_s, QString()), u"2026-12-22"_s);
        QCOMPARE(dueOn(n, u"2026-12-22"_s), QStringList { waltz });
    }

    void aMovedMarkStandsInTheLessonsAfter()
    {
        // Three prepared lessons with the minuet; the 15th discarded, the 8th moved there: it
        // stands on the 15th, in the prepared lesson of the 22nd and after (review round 2). Taken
        // back on the 22nd before, it stays away from there on
        for (const bool takenBack : { false, true }) {
            Clock::pretend(QDate(2026, 12, 8), QTime(16, 0));
            QString lena;
            const QString m = screenLesson(takenBack ? u"Mia"_s : u"Lena"_s, &lena);
            const QString card = m_practice->cardOf(m);
            const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
            const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
            const QStringList third = takenBack ? QStringList { etude } : QStringList { menuett };
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { menuett }, QString()));
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { menuett }, QString()));
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, third, QString()));
            QVERIFY(m_data->discardPreparation(m, u"2026-12-15"_s, QString()));
            QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), u"2026-12-15"_s);
            QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList { menuett });
            QCOMPARE(dueOn(m, u"2026-12-22"_s), third);
            QCOMPARE(dueOn(m, u"2026-12-29"_s), third);
        }
    }

    void takenBackOutlastsADiscard()
    {
        // Three orders the random sequences found (seeds 92, 879 and 1065)
        const QStringList day { u"2026-12-01"_s, u"2026-12-08"_s, u"2026-12-15"_s, u"2026-12-22"_s };
        const auto begin = [&](const QString &name, QString *a, QString *b) {
            Clock::pretend(QDate(2026, 12, 1), QTime(9, 0));
            QString student;
            const QString m = screenLesson(name, &student);
            const QString card = m_practice->cardOf(m);
            *a = m_practice->addTask(card, student, u"Menuett"_s);
            *b = m_practice->addTask(card, student, u"Etüde"_s);
            return m;
        };
        QString a, b;
        // Discarded on the 8th, marked and taken back on the 15th: moved to the 8th it stands
        // there, not on the 15th
        const QString m = begin(u"Lena"_s, &a, &b);
        QVERIFY(m_data->savePracticePreparation(m, day.at(0), { a }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, day.at(1), { a, b }, QString()));
        QVERIFY(m_data->discardPreparation(m, day.at(1), QString()));
        QVERIFY(m_data->savePracticePreparation(m, day.at(2), { a, b }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, day.at(2), { b }, QString()));
        QCOMPARE(m_data->postponePreparation(m, day.at(0), QString()), day.at(1));
        QCOMPARE(dueOn(m, day.at(1)), QStringList { a });
        QCOMPARE(dueOn(m, day.at(2)), QStringList { b });
        // Taken back on the 8th, marked again on the 15th and discarded with it: the old card
        // moved past both does not bring it again
        const QString n = begin(u"Mia"_s, &a, &b);
        QVERIFY(m_data->savePracticePreparation(n, day.at(0), { a, b }, QString()));
        QVERIFY(m_data->savePracticePreparation(n, day.at(1), { b }, QString()));
        QVERIFY(m_data->savePracticePreparation(n, day.at(2), { a, b }, QString()));
        QVERIFY(m_data->discardPreparation(n, day.at(2), QString()));
        Clock::pretend(QDate(2026, 12, 8), QTime(20, 0));
        QCOMPARE(m_data->postponePreparation(n, day.at(0), QString()), day.at(2));
        QCOMPARE(dueOn(n, day.at(2)), QStringList { b });
        // Discarded on the 8th and again on the 15th: moved to the 8th it stands from there on
        const QString o = begin(u"Ida"_s, &a, &b);
        QVERIFY(m_data->savePracticePreparation(o, day.at(0), { a }, QString()));
        QVERIFY(m_data->savePracticePreparation(o, day.at(1), { a }, QString()));
        QVERIFY(m_data->discardPreparation(o, day.at(1), QString()));
        QVERIFY(m_data->savePracticePreparation(o, day.at(2), { a }, QString()));
        QVERIFY(m_data->discardPreparation(o, day.at(2), QString()));
        QCOMPARE(m_data->postponePreparation(o, day.at(0), QString()), day.at(1));
        QCOMPARE(dueOn(o, day.at(1)), QStringList { a });
        QCOMPARE(dueOn(o, day.at(3)), QStringList { a });
    }

    void takenBackBesideADiscardedOne()
    {
        // On the 15th a discarded preparation and an open one, where a mark of the 1st is taken
        // back. The card of the 1st moves past them; the open one is discarded or moved on: the
        // mark does not come back on any day (fresh check of round 2)
        for (const bool discard : { true, false }) {
            Clock::pretend(QDate(2026, 12, 1), QTime(9, 0));
            QString student;
            const QString m = screenLesson(discard ? u"Lena"_s : u"Mia"_s, &student);
            const QString card = m_practice->cardOf(m);
            const QString a = m_practice->addTask(card, student, u"Menuett"_s);
            const QString b = m_practice->addTask(card, student, u"Etüde"_s);
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { b }, QString()));
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { b }, QString()));
            QVERIFY(m_data->discardPreparation(m, u"2026-12-15"_s, QString()));
            QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), u"2026-12-15"_s);
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-01"_s, { a }, QString()));
            QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { b }, QString()));   // a taken back
            Clock::pretend(QDate(2026, 12, 15), QTime(20, 0));
            QCOMPARE(m_data->postponePreparation(m, u"2026-12-01"_s, QString()), u"2026-12-22"_s);
            QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { b });
            QVERIFY(discard ? m_data->discardPreparation(m, u"2026-12-15"_s, QString())
                            : m_data->postponePreparation(m, u"2026-12-15"_s, QString()) == u"2026-12-22"_s);
            for (const QString &day : { u"2026-12-15"_s, u"2026-12-22"_s, u"2026-12-29"_s })
                QVERIFY2(!dueOn(m, day).contains(a), qPrintable(day));
        }
    }

    void theNewestDecisionOfADayOutlastsItsClosing()
    {
        // Two open lessons on a day (from two devices): taken back in the first, then marked in
        // the second. Closing the second puts it before the first; the mark still stands
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { t }, QString()));
        const QString first = u"11111111-1111-4111-8111-111111111111"_s;
        const QString second = u"eeeeeeee-eeee-4eee-8eee-eeeeeeeeeeee"_s;
        for (const QString &id : { first, second })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, day }, { u"state"_s, 0 } }), id);
        QVERIFY(m_data->savePracticePreparation(m, day, {}, QString(), first));
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, QString(), second));
        QCOMPARE(dueOn(m, day, first), QStringList { t });   // the newest decision counts for the whole day
        QCOMPARE(m_data->savePracticeLesson(lena, m, day, marks({ t }, { t }), {}, true, second), second);
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { t });
    }

    void movingIntoAClosedLesson()
    {
        // The preparation of the 15th was discarded, the lesson of the 15th closed before it
        // begins; the older card moves there ("next lesson" is today): what it shows is not lost,
        // it stands from there on (review round 3)
        Clock::pretend(QDate(2026, 12, 15), QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { t }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, QString()));
        QVERIFY(m_data->discardPreparation(m, day, QString()));
        QVERIFY(!m_data->savePracticeLesson(lena, m, day, marks({}, {}), {}, true).isEmpty());
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), day);
        QCOMPARE(dueOn(m, day), QStringList { t });
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { t });
    }

    void twoOpenLessonsOfADay()
    {
        // From two devices. One that is closed goes on showing what it showed, one that moves takes
        // nothing from the other; where they say the opposite, the last word counts (review round 3)
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        const QString first = u"11111111-1111-4111-8111-111111111111"_s;
        const QString second = u"eeeeeeee-eeee-4eee-8eee-eeeeeeeeeeee"_s;
        for (const QString &id : { first, second })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, day }, { u"state"_s, 0 } }), id);
        // Taken back in the first; the second only follows it, and still does when it is closed
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { t }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, day, {}, QString(), first));
        QCOMPARE(dueOn(m, day, second), QStringList());
        QVERIFY(!m_practice->closeLesson(second, at(day)).isEmpty());
        QCOMPARE(dueOn(m, day, second), QStringList());
        QCOMPARE(dueOn(m, day, first), QStringList());
        // Marked in the first; the second shows it too, closed as well
        const QString later = u"2026-12-16"_s;
        const QString third = u"22222222-2222-4222-8222-222222222222"_s;
        const QString fourth = u"dddddddd-dddd-4ddd-8ddd-dddddddddddd"_s;
        for (const QString &id : { third, fourth })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, later }, { u"state"_s, 0 } }), id);
        QVERIFY(m_data->savePracticePreparation(m, later, { t }, QString(), third));
        QVERIFY(!m_practice->closeLesson(fourth, at(later)).isEmpty());
        QCOMPARE(dueOn(m, later, fourth), QStringList { t });
        QCOMPARE(dueOn(m, later, third), QStringList { t });
        // Marked in one, taken back in the other, both arrived by sync: the other moves on. A task
        // that stood before that day, and one that did not
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString last = u"2026-12-17"_s;
        const QString fifth = u"33333333-3333-4333-8333-333333333333"_s;
        const QString sixth = u"cccccccc-cccc-4ccc-8ccc-cccccccccccc"_s;
        for (const auto &[id, change] : { std::pair(fifth, u"set"_s), std::pair(sixth, u"taken"_s) })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, last }, { u"state"_s, 0 },
                                                          { u"dran"_s, u"{\"%1\":[\"%2\",\"%3\"]}"_s.arg(change, t, etude) } }), id);
        QVERIFY(m_practice->moveLesson(sixth, u"2026-12-22"_s));
        QCOMPARE(dueOn(m, last, fifth), (QStringList { t, etude }));
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList());
        // … or it is closed: what counted after that day counts still, both ways
        for (const bool standsAfter : { false, true }) {
            const QString date = standsAfter ? u"2027-01-12"_s : u"2027-01-05"_s;
            const QString one = standsAfter ? u"44444444-4444-4444-8444-444444444444"_s : u"55555555-5555-4555-8555-555555555555"_s;
            const QString two = standsAfter ? u"bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb"_s : u"aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa"_s;
            for (const auto &[id, change] : { std::pair(one, standsAfter ? u"taken"_s : u"set"_s), std::pair(two, standsAfter ? u"set"_s : u"taken"_s) })
                QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, date }, { u"state"_s, 0 },
                                                              { u"dran"_s, u"{\"%1\":[\"%2\"]}"_s.arg(change, t) } }), id);
            const QString next = standsAfter ? u"2027-01-13"_s : u"2027-01-06"_s;
            const QStringList before = dueOn(m, next);
            QCOMPARE(before, standsAfter ? QStringList { t } : QStringList());
            QVERIFY(!m_practice->closeLesson(two, at(date)).isEmpty());
            QCOMPARE(dueOn(m, next), before);
        }
    }

    void closedByAClockThatIsBehind()
    {
        // The other device's clock is ahead: its lesson of the day was closed "later" than this
        // one is now. This one showed the mark because of it and goes on showing it (review round 4)
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        const QString here = u"11111111-1111-4111-8111-111111111111"_s;
        const QString there = u"eeeeeeee-eeee-4eee-8eee-eeeeeeeeeeee"_s;
        for (const QString &id : { here, there })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, day }, { u"state"_s, 0 } }), id);
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, QString(), there));
        const QDateTime now = at(day);
        for (const auto &[lesson, time] : { std::pair(there, now.addSecs(3600)), std::pair(here, now) }) {
            QVERIFY(!m_practice->closeLesson(lesson, time).isEmpty());
            QCOMPARE(dueOn(m, day, here), QStringList { t });
            QCOMPARE(dueOn(m, day, there), QStringList { t });
        }
        // A correction has a time of its own and does not move the lesson
        QVERIFY(m_practice->setTaskTitle(t, u"Menuett in G"_s));
        QVERIFY(!m_practice->correct(lena, card, now.addSecs(60), {}).isEmpty());
        QCOMPARE(m_data->practiceLesson(m, day).value(u"entry_id"_s).toString(), here);   // the one closed last
        QCOMPARE(dueOn(m, day, here), QStringList { t });
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { t });
    }

    void discardingBesideAClosedLesson()
    {
        // The day's lesson is closed and marked a task; another one prepared on that day (from
        // another device) is discarded with it: the closed one does not bring it back
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        QVERIFY(!m_data->savePracticeLesson(lena, m, day, marks({ t }, {}), {}, true).isEmpty());
        QVERIFY(!m_store->create(u"lesson_entry"_s, { { u"card_id"_s, card }, { u"date"_s, day }, { u"state"_s, 0 },
                                                      { u"preparation"_s, u"prepared"_s } }).isEmpty());
        QCOMPARE(dueOn(m, day), QStringList { t });
        QVERIFY(m_data->discardPreparation(m, day, QString()));
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList());
    }

    void aLessonBetweenKeepsItsMarks()
    {
        // The card of the 8th moves past the lesson of the 15th: there it is still due
        Clock::pretend(QDate(2026, 12, 8), QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-08"_s, { t }, QString()));
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, marks({ t }, { t }), {}, true).isEmpty());
        QCOMPARE(m_data->postponePreparation(m, u"2026-12-08"_s, QString()), u"2026-12-22"_s);
        QCOMPARE(dueOn(m, u"2026-12-15"_s), QStringList { t });
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { t });
        // Two lessons on that day, taken back in the second: the first one still shows it
        QString mia;
        Clock::pretend(QDate(2026, 12, 8), QTime(9, 0));
        const QString n = screenLesson(u"Mia"_s, &mia);
        const QString w = m_practice->addTask(m_practice->cardOf(n), mia, u"Walzer"_s);
        QVERIFY(m_data->savePracticePreparation(n, u"2026-12-08"_s, { w }, QString()));
        Clock::pretend(QDate(2026, 12, 15), QTime(16, 0));
        const QString first = m_data->savePracticeLesson(mia, n, u"2026-12-15"_s, marks({ w }, { w }), {}, true);
        Clock::pretend(QDate(2026, 12, 15), QTime(17, 0));
        const QString second = m_data->savePracticeLesson(mia, n, u"2026-12-15"_s, marks({}, { w }), {}, true, u"new"_s);
        QVERIFY(!first.isEmpty() && !second.isEmpty() && first != second);
        QCOMPARE(m_data->postponePreparation(n, u"2026-12-08"_s, QString()), u"2026-12-22"_s);
        QCOMPARE(dueOn(n, u"2026-12-15"_s, first), QStringList { w });
        QCOMPARE(dueOn(n, u"2026-12-15"_s, second), QStringList());
        QCOMPARE(dueOn(n, u"2026-12-22"_s), QStringList());
    }

    void marksOfTheVersionBefore()
    {
        // Until round 2 of PR #30 a lesson held its whole list. The same marks stand, and the
        // next change on the card writes them in the new form
        Clock::pretend(QDate(2026, 12, 1), QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString a = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString b = m_practice->addTask(card, lena, u"Etüde"_s);
        const auto lesson = [&](const QString &day, const QString &list) {
            return m_store->create(u"lesson_entry"_s, { { u"card_id"_s, card }, { u"date"_s, day }, { u"state"_s, 0 }, { u"dran"_s, list } });
        };
        const QString first = lesson(u"2026-12-01"_s, u"[\"%1\",\"%2\"]"_s.arg(a, b));
        const QString second = lesson(u"2026-12-08"_s, u"[\"%1\"]"_s.arg(b));
        lesson(u"2026-12-15"_s, QString());
        lesson(u"2026-12-22"_s, u"[]"_s);
        const auto all = [&] {
            QList<QStringList> out;
            for (const QString &day : { u"2026-12-01"_s, u"2026-12-08"_s, u"2026-12-15"_s, u"2026-12-22"_s, u"2026-12-29"_s })
                out << dueOn(m, day);
            return out;
        };
        QCOMPARE(all(), (QList<QStringList> { { a, b }, { b }, { b }, {}, {} }));
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-15"_s, { a, b }, QString()));
        QCOMPARE(all(), (QList<QStringList> { { a, b }, { b }, { a, b }, { a }, { a } }));
        for (const QString &id : { first, second })
            QVERIFY(m_store->get(u"lesson_entry"_s, id).value(u"dran"_s).toString().startsWith(u'{'));
    }

    void marksInAnyOrder_data()
    {
        QTest::addColumn<int>("seed");
        const int many = qEnvironmentVariableIntValue("QUPIL_SEEDS");   // more of them by hand
        for (int seed = 1; seed <= qMax(60, many); ++seed)
            QTest::addRow("%d", seed) << seed;
    }

    void marksInAnyOrder()
    {
        // Any order of preparing, pausing, holding, discarding and moving (review rounds 1 and 2
        // each found one that failed). The test keeps its own record: which marks stand on which
        // lesson day, and on which day one was taken back by hand
        QFETCH(int, seed);
        QRandomGenerator dice(seed);
        const QDate start(2026, 12, 1);
        Clock::pretend(start, QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        QStringList tasks;
        for (const QString &title : { u"A"_s, u"B"_s, u"C"_s })
            tasks << m_practice->addTask(card, lena, title);
        constexpr int kDays = 12;
        const auto day = [&](int i) { return start.addDays(7 * i).toString(Qt::ISODate); };
        const auto index = [&](const QString &d) { return int(start.daysTo(QDate::fromString(d, Qt::ISODate)) / 7); };
        const auto set = [](const QStringList &l) { return QSet<QString>(l.begin(), l.end()); };
        const auto standing = [&] {
            QList<QSet<QString>> out;
            for (int i = 0; i < kDays; ++i)
                out << set(dueOn(m, day(i)));
            return out;
        };
        QSet<QString> paused;
        // By hand, on which day in which lessons; void where the mark is set again before it
        QHash<QString, QHash<int, QSet<QString>>> takenOn;
        const auto lessonsOn = [&](int i) {   // in their order: discarded, closed, open
            QStringList ids;
            QSqlQuery q(m_store->database()->connection());
            if (q.exec(u"SELECT id FROM lesson_entry WHERE deleted = 0 AND date = '%1' ORDER BY state = 0, state = 1, id"_s.arg(day(i))))
                while (q.next())
                    ids << q.value(0).toString();
            return ids;
        };
        QStringList story;
        int now = 0;
        for (int step = 0; step < 24; ++step) {
            Clock::pretend(Clock::today(), Clock::now().time().addSecs(60));   // two closings never at the same time
            const QList<QSet<QString>> before = standing();
            QList<QSet<QString>> want = before;
            int uncheckedFrom = kDays, uncheckedTo = kDays;   // days a card left: no lesson there
            const int d = now + int(dice.bounded(qMin(4, kDays - 2 - now)));
            const int what = int(dice.bounded(10));
            if (what < 4) {   // prepare a day, or hold the lesson of today
                QStringList due;
                for (const QString &t : std::as_const(tasks))
                    if (paused.contains(t) ? before.at(d).contains(t) : dice.bounded(2) == 1)
                        due << t;
                const bool hold = what == 3 && d == now;
                bool done = false;   // refused: nothing may have changed
                story << u"%1 %2: %3"_s.arg(hold ? u"hold"_s : u"prepare"_s, day(d), due.join(u' '));
                const QStringList base(before.at(d).begin(), before.at(d).end());
                if (hold) {
                    // A second lesson of the day where the first is closed (OP-59)
                    const bool again = m_data->practiceLesson(m, day(d)).value(u"closed"_s).toBool();
                    done = !m_data->savePracticeLesson(lena, m, day(d), marks(due, base), {}, dice.bounded(2) == 1, again ? u"new"_s : QString()).isEmpty();
                } else {
                    done = m_data->savePracticePreparation(m, day(d), due, QString(), QString(), base);
                }
                for (const QString &t : std::as_const(tasks)) {
                    const bool was = before.at(d).contains(t), is = due.contains(t);
                    if (was == is || !done)
                        continue;
                    for (int i = d; i < kDays; ++i) {
                        is ? void(want[i].insert(t)) : void(want[i].remove(t));
                        takenOn[t].remove(i);
                    }
                    if (!is)
                        takenOn[t][d].insert(m_data->practiceLesson(m, day(d)).value(u"entry_id"_s).toString());
                }
            } else if (what < 6) {   // pause or go on
                const QString t = tasks.at(int(dice.bounded(int(tasks.size()))));
                const bool pause = !paused.contains(t);
                story << (pause ? u"pause "_s : u"run "_s) + t;
                QVERIFY(m_data->setPracticeTaskState(m, t, pause ? u"pause"_s : u"run"_s, {}));
                pause ? void(paused.insert(t)) : void(paused.remove(t));
            } else if (what < 9) {
                // A card there is: discard or move it
                const QVariantList cards = m_data->practicePreparations(m);
                if (cards.isEmpty())
                    continue;
                const QString from = cards.at(int(dice.bounded(int(cards.size())))).toMap().value(u"date"_s).toString();
                const int f = index(from);
                if (what == 6) {
                    story << u"discard "_s + from;
                    QVERIFY(m_data->discardPreparation(m, from, QString()));
                    for (int i = f; i < kDays; ++i)
                        want[i] -= before.at(f) - paused;
                } else {
                    const QString moving = m_data->practiceLesson(m, from).value(u"entry_id"_s).toString();
                    const QString next = m_data->nextLessonDate(m, from);
                    const bool there = !m_data->practiceLesson(m, next).value(u"entry_id"_s).toString().isEmpty();
                    const QString to = m_data->postponePreparation(m, from, QString());
                    story << u"move %1 to %2"_s.arg(from, to);
                    const int t = index(to);
                    QVERIFY2(!to.isEmpty(), qPrintable(story.join(u'\n')));   // the lesson has no end: always possible
                    if (t >= kDays)
                        return;
                    // What the card shows is on the new day, unless taken back by hand on the way;
                    // it stands on from there until it was. Nothing else changes
                    for (const QString &id : before.at(f)) {
                        bool away = before.at(t).contains(id);
                        for (int i = f + 1; i <= t && !away; ++i)
                            away = takenOn[id].contains(i);
                        for (int i = t; i < kDays && !away; ++i) {
                            away = i > t && takenOn[id].contains(i);
                            if (!away)
                                want[i].insert(id);
                        }
                    }
                    // On the days it left, what was there without it counts. What it took back goes
                    // with it, or stays with the next lesson on the way (a card that joined a
                    // lesson stays, cancelled, where it was)
                    uncheckedFrom = f;
                    int keeper = f + 1;
                    while (keeper < t && lessonsOn(keeper).isEmpty())
                        ++keeper;
                    uncheckedTo = there ? f : keeper;
                    for (const QString &id : std::as_const(tasks)) {
                        if (there || !takenOn[id].value(f).contains(moving))
                            continue;
                        takenOn[id][f].remove(moving);
                        if (takenOn[id][f].isEmpty())
                            takenOn[id].remove(f);
                        if (!before.at(keeper).contains(id))
                            takenOn[id][keeper].insert(keeper == t ? moving : lessonsOn(keeper).first());
                    }
                }
            } else if (now < kDays - 5) {
                ++now;
                story << u"it is "_s + day(now);
                Clock::pretend(QDate::fromString(day(now), Qt::ISODate), QTime(dice.bounded(2) == 1 ? 9 : 20, 0));
            }
            const QList<QSet<QString>> after = standing();
            for (int i = 0; i < kDays; ++i) {
                if (i >= uncheckedFrom && i < uncheckedTo)
                    continue;
                const auto names = [&](const QSet<QString> &ids) {
                    QString out;
                    for (int k = 0; k < tasks.size(); ++k)
                        if (ids.contains(tasks.at(k)))
                            out += QChar(u'A' + k);
                    return out;
                };
                if (after.at(i) != want.at(i)) {
                    QString told = story.join(u'\n');
                    for (int k = 0; k < tasks.size(); ++k)
                        told.replace(tasks.at(k), QString(QChar(u'A' + k)));
                    QFAIL(qPrintable(u"%1\n%2 has %3, expected %4"_s.arg(told, day(i), names(after.at(i)), names(want.at(i)))));
                }
            }
        }
    }

    void severalDiscardedOnesOnOneDay()
    {
        // Two discarded preparations on one day must not disagree about a mark, whichever of them
        // is the older entry (fresh check of round 1): what was taken back last stays away, what
        // was left last stays
        Clock::pretend(QDate(2026, 12, 8), QTime(16, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString first = u"2026-12-08"_s, second = u"2026-12-15"_s, third = u"2026-12-22"_s;
        // The older entry (the 8th) comes to the 15th, where a younger one was discarded and left
        // the paused étude; running again, everything of the older one is discarded too
        QVERIFY(m_data->savePracticePreparation(m, first, { menuett }, QString()));
        QVERIFY(m_data->savePracticePreparation(m, second, { menuett, etude }, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, etude, u"pause"_s, {}));
        QVERIFY(m_data->discardPreparation(m, second, QString()));
        QCOMPARE(m_data->postponePreparation(m, first, QString()), second);
        QVERIFY(m_data->setPracticeTaskState(m, etude, u"run"_s, {}));
        QCOMPARE(dueOn(m, second), (QStringList { menuett, etude }));
        QVERIFY(m_data->discardPreparation(m, second, QString()));
        QCOMPARE(dueOn(m, second), QStringList());
        QCOMPARE(dueOn(m, third), QStringList());
        // The other way round: the older one goes on to a lesson already there, its marks stand
        QString mia;
        const QString n = screenLesson(u"Mia"_s, &mia);
        const QString cardOfMia = m_practice->cardOf(n);
        const QString waltz = m_practice->addTask(cardOfMia, mia, u"Walzer"_s);
        QVERIFY(m_data->savePracticePreparation(n, first, { waltz }, QString()));
        QVERIFY(m_data->savePracticePreparation(n, second, { waltz }, QString()));
        QVERIFY(m_data->discardPreparation(n, second, QString()));
        QCOMPARE(m_data->postponePreparation(n, first, QString()), second);
        QVERIFY(!m_practice->addLesson(cardOfMia, third).isEmpty());
        QCOMPARE(m_data->postponePreparation(n, second, QString()), third);
        QCOMPARE(dueOn(n, third), QStringList { waltz });
    }

    void aMovedPreparationLeavesNoOldMarkBehind()
    {
        // On the 15th a discarded one left the étude; in the open preparation of that day it is
        // taken back, then all of it moves on. A lesson on the 15th after all has not got it
        // back (second look, round 1)
        Clock::pretend(QDate(2026, 12, 15), QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString menuett = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString day = u"2026-12-15"_s;
        QVERIFY(m_data->savePracticePreparation(m, day, { menuett, etude }, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, etude, u"pause"_s, {}));
        QVERIFY(m_data->discardPreparation(m, day, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, etude, u"run"_s, {}));
        QCOMPARE(dueOn(m, day), QStringList { etude });
        QVERIFY(m_data->savePracticePreparation(m, day, { menuett }, QString()));
        QCOMPARE(m_data->postponePreparation(m, day, QString()), u"2026-12-22"_s);
        QCOMPARE(dueOn(m, u"2026-12-22"_s), QStringList { menuett });
        QVERIFY(!dueOn(m, day).contains(etude));
    }

    void theNewestClosedLessonOfTheDay()
    {
        // Two closed lessons on one day: the day's lesson is the one closed last, whatever the
        // ids say (OP-59; review round 1 of PR #30)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        QVERIFY(!m_practice->addTask(card, lena, u"Menuett"_s).isEmpty());
        for (const bool backwards : { false, true }) {
            const QString day = backwards ? u"2026-12-22"_s : u"2026-12-15"_s;
            QStringList two { m_practice->addLesson(card, day), m_practice->addLesson(card, day) };
            std::sort(two.begin(), two.end());
            if (backwards)
                two.swapItemsAt(0, 1);
            QVERIFY(!m_practice->closeLesson(two.first(), QDateTime(QDate(2026, 12, 22), QTime(15, 0))).isEmpty());
            QVERIFY(!m_practice->closeLesson(two.last(), QDateTime(QDate(2026, 12, 22), QTime(16, 0))).isEmpty());
            QCOMPARE(m_data->practiceLesson(m, day).value(u"entry_id"_s).toString(), two.last());
        }
    }

    void preparingALessonSavedForLater()
    {
        // Saved for a later day in the lesson window without a note, then prepared: nothing was
        // held there yet, so it is a preparation with its card
        Clock::pretend(QDate(2026, 12, 15), QTime(9, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        const QString later = u"2026-12-22"_s;
        const QString entry = m_data->savePracticeLesson(lena, m, later, marks({}, {}), {}, false);
        QVERIFY(m_data->savePracticePreparation(m, later, { t }, QString(), entry));
        QCOMPARE(m_data->practicePreparations(m).size(), 1);
        // With a note it is a lesson written down, whatever its day
        const QString note = m_data->addNote(m, u"2026-12-29"_s, u"Notiz"_s, false);
        const QString written = m_data->savePracticeLesson(lena, m, u"2026-12-29"_s, marks({ t }, { t }), note, false);
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-29"_s, { t }, QString(), written));
        QCOMPARE(m_data->practicePreparations(m).size(), 1);
    }

    void aWrittenLessonIsNoPreparation()
    {
        // Saved in the lesson window without a note, then "Vorbereiten" of the same day saved: it
        // stays a lesson written down – neither moved nor cancelled, still pointed out
        Clock::pretend(QDate(2026, 12, 15), QTime(14, 0));
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        const QString plan = m_data->savePlan(m, QString(), day, u"Vorspiel"_s, false, QString());
        const QString entry = m_data->savePracticeLesson(lena, m, day, marks({ t }, {}), {}, false);
        const QVariantMap prepare { { u"prepare"_s, true }, { u"tasks"_s, QVariantList() } };
        QCOMPARE(m_data->savePracticeLesson(lena, m, day, prepare, {}, false), entry);
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, plan, entry));
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosed"_s).toString(), day);
        QVERIFY(!m_data->postponePreparation(m, day, plan).isEmpty());
        QCOMPARE(m_practice->lesson(entry).value(u"date"_s).toString(), day);
        // Its marks stay, and the question before it says nothing else (OP-87)
        QVERIFY(!m_data->discardClearsMarks(m, day));
        QVERIFY(m_data->discardPreparation(m, day, QString()));
        QCOMPARE(m_practice->lesson(entry).value(u"state"_s).toInt(), 0);
        QCOMPARE(dueOn(m, day), QStringList { t });
        // Prepared first (the window saves the tasks, then the marks): a preparation
        const QString later = m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, prepare, {}, false);
        QVERIFY(m_data->practiceLesson(m, u"2026-12-22"_s).value(u"prepared"_s).toBool());
        QVERIFY(!m_data->practiceLesson(m, day).value(u"prepared"_s).toBool());
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, { t }, QString(), later));
        QCOMPARE(m_data->practicePreparations(m).size(), 1);
        QVERIFY(m_data->discardClearsMarks(m, u"2026-12-22"_s));
    }

    void discardingKeepsWhatTheCardDoesNotShow()
    {
        // The mark of a paused task is not on the card: discarding leaves it
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString shown = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString paused = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString day = u"2099-01-06"_s;
        QVERIFY(m_data->savePracticePreparation(m, day, { shown, paused }, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, paused, u"pause"_s, {}));
        QCOMPARE(m_data->practicePreparations(m).first().toMap().value(u"tasks"_s).toList().size(), 1);
        QVERIFY(m_data->discardPreparation(m, day, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, paused, u"run"_s, {}));
        QCOMPARE(dueOn(m, u"2099-01-13"_s), QStringList { paused });
    }

    void joinedNoteKeepsTheNote()
    {
        // Below the note, which stays as it was written: its empty lines and its lines
        QCOMPARE(m_data->joinedNote(QString(), u"Neu"_s), u"Neu"_s);
        QCOMPARE(m_data->joinedNote(u"A"_s, u"Neu"_s), u"A\nNeu"_s);
        QCOMPARE(m_data->joinedNote(u"A\n\nB"_s, u"Neu"_s), u"A\n\nB\n\nNeu"_s);
        QCOMPARE(m_data->joinedNote(u"A\n\nB"_s, u"Neu 1\nNeu 2"_s), u"A\n\nB\n\nNeu 1\n\nNeu 2"_s);
        QCOMPARE(m_data->joinedNote(u"Kopf\nZeile"_s, u"Neu"_s), u"Kopf\nZeile\nNeu"_s);
        const QString block = u"**Technik**\nBogen"_s;
        QCOMPARE(m_data->joinedNote(block, u"Neu"_s), block + u"\n\nNeu"_s);   // not a line of that block
        QCOMPARE(m_data->joinedNote(u"A\n\nB"_s, block), u"A\n\nB\n\n"_s + block);
        // Plain lines and a block: an empty line between the lines, else they would fold away
        QCOMPARE(m_data->joinedNote(u"A\nB"_s, block), u"A\n\nB\n\n"_s + block);
    }

    void preparationOfAnotherOrAnEndedLesson()
    {
        // Moving and discarding take only the student's own plan and nothing through an ended
        // lesson, nor to a day the student no longer comes
        Clock::pretend(QDate(2026, 12, 15), QTime(9, 0));
        QString lena, mia;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Menuett"_s);
        const QString day = u"2026-12-15"_s;
        const QString foreign = m_data->savePlan(other, QString(), day, u"Mia"_s, false, QString());
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, QString()));
        QVERIFY(m_data->postponePreparation(m, day, foreign).isEmpty());
        QVERIFY(!m_data->discardPreparation(m, day, foreign));
        QCOMPARE(m_data->plans(other).first().toMap().value(u"date"_s).toString(), day);
        QCOMPARE(m_data->practicePreparations(m).size(), 1);
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2026-12-20"_s } }));
        QVERIFY(m_data->postponePreparation(m, day, QString()).isEmpty());   // the 22nd: no longer
        QCOMPARE(dueOn(m, day), QStringList { t });
        Clock::pretend(QDate(2026, 12, 21), QTime(9, 0));
        QVERIFY(!m_data->discardPreparation(m, day, QString()));
        QCOMPARE(dueOn(m, day), QStringList { t });
        // A text left over there can still be thrown away, nothing else changes
        const QString left = m_data->savePlan(m, QString(), day, u"Rest"_s, false, QString());
        QVERIFY(m_data->discardPreparation(m, day, left));
        QVERIFY(m_data->plans(m).isEmpty());
        QCOMPARE(dueOn(m, day), QStringList { t });
        Clock::pretend(QDate());
    }

    void correctionAndChoiceFromTheScreen()
    {
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        hold(card, u"2026-11-04"_s);
        const QString forgotten = m_practice->addPoint(t, u"Auftakt zählen"_s);
        const QString mine = m_practice->addPoint(t, u"Nur für mich"_s, true);
        const QString later = m_practice->addTask(card, mia, u"Gigue"_s);
        // What a correction can add: the public points and tasks the lesson did not give
        QStringList offered;
        for (const QVariant &v : m_data->practiceCorrectionCandidates(m))
            offered << v.toMap().value(u"id"_s).toString();
        QVERIFY(offered.contains(forgotten) && offered.contains(later));
        const QString laterPoint = m_practice->addPoint(later, u"Takt 1–4"_s);
        for (const QVariant &v : m_data->practiceCorrectionCandidates(m))
            if (v.toMap().value(u"id"_s).toString() == laterPoint) {
                QCOMPARE(v.toMap().value(u"task_id"_s).toString(), later);
                QVERIFY(v.toMap().value(u"new_task"_s).toBool());
            } else if (v.toMap().value(u"id"_s).toString() == forgotten) {
                QVERIFY(!v.toMap().value(u"new_task"_s).toBool());
            }
        QVERIFY(!offered.contains(mine) && !offered.contains(t));
        const QString corrected = m_data->correctPracticeLesson(mia, m, { forgotten });
        QVERIFY(!corrected.isEmpty());
        QVERIFY(!m_data->practiceHistory(m).value(0).toMap().value(u"corrected_at"_s).toString().isEmpty());
        QVERIFY(m_data->practiceConflict(m).isEmpty());
        QVERIFY(m_data->correctPracticeLesson(u"someone"_s, m, {}).isEmpty());
    }

    void privateTextNeverLeavesWithTheHomework()
    {
        // The homework message (sent from the device) leaves out what is "Nur für mich" (D-35;
        // the mark-up is read in test mode only)
        NoteFormat::setPrivateRanges(true);
        const QString text = m_data->homeworkText(u"Tonleiter G-Dur. %%Mutter wirkt überlastet.%% Etüde Nr. 3"_s, u"2026-12-15"_s);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(text.contains(u"Tonleiter G-Dur. Etüde Nr. 3"_s));
        QVERIFY(!text.contains(u"Mutter"_s));
        // Real notes: an old "%%" is text
        QVERIFY(m_data->homeworkText(u"Rabatt 20%% heute"_s, u"2026-12-15"_s).contains(u"Rabatt 20%% heute"_s));
    }

    void wholeNoteOnlyForMe()
    {
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString note = m_data->addNote(m, u"2026-12-15"_s, u"Gespräch mit der Mutter"_s, false);
        QVERIFY(m_data->setNoteVisibility(m, note, true));
        QCOMPARE(m_store->get(u"note"_s, note).value(u"visibility"_s).toInt(), 1);
        m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, note, true);
        QVERIFY(m_data->practiceHistory(m).value(0).toMap().value(u"note"_s).toMap().value(u"private"_s).toBool());
        QVERIFY(m_data->setNoteVisibility(m, note, false));
        QCOMPARE(m_store->get(u"note"_s, note).value(u"visibility"_s).toInt(), 0);
        QVERIFY(!m_data->setNoteVisibility(m, u"unknown"_s, true));
    }

    void privateNotesAreKeptInTheArchive()
    {
        // Archive and delete (S1): the archive keeps everything; only the student's PDF leaves
        // out what is "Nur für mich" (review phase 3)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString whole = m_data->addNote(m, u"2026-12-08"_s, u"Gespräch mit der Mutter"_s, false);
        QVERIFY(m_data->setNoteVisibility(m, whole, true));
        m_data->addNote(m, u"2026-12-15"_s, u"Ton ruhiger. %%Mutter krank.%% Weiter so."_s, false);
        DocumentService docs(m_data, nullptr);
        const QString entry = docs.archiveStudent(lena);
        const QString html = docs.archiveHtml(u"student_archive"_s, entry);
        QVERIFY(html.contains(u"Gespräch mit der Mutter"_s));
        QVERIFY(html.contains(u"Mutter krank."_s));
        const QString pdf = ArchiveFormat::standardVersion(html);
        QVERIFY(pdf.contains(u"Ton ruhiger."_s));
        QVERIFY(!pdf.contains(u"Mutter"_s));
        // … and then delete: the student goes, the archive with everything stays (review round 3)
        QVERIFY(m_data->deleteStudent(lena));
        QVERIFY(m_store->get(u"student"_s, lena).value(u"deleted"_s).toInt() != 0);
        const QString kept = docs.archiveHtml(u"student_archive"_s, entry);
        QVERIFY(kept.contains(u"Gespräch mit der Mutter"_s) && kept.contains(u"Mutter krank."_s));
        NoteFormat::setPrivateRanges(false);
    }

    void noteOnlyForMeChecksWhoseNoteItIs()
    {
        QString lena;
        QString mia;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString miasNote = m_data->addNote(other, u"2026-12-15"_s, u"Mias Notiz"_s, false);
        QVERIFY(!m_data->setNoteVisibility(m, miasNote, true));
        QCOMPARE(m_store->get(u"note"_s, miasNote).value(u"visibility"_s).toInt(), 0);
        // Group notes: "Nur für mich" comes with the groups (phase 7); copies must never differ
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 3 } });
        const QString inGroup = m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, lena },
                                                                  { u"start_date"_s, u"2026-09-01"_s } });
        const QString groupNote = m_data->addNote(inGroup, u"2026-12-16"_s, u"Gruppe"_s, false);
        QVERIFY(!m_data->setNoteVisibility(inGroup, groupNote, true));
    }

    void deletedNoteAndRefusedSaveLeaveNothing()
    {
        QString lena;
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Menuett"_s);
        // A lesson without a card yet: a refused save leaves no card behind
        lena = m_store->create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 } });
        const QString m = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, lena },
                                                            { u"start_date"_s, u"2026-09-01"_s } });
        QVERIFY(m_practice->cardOf(m).isEmpty());
        const QVariantMap draft { { u"tasks"_s, QVariantList { QVariantMap { { u"id"_s, foreign }, { u"title"_s, u"Menuett"_s },
                                                                              { u"ticked"_s, true }, { u"points"_s, QVariantList() } } } } };
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, QString(), false).isEmpty());
        QVERIFY(m_practice->cardOf(m).isEmpty());
        // A deleted note is not linked to a lesson
        const QString note = m_data->addNote(m, u"2026-12-15"_s, u"weg"_s, false);
        QVERIFY(m_store->remove(u"note"_s, note));
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, QVariantMap(), note, false).isEmpty());
    }

    void noCorrectionRightAfterAJoin()
    {
        // A join is no lesson: a correction right after it would attach to nothing and stay
        // invisible (review phase 3). "Korrigieren" waits for the next lesson.
        QString lena;
        QString memberOld;
        const QString card = singleCard(u"Lena"_s, &lena, &memberOld);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        hold(card, u"2026-11-03"_s);
        const QString lesson2 = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 3 } });
        const QString memberNew = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson2 }, { u"student_id"_s, lena },
                                                                    { u"start_date"_s, u"2026-11-04"_s } });   // its first lesson that day
        const QString other = m_practice->ensureCard(memberNew);
        m_practice->addTask(other, lena, u"Lied"_s);
        hold(other, u"2026-11-04"_s);
        QCOMPARE(m_practice->moveStudent(memberOld, memberNew), int(Practice::Merged));
        const QString remaining = m_practice->cardOf(memberNew);
        QVERIFY(!m_data->practiceHistory(memberNew).value(0).toMap().value(u"correctable"_s).toBool());
        const int closings = m_practice->closings(lena, remaining).size();
        QVERIFY(m_practice->setTaskTitle(t, u"Tonleiter D-Dur"_s));   // a typo put right: would be a correction
        QVERIFY(m_practice->correct(lena, remaining, at(u"2026-11-06"_s), {}).isEmpty());
        QCOMPARE(m_practice->closings(lena, remaining).size(), closings);
        // After the next lesson it can be corrected again
        hold(remaining, u"2026-11-12"_s);
        QVERIFY(m_data->practiceHistory(memberNew).value(0).toMap().value(u"correctable"_s).toBool());
    }

    void lessonWindowSavesIntoTheLessonItShowed()
    {
        // Two lessons of a card on the same day (I-15): the window saves into the lesson it was
        // opened for, by its id, not the first one of that day (phase 2 report, for phase 3)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString first = m_practice->addLesson(card, u"2026-12-15"_s);
        const QString second = m_practice->addLesson(card, u"2026-12-15"_s);
        QVERIFY(!first.isEmpty() && !second.isEmpty() && first != second);
        const QVariantMap empty { { u"tasks"_s, QVariantList() } };
        QCOMPARE(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, empty, QString(), true, second), second);
        QCOMPARE(m_practice->closings(lena, card).size(), 1);
        QCOMPARE(m_practice->closings(lena, card).first().toMap().value(u"entry_id"_s).toString(), second);
        // A lesson of another card, or of another day, is refused
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addLesson(m_practice->cardOf(other), u"2026-12-15"_s);
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, empty, QString(), false, foreign).isEmpty());
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, empty, QString(), false, first).isEmpty());
    }

    void endedLessonGetsNoNewTasks()
    {
        // The end date of a lesson is its first day without the student (active means
        // end_date > today, DataService::student). From then on: no new task by any way, no
        // lesson, no preparation. A lesson before the end keeps its ticks, but gets no new task
        // either (phase 2 report OP-02; review round 2: the task card, the end day itself)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString p = m_practice->addPoint(t, u"Metronom 60"_s);
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2026-11-30"_s } }));
        const QVariantMap empty { { u"tasks"_s, QVariantList() } };
        const QVariantMap draft { { u"tasks"_s, QVariantList { QVariantMap { { u"id"_s, u"new:1"_s }, { u"title"_s, u"Neu"_s },
                                                                              { u"state"_s, u"run"_s }, { u"points"_s, QVariantList() } } } } };
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, QString(), false).isEmpty());
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-11-30"_s, empty, QString(), false).isEmpty());   // the end day
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-12-15"_s, {}, QString()));
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-11-30"_s, {}, QString()));
        QVERIFY(m_data->savePracticeTask(lena, m, QString(), u"Neu"_s, {}).isEmpty());   // the task card
        QVERIFY(m_practice->addTask(card, lena, u"Neu"_s).isEmpty());                    // the model itself
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-11-24"_s, draft, QString(), false).isEmpty());
        QCOMPARE(m_practice->tasks(card, lena).size(), 1);
        // Before the end: ticks still go in
        const QVariantMap tick { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"title"_s, u"Tonleiter"_s }, { u"state"_s, u"run"_s },
            { u"points"_s, QVariantList { QVariantMap { { u"id"_s, p }, { u"text"_s, u"Metronom 60"_s }, { u"done"_s, true } } } } } } } };
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-11-24"_s, tick, QString(), false).isEmpty());
        QVERIFY(!m_practice->point(p).value(u"done_on"_s).toString().isEmpty());
        // … but the card is a record now: no edit (decision 18.12.2026, A)
        QVERIFY(m_data->savePracticeTask(lena, m, t, u"Tonleiter G-Dur"_s,
                                         { QVariantMap { { u"id"_s, p }, { u"text"_s, u"Metronom 60"_s }, { u"done"_s, true } } })
                    .isEmpty());
        // A lesson that ends later is still the student's: new tasks, and its lessons close for
        // the student (the model left an end planned later out before, review round 3)
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2099-01-01"_s } }));
        QVERIFY(!m_data->savePracticeTask(lena, m, QString(), u"Neu"_s, {}).isEmpty());
        const int before = m_practice->closings(lena, card).size();
        hold(card, u"2026-12-15"_s);
        QCOMPARE(m_practice->closings(lena, card).size(), before + 1);
    }

    void hintOpensTheLessonThatIsOpen_data()
    {
        QTest::addColumn<bool>("closedFirst");
        QTest::newRow("closed lesson has the lower id") << true;
        QTest::newRow("open lesson has the lower id") << false;
    }
    void hintOpensTheLessonThatIsOpen()
    {
        // Two lessons of a card on one day (I-15), one closed: the hint "saved, not closed"
        // names the open one by its id; the window, the preparation and the closing stay with
        // it, whichever id sorts first (review round 2: OP-01 through every way, fixed ids)
        QFETCH(bool, closedFirst);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString low = u"00000000-0000-4000-8000-00000000000a"_s;
        const QString high = u"ffffffff-ffff-4fff-8fff-fffffffffff0"_s;
        const QString day = u"2026-12-15"_s;
        for (const QString &id : { low, high })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, day }, { u"state"_s, 0 } }),
                     id);
        const QString closed = closedFirst ? low : high;
        const QString open = closedFirst ? high : low;
        QVERIFY(!m_practice->closeLesson(closed, at(day)).isEmpty());
        const QVariantMap info = m_data->practiceCardInfo(m);
        QCOMPARE(info.value(u"unclosed"_s).toString(), day);
        QCOMPARE(info.value(u"unclosedId"_s).toString(), open);
        // The window opened by the hint shows that lesson; without an id the day's open one
        const QVariantMap lesson = m_data->practiceLesson(m, day, open);
        QCOMPARE(lesson.value(u"entry_id"_s).toString(), open);
        QVERIFY(!lesson.value(u"closed"_s).toBool());
        QCOMPARE(m_data->practiceLesson(m, day).value(u"entry_id"_s).toString(), open);
        QVERIFY(m_data->practiceLesson(m, day, closed).value(u"closed"_s).toBool());
        // Preparing writes into it and nowhere else
        QVERIFY(m_data->savePracticePreparation(m, day, { t }, QString(), open));
        QCOMPARE(m_practice->lesson(open).value(u"dran"_s).toStringList(), QStringList { t });
        QVERIFY(m_practice->lesson(closed).value(u"dran"_s).toStringList().isEmpty());
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-12-22"_s, {}, QString(), open));   // another day
        // Closing closes it; the closed one stays as it was
        const QVariantMap empty { { u"tasks"_s, QVariantList() } };
        QCOMPARE(m_data->savePracticeLesson(lena, m, day, empty, QString(), true, open), open);
        const QVariantList closings = m_practice->closings(lena, card);
        QCOMPARE(closings.size(), 2);
        QStringList entries;
        for (const QVariant &c : closings)
            entries << c.toMap().value(u"entry_id"_s).toString();
        QVERIFY(entries.contains(open) && entries.contains(closed));
        QCOMPARE(m_data->practiceCardInfo(m).value(u"unclosedId"_s).toString(), QString());
        // Two open lessons on a day: the one the window names wins, the day's first does not
        const QString nextDay = u"2026-12-16"_s;
        const QString first = u"11111111-1111-4111-8111-111111111111"_s;
        const QString named = u"eeeeeeee-eeee-4eee-8eee-eeeeeeeeeeee"_s;
        for (const QString &id : { first, named })
            QCOMPARE(m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, nextDay }, { u"state"_s, 0 } }),
                     id);
        QCOMPARE(m_data->practiceLesson(m, nextDay, named).value(u"entry_id"_s).toString(), named);
        const QString more = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_data->savePracticePreparation(m, nextDay, { t, more }, QString(), named));
        QCOMPARE(m_practice->lesson(named).value(u"dran"_s).toStringList(), QStringList { more });
        QCOMPARE(dueOn(m, nextDay, named), (QStringList { t, more }));
        QVERIFY(m_practice->lesson(first).value(u"dran"_s).toStringList().isEmpty());
    }

    void removingANewStudentKeepsTheirTasks()
    {
        // A membership younger than 30 days goes without trace when the student is removed
        // and it has no content. A task or a held lesson of the new model is content too: the
        // membership stays as an ended one (S1, review round 2)
        const QString today = Qupil::Clock::today().toString(Qt::ISODate);
        const auto newMember = [&](const QString &name, QString *student, QString *lesson) {
            *student = m_store->create(u"student"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s } });
            *lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"15:00"_s },
                                                     { u"end_time"_s, u"15:45"_s }, { u"active"_s, 1 } });
            return m_store->create(u"membership"_s, { { u"lesson_id"_s, *lesson }, { u"student_id"_s, *student },
                                                      { u"start_date"_s, today } });
        };
        QString lena, mia, ida, lessonA, lessonB, lessonC;
        const QString withTask = newMember(u"Lena"_s, &lena, &lessonA);
        const QString withLesson = newMember(u"Mia"_s, &mia, &lessonB);
        const QString empty = newMember(u"Ida"_s, &ida, &lessonC);
        QVERIFY(!m_data->savePracticeTask(lena, withTask, QString(), u"Tonleiter"_s, {}).isEmpty());
        QVERIFY(!m_data->savePracticeLesson(mia, withLesson, today, QVariantMap { { u"tasks"_s, QVariantList() } }, QString(), true)
                     .isEmpty());
        for (const QString &lesson : { lessonA, lessonB, lessonC })
            QVERIFY(m_data->deleteLesson(lesson));
        for (const QString &kept : { withTask, withLesson }) {
            QCOMPARE(m_store->get(u"membership"_s, kept).value(u"deleted"_s).toInt(), 0);
            QCOMPARE(m_store->get(u"membership"_s, kept).value(u"end_date"_s).toString(), today);
        }
        QCOMPARE(m_data->practiceTasks(withTask).size(), 1);
        QCOMPARE(m_data->practiceHistory(withLesson).size(), 1);
        QCOMPARE(m_store->get(u"membership"_s, empty).value(u"deleted"_s).toInt(), 1);   // as before
    }

    void noCorrectionWhileVersionsDisagree()
    {
        // Two versions disagree: the history hides both, so a correction would go to a version
        // the teacher cannot see. First choose, then correct (review round 2)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        const QVariantMap other = m_practice->currentState(mia, card);
        const QString here = (m_practice->addPoint(t, u"Takt 9–16"_s), hold(card, u"2026-11-10"_s));
        QVERIFY(!m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(other).toJson()) },
              { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } })
                     .isEmpty());
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(m_practice->setTaskTitle(t, u"Menuett G-Dur"_s));   // would be a correction
        const int before = m_practice->closings(mia, card).size();
        QVERIFY(!m_practice->canCorrect(mia, card));
        QVERIFY(m_practice->correct(mia, card, at(u"2026-11-11"_s), {}).isEmpty());
        QVERIFY(m_data->correctPracticeLesson(mia, m, {}).isEmpty());
        QCOMPARE(m_practice->closings(mia, card).size(), before);
        QVERIFY(!m_data->practiceHistory(m).value(0).toMap().value(u"correctable"_s).toBool());
        QVERIFY(!m_practice->choose(mia, card, here, at(u"2026-11-11"_s)).isEmpty());
        QVERIFY(m_practice->canCorrect(mia, card));
        QVERIFY(!m_data->correctPracticeLesson(mia, m, {}).isEmpty());
    }

    void preparingChangesNoState()
    {
        // D-27: "Vorbereiten" marks what is due and may add tasks and points; it changes no
        // state – no tick, no pause, no "geschafft", no resuming (review round 2)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString run = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString p = m_practice->addPoint(run, u"Metronom 60"_s);
        const QString resting = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_practice->setTaskState(resting, Practice::Paused, u"2027-01-12"_s));
        const QVariantMap draft { { u"prepare"_s, true }, { u"tasks"_s, QVariantList {
            QVariantMap { { u"id"_s, run }, { u"title"_s, u"Tonleiter"_s }, { u"ticked"_s, true }, { u"state"_s, u"run"_s },
                          { u"points"_s, QVariantList { QVariantMap { { u"id"_s, p }, { u"text"_s, u"Metronom 60"_s }, { u"done"_s, true } },
                                                        QVariantMap { { u"text"_s, u"Metronom 72"_s } } } } },
            QVariantMap { { u"id"_s, resting }, { u"title"_s, u"Etüde"_s }, { u"state"_s, u"run"_s }, { u"points"_s, QVariantList() } },
            QVariantMap { { u"id"_s, u"new:1"_s }, { u"title"_s, u"Bourrée"_s }, { u"state"_s, u"pause"_s }, { u"until"_s, u"2027-02-01"_s },
                          { u"points"_s, QVariantList() } } } } };
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-22"_s, draft, QString(), false).isEmpty());
        QCOMPARE(m_practice->task(run).value(u"state"_s).toInt(), int(Practice::Active));
        QVERIFY(m_practice->point(p).value(u"done_on"_s).toString().isEmpty());
        QCOMPARE(m_practice->task(run).value(u"points"_s).toList().size(), 2);   // a new point is fine
        QCOMPARE(m_practice->task(resting).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(resting).value(u"paused_until"_s).toString(), u"2027-01-12"_s);
        const QVariantList tasks = m_practice->tasks(card, lena);
        QCOMPARE(tasks.size(), 3);
        QVERIFY(tasks.last().toMap().value(u"state"_s).toInt() != int(Practice::Paused));
    }

    void studentWithNewTasksIsNotDeleted()
    {
        // The archive does not hold the new tasks and lessons yet (phase 5): a student who has
        // them is not deleted, with or without archive, so nothing is lost (S1, review round 2)
        QString lena;
        QString mia;
        QString ida;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString task = m_data->savePracticeTask(lena, m, QString(), u"Tonleiter"_s, {});
        QVERIFY(!task.isEmpty());
        QVERIFY(!m_data->deleteStudent(lena));
        QCOMPARE(m_store->get(u"student"_s, lena).value(u"deleted"_s).toInt(), 0);
        QCOMPARE(m_store->get(u"membership"_s, m).value(u"deleted"_s).toInt(), 0);
        QVERIFY(!m_practice->task(task).isEmpty());
        // A held lesson alone counts too
        const QString other = screenLesson(u"Mia"_s, &mia);
        QVERIFY(!m_data->savePracticeLesson(mia, other, u"2026-12-15"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, QString(), true)
                     .isEmpty());
        QVERIFY(!m_data->deleteStudent(mia));
        // Without them the student goes as before
        screenLesson(u"Ida"_s, &ida);
        QVERIFY(m_data->deleteStudent(ida));
        QVERIFY(m_store->get(u"student"_s, ida).value(u"deleted"_s).toInt() != 0);
    }

    void dayOverviewLeavesOutWhatIsOnlyForMe()
    {
        // The printed day overview lies on the music stand: no note "Nur für mich" and no
        // marked range in it (S4, review round 2)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        QVERIFY(m_store->update(u"lesson"_s, m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString(), { { u"active"_s, 1 } }));
        const QString whole = m_data->addNote(m, u"2026-12-08"_s, u"Gespräch mit der Mutter"_s, false);
        QVERIFY(m_data->setNoteVisibility(m, whole, true));
        m_data->addNote(m, u"2026-12-15"_s, u"Ton ruhiger. %%Mutter krank.%% Weiter so."_s, false);
        DocumentService docs(m_data, nullptr);
        const QString html = docs.dayOverviewHtml(u"2026-12-15"_s, 5, 0);   // a Tuesday, weekday 1
        NoteFormat::setPrivateRanges(false);
        QVERIFY2(html.contains(u"Ton ruhiger."_s), qPrintable(html));
        QVERIFY(html.contains(u"Weiter so."_s));
        QVERIFY(!html.contains(u"Mutter"_s));
    }

    void privateBlockOfAPlanStaysPrivate()
    {
        // The "private" block when a plan becomes tasks (coupled students): in test mode it goes
        // into the lesson's note as a range "Nur für mich", so homework, PDF and day overview
        // leave it out (S4, review round 2)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, u"Tonleiter\nEtüde"_s, false, QString());
        QVERIFY(!plan.isEmpty());
        const bool done = m_data->planToTasks(plan, u"Tonleiter"_s, QString(), false, u"Mutter wirkt überlastet.\nTermin verschieben"_s,
                                              stored(u"plan"_s, plan));
        QString content;
        for (const QVariant &v : m_data->notes(m))
            if (v.toMap().value(u"date"_s).toString() == u"2026-12-15"_s)
                content = v.toMap().value(u"content"_s).toString();
        const QString shown = NoteFormat::publicText(content);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(done);
        QVERIFY2(content.contains(u"Mutter wirkt überlastet."_s), qPrintable(content));
        QVERIFY2(!shown.contains(u"Mutter"_s) && !shown.contains(u"Termin"_s), qPrintable(shown));
    }

    void finishedByMistakeCanBeTakenBack()
    {
        // B1: "Geschafft" by mistake can be taken back until a closing showed the task finished;
        // the card offers it exactly then (review round 2)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        hold(card, u"2026-12-08"_s);
        QVERIFY(!byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());   // running
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, QString()));
        QVERIFY(byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
        QVERIFY(m_data->setPracticeTaskState(m, t, u"run"_s, QString()));
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Active));
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, QString()));
        hold(card, u"2026-12-15"_s);
        QVERIFY(!byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
        QVERIFY(!m_data->setPracticeTaskState(m, t, u"run"_s, QString()));
    }

    void correctionDoesNotLockTaskFinishedAfterLesson()
    {
        // Review round 10 (B1): a correction of the past lesson is no new closing. A task finished
        // after that lesson can still be taken back; only a real closing locks it (I-24)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString other = m_practice->addTask(card, lena, u"Etüde"_s);
        hold(card, u"2026-12-08"_s);
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, QString()));   // by mistake
        const QString forgotten = m_practice->addPoint(other, u"Takt 9 langsam"_s);
        QVERIFY(!m_data->correctPracticeLesson(lena, m, { forgotten }).isEmpty());
        QVERIFY(byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
        // The correction keeps the task as the lesson gave it, in both states
        const QList<QVariantMap> corrections = m_store->select(u"lesson_close"_s, u"kind = ?"_s, { int(Practice::Correction) },
                                                                 u"closed_at DESC"_s);
        QVERIFY(!corrections.isEmpty());
        const QVariantMap last = corrections.first();
        for (const char *field : { "public_state", "internal_state" }) {
            const QVariantList tasks = QJsonDocument::fromJson(last.value(QLatin1StringView(field)).toString().toUtf8())
                                           .toVariant().toMap().value(u"tasks"_s).toList();
            QCOMPARE(byId(tasks, t).value(u"state"_s).toInt(), int(Practice::Active));
        }
        QVERIFY(m_data->setPracticeTaskState(m, t, u"run"_s, QString()));
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, QString()));
        hold(card, u"2026-12-15"_s);   // the next closing shows it finished
        QVERIFY(!byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
    }

    void correctionOfAPointMadePublicSinceShowsItOnce()
    {
        // Pre-check before round 11: a point private in the lesson, public since and added as
        // forgotten, shows once and without the lock; a task private then and public since,
        // added, is no private line
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString secret = m_practice->addPoint(t, u"Auftakt zählen"_s, true);
        const QString hidden = m_practice->addTask(card, mia, u"Gigue"_s, Practice::Practise, Practice::Active, true);
        const QString original = hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->setPointPrivate(secret, false));
        QVERIFY(m_practice->setTaskPrivate(hidden, false));
        QVERIFY(!m_practice->correct(mia, card, at(u"2026-11-05"_s), { secret, hidden }).isEmpty());
        const QVariantMap e = m_practice->history(mia, card).value(0).toMap();
        QCOMPARE(e.value(u"id"_s).toString(), original);
        int shown = 0;
        for (const QVariant &v : line(e, t).value(u"changes"_s).toList())
            if (v.toMap().value(u"point_id"_s).toString() == secret) {
                ++shown;
                QVERIFY(!v.toMap().value(u"private"_s).toBool());
            }
        QCOMPARE(shown, 1);
        QVERIFY(!line(e, hidden).isEmpty());
        QVERIFY(!line(e, hidden).value(u"private"_s).toBool());
    }

    void correctionAddingATaskFinishedSinceKeepsItReopenable()
    {
        // Pre-check before round 11: a task given in the lesson but entered later, finished by
        // mistake, then added by a correction: it was given as running (I-24), so it shows as
        // new and "Doch nicht geschafft" stays possible until the next closing
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        m_practice->addTask(card, lena, u"Tonleiter"_s);
        hold(card, u"2026-12-08"_s);
        const QString late = m_practice->addTask(card, lena, u"Etüde"_s);
        QVERIFY(m_data->setPracticeTaskState(m, late, u"done"_s, QString()));
        QVERIFY(!m_data->correctPracticeLesson(lena, m, { late }).isEmpty());
        QVERIFY(byId(m_data->practiceTasks(m), late).value(u"reopenable"_s).toBool());
        QCOMPARE(line(m_practice->history(lena, card).value(0).toMap(), late).value(u"kind"_s).toString(), u"new"_s);
        hold(card, u"2026-12-15"_s);
        QVERIFY(!byId(m_data->practiceTasks(m), late).value(u"reopenable"_s).toBool());
    }

    void secondCorrectionKeepsTheLessonState()
    {
        // Pre-check before round 11: a second correction builds on the first and still keeps the
        // state of the lesson for a task finished since
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString other = m_practice->addTask(card, lena, u"Etüde"_s);
        hold(card, u"2026-12-08"_s);
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, QString()));
        QVERIFY(!m_data->correctPracticeLesson(lena, m, { m_practice->addPoint(other, u"Takt 9"_s) }).isEmpty());
        QVERIFY(!m_data->correctPracticeLesson(lena, m, { m_practice->addPoint(other, u"Takt 17"_s) }).isEmpty());
        QVERIFY(byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
    }

    void correctionKeepsPointStatesOfTheLesson()
    {
        // Second pre-check before round 11: a point ticked after the lesson is no "✓" of that
        // lesson in a correction (it waits for the next closing, like a task, I-24); a forgotten
        // point added by the correction was given open
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString given = m_practice->addPoint(t, u"Takt 1–8"_s);
        const QString original = hold(card, u"2026-11-04"_s);
        const QString forgotten = m_practice->addPoint(t, u"Auftakt zählen"_s);
        QVERIFY(m_practice->tickPoint(given, u"2026-11-06"_s));
        QVERIFY(m_practice->tickPoint(forgotten, u"2026-11-06"_s));
        QVERIFY(!m_practice->correct(mia, card, at(u"2026-11-07"_s), { forgotten }).isEmpty());
        const QVariantList history = m_practice->history(mia, card);
        QCOMPARE(history.value(0).toMap().value(u"id"_s).toString(), original);
        QCOMPARE(changes(line(history.value(0).toMap(), t)), (QStringList { u"+ Takt 1–8"_s, u"+ Auftakt zählen"_s }));
        hold(card, u"2026-11-11"_s);   // the next lesson shows both done
        QCOMPARE(changes(line(m_practice->history(mia, card).value(0).toMap(), t)),
                 (QStringList { u"✓ Takt 1–8"_s, u"✓ Auftakt zählen"_s }));
    }

    void correctionKeepsAPrivateTaskDeletedSince()
    {
        // Second pre-check before round 11: a private task of the lesson, deleted since, keeps
        // its line in the corrected lesson ("one that is gone keeps its words")
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString mine = m_practice->addTask(card, mia, u"Eltern ansprechen"_s, Practice::Practise, Practice::Active, true);
        hold(card, u"2026-11-04"_s);
        QVERIFY(!line(m_practice->history(mia, card).value(0).toMap(), mine).isEmpty());
        QVERIFY(m_practice->removeTask(mine));
        const QString forgotten = m_practice->addPoint(t, u"Auftakt zählen"_s);
        QVERIFY(!m_practice->correct(mia, card, at(u"2026-11-05"_s), { forgotten }).isEmpty());
        const QVariantMap kept = line(m_practice->history(mia, card).value(0).toMap(), mine);
        QVERIFY(!kept.isEmpty());
        QVERIFY(kept.value(u"private"_s).toBool());
    }

    void correctionKeepsHistoricalOrderAfterReordering()
    {
        // Review round 11 (B2 A): the corrected lesson keeps its order of then; the card and the
        // next closing have today's
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString a = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString b = m_practice->addTask(card, mia, u"Gigue"_s);
        hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->moveTask(b, -1));   // today: Gigue, Menuett
        const QString forgotten = m_practice->addPoint(a, u"Auftakt zählen"_s);
        QVERIFY(!m_practice->correct(mia, card, at(u"2026-11-05"_s), { forgotten }).isEmpty());
        const auto order = [](const QVariantMap &e) {
            QStringList ids;
            for (const QVariant &v : e.value(u"lines"_s).toList())
                ids << v.toMap().value(u"task_id"_s).toString();
            return ids;
        };
        QCOMPARE(order(m_practice->history(mia, card).value(0).toMap()), (QStringList { a, b }));
        hold(card, u"2026-11-11"_s);
        QCOMPARE(order(m_practice->history(mia, card).value(0).toMap()), (QStringList { b, a }));
    }

    void correctionOfForgottenTaskKeepsLaterPrivatePointOut()
    {
        // Review round 11 (B2 B): a task really given but entered later comes with the points
        // chosen; a private thought added to it since is not part of the old lesson. It shows
        // with the next closing
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        m_practice->addTask(card, mia, u"Menuett"_s);
        hold(card, u"2026-11-04"_s);
        const QString late = m_practice->addTask(card, mia, u"Gigue"_s);
        const QString given = m_practice->addPoint(late, u"Takt 1–8"_s);
        const QString thought = m_practice->addPoint(late, u"Eltern ansprechen"_s, true);
        const QString corrected = m_practice->correct(mia, card, at(u"2026-11-05"_s), { late, given });
        QVERIFY(!corrected.isEmpty());
        QCOMPARE(changes(line(m_practice->history(mia, card).value(0).toMap(), late)), QStringList { u"+ Takt 1–8"_s });
        // The internal state holds the given point, open and public, and not the thought
        const QVariantList internal = fromJson(m_store->get(u"lesson_close"_s, corrected).value(u"internal_state"_s).toString())
                                          .toMap().value(u"tasks"_s).toList();
        const QVariantList points = byId(internal, late).value(u"points"_s).toList();
        QCOMPARE(points.size(), 1);
        QCOMPARE(points.first().toMap().value(u"id"_s).toString(), given);
        QVERIFY(!points.first().toMap().value(u"private"_s).toBool());
        hold(card, u"2026-11-11"_s);
        bool shown = false;
        for (const QVariant &v : line(m_practice->history(mia, card).value(0).toMap(), late).value(u"changes"_s).toList())
            shown = shown || v.toMap().value(u"point_id"_s).toString() == thought;
        QVERIFY(shown);
    }

    void correctionInternalStateHoldsWhatItGives()
    {
        // Round 11 (DeepSeek 1): a point added after the lesson and given by the correction is in
        // its internal state, open and public; a point private and ticked in the lesson, public
        // since and given by the correction, stands open there
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString secret = m_practice->addPoint(t, u"Auftakt zählen"_s, true);
        QVERIFY(m_practice->tickPoint(secret, u"2026-11-04"_s));
        hold(card, u"2026-11-04"_s);
        const QString later = m_practice->addPoint(t, u"Takt 9"_s);
        QVERIFY(m_practice->setPointPrivate(secret, false));
        const QString corrected = m_practice->correct(mia, card, at(u"2026-11-05"_s), { later, secret });
        QVERIFY(!corrected.isEmpty());
        const QVariantList internal = fromJson(m_store->get(u"lesson_close"_s, corrected).value(u"internal_state"_s).toString())
                                          .toMap().value(u"tasks"_s).toList();
        const QVariantList points = byId(internal, t).value(u"points"_s).toList();
        for (const QString &pid : { later, secret }) {
            const QVariantMap p = byId(points, pid);
            QVERIFY2(!p.isEmpty(), qPrintable(pid));
            QVERIFY(!p.value(u"private"_s).toBool());
            QVERIFY(p.value(u"done_on"_s).toString().isEmpty());
        }
    }

    void correctionInternalStateHasTheTitleAndStateAsGiven()
    {
        // Round 12 (DeepSeek 3): the internal state of a correction has the title the public one
        // has, and a task added as running has no pause date left
        QString mia;
        const QString card = singleCard(u"Mia"_s, &mia);
        const QString t = m_practice->addTask(card, mia, u"Tkat 1–8"_s);
        hold(card, u"2026-11-04"_s);
        QVERIFY(m_practice->setTaskTitle(t, u"Takt 1–8"_s));
        const QString paused = m_practice->addTask(card, mia, u"Gigue"_s);
        QVERIFY(m_practice->setTaskState(paused, Practice::Paused, u"2026-12-01"_s));
        const QString corrected = m_practice->correct(mia, card, at(u"2026-11-05"_s), { m_practice->addPoint(t, u"Auftakt"_s), paused });
        QVERIFY(!corrected.isEmpty());
        const QVariantMap stored = m_store->get(u"lesson_close"_s, corrected);
        const QVariantList pub = fromJson(stored.value(u"public_state"_s).toString()).toMap().value(u"tasks"_s).toList();
        const QVariantList internal = fromJson(stored.value(u"internal_state"_s).toString()).toMap().value(u"tasks"_s).toList();
        QCOMPARE(byId(internal, t).value(u"title"_s).toString(), byId(pub, t).value(u"title"_s).toString());
        QCOMPARE(byId(internal, paused).value(u"state"_s).toInt(), int(Practice::Active));
        QVERIFY(byId(internal, paused).value(u"paused_until"_s).toString().isEmpty());
    }

    // ---------------------------------------------------------------- review round 3

    //! A task of the lesson window's draft as the window sends it: what it shows now and what it
    //! loaded (base), so that only its own changes count
    static QVariantMap windowTask(const QString &id, const QString &title, const QString &state, const QVariantList &points,
                                  const QString &baseState = QString(), const QString &baseTitle = QString())
    {
        return { { u"id"_s, id }, { u"title"_s, title }, { u"baseTitle"_s, baseTitle.isEmpty() ? title : baseTitle },
                 { u"state"_s, state }, { u"baseState"_s, baseState.isEmpty() ? state : baseState },
                 { u"until"_s, QString() }, { u"baseUntil"_s, QString() }, { u"ticked"_s, false }, { u"points"_s, points } };
    }
    static QVariantMap windowPoint(const QString &id, const QString &text, bool done, bool baseDone)
    {
        return { { u"id"_s, id }, { u"text"_s, text }, { u"baseText"_s, text }, { u"done"_s, done }, { u"baseDone"_s, baseDone },
                 { u"priv"_s, false }, { u"basePriv"_s, false } };
    }

    void staleWindowKeepsWhatChangedElsewhere()
    {
        // Another device changed tasks while the lesson window was open here: what the window
        // did not change itself stays as it is now; what it changed counts (review round 3)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString p = m_practice->addPoint(etude, u"Takt 1–8"_s);
        const QString scale = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString q = m_practice->addPoint(scale, u"G-Dur"_s);
        // Meanwhile, synchronised from another device
        QVERIFY(m_practice->setTaskState(etude, Practice::Paused, u"2027-01-15"_s));
        QVERIFY(m_practice->tickPoint(p, u"2026-12-14"_s));
        QVERIFY(m_practice->setTaskTitle(scale, u"Tonleiter G-Dur"_s));
        // The window saves what it loaded, only the point of the scale ticked here
        const QVariantMap draft { { u"tasks"_s, QVariantList {
            windowTask(etude, u"Etüde"_s, u"run"_s, { windowPoint(p, u"Takt 1–8"_s, false, false) }),
            windowTask(scale, u"Tonleiter"_s, u"run"_s, { windowPoint(q, u"G-Dur"_s, true, false) }) } } };
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, QString(), false).isEmpty());
        QCOMPARE(m_practice->task(etude).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(etude).value(u"paused_until"_s).toString(), u"2027-01-15"_s);
        QCOMPARE(m_practice->point(p).value(u"done_on"_s).toString(), u"2026-12-14"_s);
        QCOMPARE(m_practice->task(scale).value(u"title"_s).toString(), u"Tonleiter G-Dur"_s);
        QVERIFY(!m_practice->point(q).value(u"done_on"_s).toString().isEmpty());   // ticked here
        // A pause decided in the window counts
        QVariantMap pause = windowTask(scale, u"Tonleiter"_s, u"pause"_s, {}, u"run"_s);
        pause.insert(u"until"_s, u"2027-02-01"_s);
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, QVariantMap { { u"tasks"_s, QVariantList { pause } } },
                                            QString(), false).isEmpty());
        QCOMPARE(m_practice->task(scale).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(scale).value(u"paused_until"_s).toString(), u"2027-02-01"_s);
        // Deleting takes only a task of this lesson (it took any id before, round 3)
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Menuett"_s);
        QVERIFY(!m_data->deletePracticeTask(m, foreign));
        QVERIFY(!m_practice->task(foreign).isEmpty());
        QVERIFY(m_data->deletePracticeTask(other, foreign));
    }

    void taskSheetKeepsWhatChangedElsewhere()
    {
        // The sheet "Aufgabe bearbeiten" was open while another device added a point, ticked one
        // and renamed the task: saving keeps all of that, and removes only what the sheet removed
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString a = m_practice->addPoint(t, u"Takt 1–8"_s);
        const QString b = m_practice->addPoint(t, u"Takt 9–16"_s);
        const QVariantMap base { { u"title"_s, u"Etüde"_s }, { u"pointIds"_s, QStringList { a, b } } };
        const QString c = m_practice->addPoint(t, u"Takt 17–24"_s);   // elsewhere
        QVERIFY(m_practice->tickPoint(a, u"2026-12-14"_s));
        QVERIFY(m_practice->setTaskTitle(t, u"Etüde Nr. 3"_s));
        // The sheet: b removed on purpose, a as loaded, one point added
        const QVariantList points { windowPoint(a, u"Takt 1–8"_s, false, false), QVariantMap { { u"text"_s, u"Takt 25–32"_s } } };
        QCOMPARE(m_data->savePracticeTask(lena, m, t, u"Etüde"_s, points, base), t);
        QStringList texts;
        for (const QVariant &v : m_practice->task(t).value(u"points"_s).toList())
            texts << v.toMap().value(u"text"_s).toString();
        QVERIFY2(texts.contains(u"Takt 1–8"_s) && texts.contains(u"Takt 17–24"_s) && texts.contains(u"Takt 25–32"_s)
                     && !texts.contains(u"Takt 9–16"_s),
                 qPrintable(texts.join(u", "_s)));
        QCOMPARE(m_practice->point(a).value(u"done_on"_s).toString(), u"2026-12-14"_s);
        QCOMPARE(m_practice->task(t).value(u"title"_s).toString(), u"Etüde Nr. 3"_s);
        Q_UNUSED(c)
    }

    void endedLessonIsReadOnly()
    {
        // Decision 18.12.2026 (A): after the end the card is a record. For a lesson before the
        // end: ticks, finishing by a tick, the note, closing. Nothing new, no correction, no other
        // change – by any way, the model included (review round 3)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString p = m_practice->addPoint(t, u"G-Dur"_s);
        const QString u = m_practice->addTask(card, lena, u"Etüde"_s);
        hold(card, u"2026-11-17"_s);
        const QString later = m_practice->addPoint(t, u"A-Dur"_s);   // not given yet
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2026-11-30"_s } }));
        // The card: no edit, no state, no order, no delete
        QVERIFY(m_data->savePracticeTask(lena, m, t, u"Tonleiter neu"_s, {}).isEmpty());
        QVERIFY(!m_data->setPracticeTaskState(m, u, u"pause"_s, u"2027-01-01"_s));
        QVERIFY(!m_data->movePracticeTask(m, u, -1));
        QVERIFY(!m_data->deletePracticeTask(m, u));
        QVERIFY(!m_practice->task(u).isEmpty());
        // No preparation, no correction (screen and model)
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-11-24"_s, { t }, QString()));
        QVERIFY(!m_data->practiceHistory(m).value(0).toMap().value(u"correctable"_s).toBool());
        QVERIFY(m_data->practiceCorrectionCandidates(m).isEmpty());
        const int closings = m_practice->closings(lena, card).size();
        QVERIFY(m_data->correctPracticeLesson(lena, m, { later }).isEmpty());
        QVERIFY(m_practice->correct(lena, card, at(u"2026-12-18"_s), { later }).isEmpty());
        QCOMPARE(m_practice->closings(lena, card).size(), closings);
        QVERIFY(m_practice->addPoint(t, u"Neu"_s).isEmpty());
        // A lesson before the end: a new point, a new title, a pause are refused
        const auto lessonWith = [&](const QVariantMap &task) {
            return m_data->savePracticeLesson(lena, m, u"2026-11-24"_s, QVariantMap { { u"tasks"_s, QVariantList { task } } }, QString(),
                                              false);
        };
        QVERIFY(lessonWith(windowTask(t, u"Tonleiter"_s, u"run"_s, { QVariantMap { { u"text"_s, u"Neu"_s } } })).isEmpty());
        QVERIFY(lessonWith(windowTask(t, u"Tonleiter D-Dur"_s, u"run"_s, {}, QString(), u"Tonleiter"_s)).isEmpty());
        QVERIFY(lessonWith(windowTask(u, u"Etüde"_s, u"pause"_s, {}, u"run"_s)).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"points"_s).toList().size(), 2);
        // Ticks, "geschafft", the note and the closing go in
        const QString note = m_data->addNote(m, u"2026-11-24"_s, u"Abschied, Noten zurück"_s, false);
        QVariantMap finished = windowTask(u, u"Etüde"_s, u"run"_s, {});
        finished.insert(u"ticked"_s, true);
        const QVariantMap ticks { { u"tasks"_s, QVariantList {
            windowTask(t, u"Tonleiter"_s, u"run"_s, { windowPoint(p, u"G-Dur"_s, true, false) }), finished } } };
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-11-24"_s, ticks, note, true).isEmpty());
        QVERIFY(!m_practice->point(p).value(u"done_on"_s).toString().isEmpty());
        QCOMPARE(m_practice->task(u).value(u"state"_s).toInt(), int(Practice::Finished));
        QCOMPARE(m_practice->closings(lena, card).size(), closings + 1);
    }

    void linkedLessonEndedKeepsTheOtherOpen()
    {
        // Two lessons of the student share one card (D-07); one has ended: through it nothing
        // new, through the running one everything (review round 3)
        QString lena;
        const QString ended = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(ended);
        const QString friday = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 4 }, { u"start_time"_s, u"16:00"_s },
                                                              { u"end_time"_s, u"16:45"_s } });
        const QString running = m_store->create(u"membership"_s, { { u"lesson_id"_s, friday }, { u"student_id"_s, lena },
                                                                   { u"start_date"_s, u"2026-09-01"_s }, { u"card_id"_s, card } });
        QCOMPARE(m_practice->cardOf(running), card);
        const QString t = m_practice->addTask(card, lena, u"Tonleiter"_s);
        QVERIFY(m_store->update(u"membership"_s, ended, { { u"end_date"_s, u"2026-11-30"_s } }));
        const QVariantMap newTask { { u"tasks"_s, QVariantList { QVariantMap { { u"id"_s, u"new:1"_s }, { u"title"_s, u"Neu"_s },
                                                                                { u"state"_s, u"run"_s }, { u"points"_s, QVariantList() } } } } };
        QVERIFY(m_data->savePracticeTask(lena, ended, QString(), u"Neu"_s, {}).isEmpty());
        QVERIFY(m_data->savePracticeLesson(lena, ended, u"2026-11-24"_s, newTask, QString(), false).isEmpty());
        QVERIFY(!m_data->setPracticeTaskState(ended, t, u"pause"_s, QString()));
        QVERIFY(!m_data->savePracticeTask(lena, running, QString(), u"Neu"_s, {}).isEmpty());
        QVERIFY(m_data->setPracticeTaskState(running, t, u"pause"_s, QString()));
    }

    void onlyForMeNeedsASingleCopy()
    {
        // A single lesson that ended up with two students (offline changes merged): a note for
        // all has two copies, and "Nur für mich" would make only one private. Refused (S4)
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 } });
        const QString lena = m_store->create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        const QString mia = m_store->create(u"student"_s, { { u"forename"_s, u"Mia"_s } });
        const QString mLena = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, lena },
                                                                 { u"start_date"_s, u"2026-09-01"_s } });
        const QString mMia = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, mia },
                                                                { u"start_date"_s, u"2026-09-01"_s } });
        const QString note = m_data->addNote(mLena, u"2026-12-15"_s, u"Gespräch mit der Mutter"_s, true);
        QCOMPARE(m_data->notes(mMia).size(), 1);   // the copy
        QVERIFY(!m_data->setNoteVisibility(mLena, note, true));
        QCOMPARE(m_data->notes(mLena).first().toMap().value(u"visibility"_s).toInt(), 0);
        QCOMPARE(m_data->notes(mMia).first().toMap().value(u"visibility"_s).toInt(), 0);
        QVERIFY(m_data->setNoteVisibility(mLena, note, false));   // public is always fine
    }

    void whatIsMadePrivateIsPrivateAtWhoLeftToo_data()
    {
        QTest::addColumn<QString>("hers");       // what the one who left has by then
        QTest::addColumn<QString>("open");       // what the window writes openly
        QTest::addColumn<QString>("priv");       // and as "Nur für mich"
        QTest::addColumn<bool>("hidden");
        QTest::addColumn<bool>("alone");         // nobody else is left: the window does not ask "for all"
        const QString loaded = u"Bogen\n\nMutter krank"_s;
        for (const bool alone : { false, true }) {
            const char *who = alone ? ", one is left" : "";
            QTest::addRow("the same text%s", who) << loaded << u"Bogen"_s << u"Mutter krank"_s << true << alone;
            QTest::addRow("another text with the same words%s", who) << u"Mutter krank\n\nTonleiter G"_s << u"Bogen"_s << u"Mutter krank"_s << true << alone;
            QTest::addRow("a text without them%s", who) << u"Eigenes"_s << u"Bogen"_s << u"Mutter krank"_s << false << alone;
            QTest::addRow("a new remark, the words are in a text of their own%s", who) << u"Ben anrufen"_s << u"Neues Thema"_s << u"Ben anrufen"_s << false << alone;
            QTest::addRow("a new remark, private from the start%s", who) << loaded << u"Neues Thema"_s << u"Ben anrufen"_s << false << alone;
        }
    }
    void whatIsMadePrivateIsPrivateAtWhoLeftToo()
    {
        // "For all" is who is in the group now, and the text of who left is never written over. Only what was
        // open and is made "Nur für mich" must not stay open there: their own text is private then (S4, fresh
        // check of 31.12.2026)
        QFETCH(QString, hers);
        QFETCH(QString, open);
        QFETCH(QString, priv);
        QFETCH(bool, hidden);
        QFETCH(bool, alone);
        NoteFormat::setPrivateRanges(true);
        const auto off = qScopeGuard([] { NoteFormat::setPrivateRanges(false); });
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"active"_s, 1 } });
        QStringList members;
        for (const QString &name : { u"Anna"_s, u"Cleo"_s, u"Ben"_s })
            members << m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, m_store->create(u"student"_s, { { u"forename"_s, name } }) },
                                                          { u"start_date"_s, u"2026-09-01"_s } });
        const QString loaded = u"Bogen\n\nMutter krank"_s;
        const QString note = m_data->addNote(members.first(), u"2026-11-10"_s, loaded, true);
        const auto at = [&](int i) { return m_data->notes(members.at(i)).value(0).toMap(); };
        QVERIFY(m_store->update(u"membership"_s, members.at(1), { { u"end_date"_s, u"2026-11-30"_s } }));
        QVERIFY(!alone || m_store->update(u"membership"_s, members.at(2), { { u"end_date"_s, u"2026-11-30"_s } }));
        QVERIFY(m_store->update(u"note"_s, at(1).value(u"id"_s).toString(), { { u"content"_s, hers } }));
        QVERIFY(m_data->updateNote(note, {}, open + u"\n\n"_s + m_data->markedPrivate(priv), !alone, loaded, false));
        QVERIFY(NoteFormat::publicText(at(0).value(u"content"_s).toString()).contains(open));
        const QString there = at(1).value(u"content"_s).toString();
        QCOMPARE(there, NoteFormat::normalized(hidden ? NoteFormat::markedPrivate(NoteFormat::normalized(hers)) : hers));
        QCOMPARE(NoteFormat::publicText(there).contains(u"Mutter"_s), !hidden && hers.contains(u"Mutter"_s));
    }

    void privateBlockWithItsOwnMarksStaysPrivate()
    {
        // The private block of a plan with its own "%%" (a range inside it): every part of it
        // stays private, nothing reaches the homework or the PDF (S4, review round 3)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, u"Tonleiter"_s, false, QString());
        const bool done = m_data->planToTasks(plan, u"Tonleiter"_s, QString(), false, u"Geheim %%Steuer\nZweite %%Zeile%% Ende"_s,
                                              stored(u"plan"_s, plan));
        QString content;
        for (const QVariant &v : m_data->notes(m))
            if (v.toMap().value(u"date"_s).toString() == u"2026-12-15"_s)
                content = v.toMap().value(u"content"_s).toString();
        const QString shown = NoteFormat::publicText(content);
        const QString pdf = NoteFormat::withoutPrivate(content);
        const QString marked = m_data->markedPrivate(u"Frei %%halb"_s);
        const QString markedShown = NoteFormat::publicText(marked);   // (read while ranges are on)
        NoteFormat::setPrivateRanges(false);
        QVERIFY(done);
        QVERIFY2(content.contains(u"Steuer"_s) && content.contains(u"Ende"_s), qPrintable(content));
        for (const QString &word : { u"Geheim"_s, u"Steuer"_s, u"Zweite"_s, u"Zeile"_s, u"Ende"_s }) {
            QVERIFY2(!shown.contains(word), qPrintable(shown));
            QVERIFY2(!pdf.contains(word), qPrintable(pdf));
        }
        QVERIFY2(marked.contains(u"halb"_s) && !markedShown.contains(u"halb"_s), qPrintable(marked));
        // Real notes (ranges off): nothing is marked
        QCOMPARE(m_data->markedPrivate(u"Rabatt 20%% heute"_s), u"Rabatt 20%% heute"_s);
    }

    void olderApiClosesTheLessonItNames()
    {
        // The older test API takes the lesson's id too (review round 3, OP-01 everywhere)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString first = u"22222222-2222-4222-8222-222222222222"_s;
        const QString named = u"dddddddd-dddd-4ddd-8ddd-dddddddddddd"_s;
        for (const QString &id : { first, named })
            m_store->create(u"lesson_entry"_s, { { u"id"_s, id }, { u"card_id"_s, card }, { u"date"_s, u"2026-12-15"_s }, { u"state"_s, 0 } });
        const QString closing = m_data->completePracticeLesson(lena, m, u"2026-12-15"_s, named);
        QVERIFY(!closing.isEmpty());
        QCOMPARE(m_practice->closing(closing).value(u"entry_id"_s).toString(), named);
    }

    void refusedSaveLeavesNoCard()
    {
        // A refused task or preparation of a lesson without a card leaves no card behind
        const auto bare = [&](const QString &end, QString *student) {
            *student = m_store->create(u"student"_s, { { u"forename"_s, u"Ida"_s } });
            const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 2 } });
            return m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, *student },
                                                      { u"start_date"_s, u"2026-09-01"_s }, { u"end_date"_s, end } });
        };
        QString ida;
        const QString ended = bare(u"2026-11-30"_s, &ida);
        QVERIFY(m_data->savePracticeTask(ida, ended, QString(), u"Neu"_s, {}).isEmpty());
        QVERIFY(!m_data->savePracticePreparation(ended, u"2026-11-24"_s, {}, QString()));
        QVERIFY(m_practice->cardOf(ended).isEmpty());
        QString ben;
        const QString running = bare(QString(), &ben);
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Menuett"_s);
        QVERIFY(!m_data->savePracticePreparation(running, u"2026-12-22"_s, { foreign }, QString()));
        QVERIFY(m_practice->cardOf(running).isEmpty());
    }

    void finishedAfterTheLastLessonLocksWithTheNext()
    {
        // B1 in its own words: "solange danach noch keine Stunde abgeschlossen wurde" – also for a
        // task that came after the last closing and was finished at once (review round 3)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        m_practice->addTask(card, lena, u"Tonleiter"_s);
        hold(card, u"2026-12-01"_s);
        const QString t = m_practice->addTask(card, lena, u"Lied"_s);
        QVERIFY(m_data->setPracticeTaskState(m, t, u"done"_s, QString()));
        QVERIFY(byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
        hold(card, u"2026-12-08"_s);
        QVERIFY(!byId(m_data->practiceTasks(m), t).value(u"reopenable"_s).toBool());
        QVERIFY(!m_data->setPracticeTaskState(m, t, u"run"_s, QString()));
    }

    void lessonPreviewLeavesOutWhatIsOnlyForMe()
    {
        // The lesson's preview of the last note (schedule, lesson page) lies open in the lesson:
        // nothing "Nur für mich" in it (S4, own review round 3)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString lesson = m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString();
        m_data->addNote(m, u"2026-12-08"_s, u"Ton ruhiger. %%Mutter krank.%% Weiter so."_s, false);
        const QString whole = m_data->addNote(m, u"2026-12-15"_s, u"Gespräch mit der Mutter"_s, false);
        QVERIFY(m_data->setNoteVisibility(m, whole, true));
        const QVariantMap preview = m_data->lesson(lesson).value(u"students"_s).toList().value(0).toMap();
        NoteFormat::setPrivateRanges(false);
        const QString last = preview.value(u"lastNote"_s).toString();
        QVERIFY2(last.contains(u"Ton ruhiger."_s) && !last.contains(u"Mutter"_s), qPrintable(last));
        QCOMPARE(preview.value(u"lastNoteDate"_s).toString(), u"2026-12-08"_s);
    }

    void catchUpOffersTheLastLessonBeforeTheEnd()
    {
        // "Stunde nachtragen" (decision 18.12.2026): the window opens on the last lesson day
        // before the end – the end day itself is the first day without the student
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);   // Tuesdays (weekday 1)
        QCOMPARE(m_data->lastLessonBeforeEnd(m), QString());   // not ended
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2026-11-30"_s } }));   // a Monday
        QCOMPARE(m_data->lastLessonBeforeEnd(m), u"2026-11-24"_s);
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2026-12-01"_s } }));   // a Tuesday
        QCOMPARE(m_data->lastLessonBeforeEnd(m), u"2026-11-24"_s);
        // Irregular lessons have no weekday: the day before the end
        QVERIFY(m_store->update(u"lesson"_s, m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString(),
                                { { u"irregular"_s, 1 } }));
        QCOMPARE(m_data->lastLessonBeforeEnd(m), u"2026-11-30"_s);
        // Never before the start
        QVERIFY(m_store->update(u"membership"_s, m, { { u"start_date"_s, u"2026-12-01"_s } }));
        QCOMPARE(m_data->lastLessonBeforeEnd(m), QString());
    }

    // ---------------------------------------------------------------- review round 4

    //! Two versions of the lesson on 10.11. (two devices closed it): the closing made here
    QString conflictOn(const QString &card, const QString &student, const QString &task)
    {
        const QString base = hold(card, u"2026-11-03"_s);
        const QVariantMap other = m_practice->currentState(student, card);
        m_practice->addPoint(task, u"Takt 9-16"_s);
        const QString here = hold(card, u"2026-11-10"_s);
        m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, student },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(other).toJson()) },
              { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        return here;
    }
    //! A group lesson (kind 2) with these students and their first days: the memberships
    QStringList groupOf(const QList<QPair<QString, QString>> &members)
    {
        const QString group = m_store->create(u"lesson"_s, { { u"kind"_s, 2 }, { u"weekday"_s, 2 } });
        QStringList out;
        for (const auto &[student, start] : members)
            out << m_store->create(u"membership"_s, { { u"lesson_id"_s, group }, { u"student_id"_s, student },
                                                      { u"start_date"_s, start } });
        return out;
    }
    static QStringList pointTexts(const QVariantMap &task)
    {
        QStringList out;
        for (const QVariant &v : task.value(u"points"_s).toList())
            out << v.toMap().value(u"text"_s).toString();
        return out;
    }

    void privatePlanNeverBecomesATask()
    {
        // A plan from a note "Nur für mich" (marked as a whole) or with a private range, later
        // made into tasks: nothing private reaches a task's title or point, it goes into the
        // private note; a public block still becomes a task (S4, review round 4)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString covered = m_data->markedPrivate(u"Gespräch mit der Mutter"_s)
                                + u"\n\n**Etüde**\nTakt 1-8 %%Mutter krank%%\n\n**Tonleiter**\nG-Dur"_s;
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, covered, false, QString());
        const QString asTasks = QString::fromUtf8(QJsonDocument::fromVariant(m_data->blocksAsTasks(covered)).toJson());
        const bool done = m_data->planToTasks(plan, covered, QString(), false, QString(), stored(u"plan"_s, plan));
        QString content;
        for (const QVariant &v : m_data->notes(m))
            if (v.toMap().value(u"date"_s).toString() == u"2026-12-15"_s)
                content = v.toMap().value(u"content"_s).toString();
        const QString shown = NoteFormat::publicText(content);
        const QString tasks = QString::fromUtf8(QJsonDocument::fromVariant(m_data->tasksOn(m, u"2026-12-15"_s)).toJson());
        NoteFormat::setPrivateRanges(false);
        QVERIFY(done);
        QVERIFY2(!asTasks.contains(u"Mutter"_s), qPrintable(asTasks));
        QVERIFY2(!tasks.contains(u"Mutter"_s), qPrintable(tasks));
        QVERIFY2(tasks.contains(u"Tonleiter"_s) && tasks.contains(u"Takt 1-8"_s), qPrintable(tasks));
        QVERIFY2(content.contains(u"Gespräch mit der Mutter"_s) && content.contains(u"Mutter krank"_s), qPrintable(content));
        QVERIFY2(!shown.contains(u"Mutter"_s), qPrintable(shown));
    }

    void privateNoteStaysPrivateWhereTheSwitchCannot()
    {
        // A note made from one "Nur für mich" (a copy, a plan) stays private where the switch for
        // the whole note is not allowed – a group lesson, two copies: then as a range. Never a
        // public copy; without ranges it says it could not (S4, review round 4)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString single = screenLesson(u"Lena"_s, &lena);
        const QString a = m_data->addNote(single, u"2026-12-15"_s, u"Gespräch mit der Mutter"_s, false);
        const bool keptSingle = m_data->keepNotePrivate(single, a);
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QString inGroup = groupOf({ { ben, u"2026-09-01"_s } }).first();
        const QString b = m_data->addNote(inGroup, u"2026-12-16"_s, u"Gespräch mit dem Vater"_s, false);
        const bool keptGroup = m_data->keepNotePrivate(inGroup, b);
        const QString groupContent = m_store->get(u"note"_s, b).value(u"content"_s).toString();
        const QString groupShown = NoteFormat::publicText(groupContent);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(keptSingle);
        QCOMPARE(m_store->get(u"note"_s, a).value(u"visibility"_s).toInt(), 1);
        QVERIFY(keptGroup);
        QVERIFY2(groupContent.contains(u"Vater"_s) && !groupShown.contains(u"Vater"_s), qPrintable(groupContent));
        const QString c = m_data->addNote(inGroup, u"2026-12-17"_s, u"Rabatt 20%"_s, false);
        QVERIFY(!m_data->keepNotePrivate(inGroup, c));   // no ranges: cannot, and says so
        QCOMPARE(m_store->get(u"note"_s, c).value(u"content"_s).toString(), u"Rabatt 20%"_s);
        // Another student's note is not touched
        NoteFormat::setPrivateRanges(true);
        const bool foreign = m_data->keepNotePrivate(single, c);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(!foreign);
        QCOMPARE(m_store->get(u"note"_s, c).value(u"content"_s).toString(), u"Rabatt 20%"_s);
    }

    void deletedElsewhereIsSkipped()
    {
        // Another device deleted a point and a task the window or the sheet had loaded: the
        // deletion stays, everything else is saved; a foreign id is still refused (round 4)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString etude = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString p = m_practice->addPoint(etude, u"Takt 1-8"_s);
        const QString scale = m_practice->addTask(card, lena, u"Tonleiter"_s);
        const QString q = m_practice->addPoint(scale, u"G-Dur"_s);
        QVERIFY(m_practice->removePoint(p));   // elsewhere
        QVERIFY(m_practice->removeTask(scale));
        const QVariantMap draft { { u"tasks"_s, QVariantList {
            windowTask(etude, u"Etüde"_s, u"run"_s, { windowPoint(p, u"Takt 1-8"_s, true, false), QVariantMap { { u"text"_s, u"Takt 9-16"_s } } }),
            windowTask(scale, u"Tonleiter"_s, u"run"_s, { windowPoint(q, u"G-Dur"_s, true, false) }),
            QVariantMap { { u"id"_s, u"new:1"_s }, { u"title"_s, u"Lied"_s }, { u"state"_s, u"run"_s }, { u"points"_s, QVariantList() } } } } };
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, draft, QString(), false).isEmpty());
        QStringList titles;
        for (const QVariant &v : m_practice->tasks(card, lena))
            titles << v.toMap().value(u"title"_s).toString();
        QVERIFY2(titles.contains(u"Lied"_s) && !titles.contains(u"Tonleiter"_s), qPrintable(titles.join(u", "_s)));
        QCOMPARE(m_store->get(u"task_point"_s, p).value(u"deleted"_s).toInt(), 1);
        QCOMPARE(pointTexts(m_practice->task(etude)), QStringList { u"Takt 9-16"_s });
        // The sheet: a loaded point deleted elsewhere; the title changed here
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString a = m_practice->addPoint(t, u"Anfang"_s);
        const QString b = m_practice->addPoint(t, u"Schluss"_s);
        const QVariantMap base { { u"title"_s, u"Menuett"_s }, { u"pointIds"_s, QStringList { a, b } } };
        QVERIFY(m_practice->removePoint(a));   // elsewhere
        QVariantMap changed = windowPoint(a, u"Anfang langsam"_s, false, false);
        changed.insert(u"baseText"_s, u"Anfang"_s);
        const QVariantList points { changed, windowPoint(b, u"Schluss"_s, false, false), QVariantMap { { u"text"_s, u"Coda"_s } } };
        QCOMPARE(m_data->savePracticeTask(lena, m, t, u"Menuett G-Dur"_s, points, base), t);
        QCOMPARE(m_store->get(u"task_point"_s, a).value(u"deleted"_s).toInt(), 1);
        QCOMPARE(pointTexts(m_practice->task(t)), (QStringList { u"Schluss"_s, u"Coda"_s }));
        QCOMPARE(m_practice->task(t).value(u"title"_s).toString(), u"Menuett G-Dur"_s);
        // A task deleted elsewhere is not brought back by the sheet
        QVERIFY(m_practice->removeTask(t));
        QVERIFY(m_data->savePracticeTask(lena, m, t, u"Menuett"_s, points, base).isEmpty());
        QCOMPARE(m_store->get(u"practice_task"_s, t).value(u"deleted"_s).toInt(), 1);
        // Another student's deleted task is still foreign
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Gigue"_s);
        QVERIFY(m_practice->removeTask(foreign));
        const QVariantMap stranger { { u"tasks"_s, QVariantList { windowTask(foreign, u"Gigue"_s, u"run"_s, {}) } } };
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-12-15"_s, stranger, QString(), false).isEmpty());
    }

    void taskSheetKeepsAnOrderChangedElsewhere()
    {
        // The order of the points: only an order changed in the sheet is written; one changed
        // on another device meanwhile stays (review round 4)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString t = m_practice->addTask(m_practice->cardOf(m), lena, u"Etüde"_s);
        const QString a = m_practice->addPoint(t, u"A"_s);
        const QString b = m_practice->addPoint(t, u"B"_s);
        const QVariantMap base { { u"title"_s, u"Etüde"_s }, { u"pointIds"_s, QStringList { a, b } } };
        QVERIFY(m_practice->movePoint(b, -1));   // elsewhere: B, A
        const QVariantList same { windowPoint(a, u"A"_s, false, false), windowPoint(b, u"B"_s, false, false) };
        QCOMPARE(m_data->savePracticeTask(lena, m, t, u"Etüde Nr. 2"_s, same, base), t);
        QCOMPARE(pointTexts(m_practice->task(t)), (QStringList { u"B"_s, u"A"_s }));
        // Moved here: counts
        const QVariantMap now { { u"title"_s, u"Etüde Nr. 2"_s }, { u"pointIds"_s, QStringList { b, a } } };
        QCOMPARE(m_data->savePracticeTask(lena, m, t, u"Etüde Nr. 2"_s, same, now), t);
        QCOMPARE(pointTexts(m_practice->task(t)), (QStringList { u"A"_s, u"B"_s }));
    }

    void closingCountsOnlyWhoHadTheLesson()
    {
        // A lesson entered later counts only for the students who had the lesson that day: not
        // for one who joined the group after it; from the first day on for both (round 4)
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-11-01"_s }, { ben, u"2026-12-01"_s } });
        const QString card = m_practice->ensureCard(in.at(0));
        QCOMPARE(m_practice->ensureCard(in.at(1)), card);
        m_practice->closeLesson(m_practice->addLesson(card, u"2026-11-20"_s), at(u"2026-11-20"_s));
        QCOMPARE(m_practice->closings(anna, card).size(), 1);
        QVERIFY(m_practice->closings(ben, card).isEmpty());
        m_practice->closeLesson(m_practice->addLesson(card, u"2026-12-01"_s), at(u"2026-12-01"_s));
        QCOMPARE(m_practice->closings(anna, card).size(), 2);
        QCOMPARE(m_practice->closings(ben, card).size(), 1);
        // The screen: no lesson before the first day (the window, "Vorbereiten", the older API)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);   // since 1.9.
        QVERIFY(m_data->savePracticeLesson(lena, m, u"2026-08-25"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, QString(), false)
                    .isEmpty());
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-08-25"_s, {}, QString()));
        QVERIFY(m_data->completePracticeLesson(lena, m, u"2026-08-25"_s).isEmpty());
        QVERIFY(m_data->practiceLesson(m, u"2026-08-25"_s).value(u"entry_id"_s).toString().isEmpty());
        QVERIFY(!m_data->savePracticeLesson(lena, m, u"2026-09-01"_s, QVariantMap { { u"tasks"_s, QVariantList() } }, QString(), false)
                     .isEmpty());
    }

    void endedLessonRefusesTheLastWays()
    {
        // Decision 18.12.2026 (A) on the ways left (review round 4): the choice of a version,
        // "Aufgaben verwenden" and the older API refuse an ended lesson; through a running lesson
        // sharing the card they still work; a lesson before the end can still be closed
        QString lena;
        const QString ended = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(ended);
        const QString friday = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 4 } });
        const QString running = m_store->create(u"membership"_s, { { u"lesson_id"_s, friday }, { u"student_id"_s, lena },
                                                                   { u"start_date"_s, u"2026-09-01"_s }, { u"card_id"_s, card } });
        const QString t = m_practice->addTask(card, lena, u"Menuett"_s);
        const QString here = conflictOn(card, lena, t);
        QCOMPARE(m_practice->conflicts(lena, card).size(), 1);
        QVERIFY(m_store->update(u"membership"_s, ended, { { u"end_date"_s, u"2026-11-30"_s } }));
        const int closings = m_practice->closings(lena, card).size();
        QVERIFY(m_data->choosePracticeVersion(lena, ended, here).isEmpty());
        QCOMPARE(m_practice->closings(lena, card).size(), closings);
        const bool enabled = m_practice->tasksEnabled(card);
        QVERIFY(!m_data->setPracticeTasksEnabled(ended, !enabled));
        QCOMPARE(m_practice->tasksEnabled(card), enabled);
        QVERIFY(m_data->completePracticeLesson(lena, ended, u"2026-12-08"_s).isEmpty());
        QVERIFY(m_data->practiceLesson(running, u"2026-12-08"_s).value(u"entry_id"_s).toString().isEmpty());
        // Through the running lesson
        QVERIFY(!m_data->choosePracticeVersion(lena, running, here).isEmpty());
        QVERIFY(m_data->setPracticeTasksEnabled(running, !enabled));
        QVERIFY(m_data->setPracticeTasksEnabled(running, enabled));
        QVERIFY(!m_data->completePracticeLesson(lena, ended, u"2026-11-24"_s).isEmpty());   // before the end
        // The model: no choice on a card nobody has any more
        QString mia;
        const QString alone = screenLesson(u"Mia"_s, &mia);
        const QString cardOfMia = m_practice->cardOf(alone);
        const QString herChoice = conflictOn(cardOfMia, mia, m_practice->addTask(cardOfMia, mia, u"Gigue"_s));
        QVERIFY(m_store->update(u"membership"_s, alone, { { u"end_date"_s, u"2026-11-30"_s } }));
        QVERIFY(m_practice->choose(mia, cardOfMia, herChoice, at(u"2026-12-18"_s)).isEmpty());
        QCOMPARE(m_practice->conflicts(mia, cardOfMia).size(), 1);
    }

    void movingTakesOnlyTheStudentsOwnTask()
    {
        // A group card: a task of Ben is not moved through Anna's lesson (round 4)
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString card = m_practice->ensureCard(in.at(0));
        QCOMPARE(m_practice->ensureCard(in.at(1)), card);
        m_practice->addTask(card, ben, u"Kanon"_s);
        const QString second = m_practice->addTask(card, ben, u"Lied"_s);
        const auto order = [&] {
            QStringList ids;
            for (const QVariant &v : m_practice->tasks(card, ben))
                ids << v.toMap().value(u"id"_s).toString();
            return ids;
        };
        const QStringList before = order();
        QVERIFY(!m_data->movePracticeTask(in.at(0), second, -1));
        QCOMPARE(order(), before);
        QVERIFY(!m_data->deletePracticeTask(in.at(0), second));   // nor deleted (round 6)
        QVERIFY(!m_practice->task(second).isEmpty());
        QVERIFY(m_data->movePracticeTask(in.at(1), second, -1));
        QCOMPARE(order().first(), second);
    }

    // ---------------------------------------------------------------- review round 5

    void choosingAPausedVersionKeepsItsEnd()
    {
        // Two versions: one paused the task until 15.1., the other kept it running. Choosing the
        // paused one takes its end day too (it is in the closing), not only the state (round 5)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        const QVariantMap running = m_practice->currentState(mia, card);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-15"_s));
        const QString paused = hold(card, u"2026-11-10"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Active));   // the other device's state came in
        m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(running).toJson()) },
              { u"internal_state"_s, u"{}"_s }, { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(!m_data->choosePracticeVersion(mia, m, paused).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), u"2027-01-15"_s);
        hold(card, u"2026-11-17"_s);   // the next closing keeps it
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), u"2027-01-15"_s);
    }

    void keepingPrivateKeepsEachCopysText()
    {
        // Two copies of a group note, one edited on its own meanwhile: keeping it private marks
        // each copy's own text, never one copy's text over the other (S1, round 5)
        NoteFormat::setPrivateRanges(true);
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString a = m_data->addNote(in.at(0), u"2026-12-16"_s, u"Gespräch mit der Mutter"_s, true);
        QString b;
        for (const QVariant &v : m_data->notes(in.at(1)))
            b = v.toMap().value(u"id"_s).toString();
        QVERIFY(!b.isEmpty() && b != a);
        QVERIFY(m_data->updateNote(b, u"2026-12-16"_s, u"Gespräch mit dem Vater"_s, false, stored(u"note"_s, b), false));   // only this copy
        const bool kept = m_data->keepNotePrivate(in.at(0), a);
        const QString textA = m_store->get(u"note"_s, a).value(u"content"_s).toString();
        const QString textB = m_store->get(u"note"_s, b).value(u"content"_s).toString();
        const QString shownA = NoteFormat::publicText(textA);
        const QString shownB = NoteFormat::publicText(textB);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(kept);
        QVERIFY2(textA.contains(u"Mutter"_s) && !shownA.contains(u"Mutter"_s), qPrintable(textA));
        QVERIFY2(textB.contains(u"Vater"_s) && !textB.contains(u"Mutter"_s) && !shownB.contains(u"Vater"_s), qPrintable(textB));
    }

    void preparationSkipsATaskDeletedElsewhere()
    {
        // "Vorbereiten" marked a task as due that another device deleted meanwhile: the rest is
        // prepared, the deleted one stays deleted; a live task of another card is still refused
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString card = m_practice->cardOf(m);
        const QString gone = m_practice->addTask(card, lena, u"Etüde"_s);
        const QString kept = m_practice->addTask(card, lena, u"Tonleiter"_s);
        QVERIFY(m_practice->removeTask(gone));   // elsewhere
        QVERIFY(m_data->savePracticePreparation(m, u"2026-12-22"_s, { gone, kept }, QString()));
        QCOMPARE(m_data->practiceLesson(m, u"2026-12-22"_s).value(u"due"_s).toStringList(), QStringList { kept });
        QString mia;
        const QString other = screenLesson(u"Mia"_s, &mia);
        const QString foreign = m_practice->addTask(m_practice->cardOf(other), mia, u"Gigue"_s);
        QVERIFY(!m_data->savePracticePreparation(m, u"2026-12-29"_s, { kept, foreign }, QString()));
    }

    void catchUpNeedsAnEndedLesson()
    {
        // An end planned for later: the lesson runs, nothing to catch up yet (round 5)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        QVERIFY(m_store->update(u"membership"_s, m, { { u"end_date"_s, u"2099-01-01"_s } }));
        QCOMPARE(m_data->lastLessonBeforeEnd(m), QString());
    }

    void planToTasksRefusesAPlanChangedMeanwhile()
    {
        // The sheet loaded a public block; meanwhile the plan was marked private elsewhere: the
        // old text must not become a task – the sheet loads again (S4, round 5)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Gespräch mit der Mutter"_s;
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, loaded, false, QString());
        QVERIFY(!m_data->savePlan(m, plan, u"2026-12-15"_s, m_data->markedPrivate(loaded), false, stored(u"plan"_s, plan)).isEmpty());
        const bool done = m_data->planToTasks(plan, loaded, QString(), false, QString(), loaded);
        const QString tasks = QString::fromUtf8(QJsonDocument::fromVariant(m_data->tasksOn(m, u"2026-12-15"_s)).toJson());
        const QString now = m_data->plans(m).value(0).toMap().value(u"content"_s).toString();
        const bool unchanged = m_data->planToTasks(plan, now, QString(), false, QString(), now);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(!done);
        QVERIFY2(!tasks.contains(u"Mutter"_s), qPrintable(tasks));
        QVERIFY(unchanged);   // as loaded: goes through (into the private note)
    }

    void dayOverviewShowsTheNewestPublicNote()
    {
        // The newest note is a private range only: it shows nothing, and an older public note
        // still appears in its place (round 5)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        QVERIFY(m_store->update(u"lesson"_s, m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString(), { { u"active"_s, 1 } }));
        m_data->addNote(m, u"2026-12-08"_s, u"Ton ruhiger"_s, false);
        m_data->addNote(m, u"2026-12-15"_s, u"%%Mutter krank%%"_s, false);
        DocumentService docs(m_data, nullptr);
        const QString html = docs.dayOverviewHtml(u"2026-12-15"_s, 1, 0);
        NoteFormat::setPrivateRanges(false);
        QVERIFY2(html.contains(u"Ton ruhiger"_s), qPrintable(html));
        QVERIFY(!html.contains(u"Mutter"_s));
    }

    void sharingReadsTheNoteAsItIsNow()
    {
        // "Als Nachricht teilen" takes the note as it is now: nothing once it is private or
        // deleted (a menu opened before must not send the old text, S4, round 5)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString note = m_data->addNote(m, u"2026-12-15"_s, u"Tonleiter üben"_s, false);
        QVERIFY(m_data->shareableHomework(note).contains(u"Tonleiter üben"_s));
        QVERIFY(m_data->setNoteVisibility(m, note, true));
        QCOMPARE(m_data->shareableHomework(note), QString());
        QVERIFY(m_data->setNoteVisibility(m, note, false));
        QVERIFY(m_data->deleteNote(note, false));
        QCOMPARE(m_data->shareableHomework(note), QString());
    }

    // ---------------------------------------------------------------- fresh agent before round 6

    void planPreviewLeavesOutWhatIsOnlyForMe()
    {
        // The plan's points on the timetable and the lesson page lie open in the lesson: nothing
        // "Nur für mich" in them; the blocks for "Planen" keep everything (S4)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        m_data->savePlan(m, QString(), u"2026-12-22"_s,
                         m_data->markedPrivate(u"Gespräch mit der Mutter"_s)
                             + u"\n\n**Etüde**\nTakt 1-8 %%Mutter krank%%\n\n**Tonleiter**\nG-Dur"_s,
                         false, QString());
        const QVariantMap plan = m_data->plans(m).value(0).toMap();
        NoteFormat::setPrivateRanges(false);
        const QString points = plan.value(u"points"_s).toStringList().join(u" | "_s);
        QVERIFY2(!points.contains(u"Mutter"_s), qPrintable(points));
        QVERIFY2(points.contains(u"Etüde"_s) && points.contains(u"Tonleiter"_s), qPrintable(points));
        QVERIFY(QString::fromUtf8(QJsonDocument::fromVariant(plan.value(u"blocks"_s)).toJson()).contains(u"Mutter"_s));
    }

    void oldTextDoesNotUndoAPrivateRange()
    {
        // A window loaded the note; meanwhile a sentence was marked "Nur für mich" elsewhere:
        // saving the old text must not make it public again – refused, the window opens again
        // (S4). A change elsewhere without anything private does not block (round 6)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Ton ruhiger. Mutter krank."_s;
        const QString note = m_data->addNote(m, u"2026-12-15"_s, loaded, false);
        QVERIFY(m_data->updateNote(note, u"2026-12-15"_s, u"Ton ruhiger. %%Mutter krank.%%"_s, false, stored(u"note"_s, note), false));   // elsewhere
        const bool overwritten = m_data->updateNote(note, u"2026-12-15"_s, u"Ton ruhiger. Mutter krank. Neu"_s, false, loaded, false);
        const QString now = stored(u"note"_s, note);
        const QString shown = NoteFormat::publicText(now);
        const bool asLoaded = m_data->updateNote(note, u"2026-12-15"_s, now + u" Gut."_s, false, now, false);
        const QString other = m_data->addNote(m, u"2026-12-08"_s, u"Bogen"_s, false);
        QVERIFY(m_data->updateNote(other, u"2026-12-08"_s, u"Bogen gerade"_s, false, stored(u"note"_s, other), false));   // elsewhere, nothing private
        const bool plainChange = m_data->updateNote(other, u"2026-12-08"_s, u"Bogen ruhig"_s, false, u"Bogen"_s, false);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(!overwritten);
        QVERIFY2(!shown.contains(u"Mutter"_s), qPrintable(now));
        QVERIFY(asLoaded);
        QVERIFY(plainChange);
    }

    void aKnownPrivatePartDoesNotBlockAPublicChange()
    {
        // The window shows a note with a part "Nur für mich"; elsewhere only the public part
        // changed: nothing became private, so the last change wins (OP-56). Another private
        // part, a longer one or one more is still refused (S4)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Ton ruhiger. %%Mutter krank.%%"_s;
        const auto saveAfter = [&](const QString &elsewhere) {
            const QString note = m_data->addNote(m, u"2026-12-15"_s, loaded, false);
            if (!m_data->updateNote(note, u"2026-12-15"_s, elsewhere, false, loaded, false))
                return u"not prepared"_s;
            const QString mine = u"Ton ruhiger, Bogen. %%Mutter krank.%%"_s;
            const bool saved = m_data->updateNote(note, u"2026-12-15"_s, mine, false, loaded, false);
            return (saved ? u"saved: "_s : u"refused: "_s) + stored(u"note"_s, note);
        };
        const QString publicChange = saveAfter(u"Ton viel ruhiger. %%Mutter krank.%%"_s);
        const QString madePublic = saveAfter(u"Ton viel ruhiger. Mutter gesund."_s);
        const QString otherPart = saveAfter(u"Ton ruhiger. %%Vater krank.%%"_s);
        const QString longerPart = saveAfter(u"Ton %%ruhiger. Mutter krank.%%"_s);
        const QString oneMore = saveAfter(u"%%Ton ruhiger.%% Bogen %%Mutter krank.%%"_s);
        const QString sameTwice = saveAfter(u"%%Mutter krank.%% Ton. %%Mutter krank.%%"_s);
        // The same words stood publicly as well: which of them became private is not known
        const QString twoPlaces = u"Etüde. %%Etüde.%%"_s;
        const QString both = m_data->addNote(m, u"2026-12-15"_s, twoPlaces, false);
        const bool prepared = m_data->updateNote(both, u"2026-12-15"_s, u"%%Etüde.%% Neu"_s, false, twoPlaces, false);
        const bool alsoPublic = m_data->updateNote(both, u"2026-12-15"_s, twoPlaces, false, twoPlaces, false);
        // The same with spaces the public text tidies away: between the words, at the edges of
        // the part, a no-break space (review round 1 of PR #30, B1)
        QStringList slipped;
        for (const QString &text : { u"Mutter  krank. %%Mutter  krank.%%"_s, u"Mutter krank.%% Mutter krank. %%"_s,
                                     u"Mutter\u00A0krank. %%Mutter\u00A0krank.%%"_s, u"Mutter   krank. %%Mutter   krank.%% Ton"_s }) {
            const QString note = m_data->addNote(m, u"2026-12-15"_s, text, false);
            const QString part = NoteFormat::privateParts(text).value(0);
            if (!m_data->updateNote(note, u"2026-12-15"_s, u"%%"_s + part + u"%% Neu"_s, false, text, false))
                slipped << u"not prepared: "_s + text;
            else if (m_data->updateNote(note, u"2026-12-15"_s, text, false, text, false))
                slipped << text;
        }
        // An empty range hides nothing: it does not block
        const QString blank = u"Ton ruhiger. %% %%"_s;
        const QString hollow = m_data->addNote(m, u"2026-12-15"_s, blank, false);
        const bool blankSaved = m_data->updateNote(hollow, u"2026-12-15"_s, u"Ton viel ruhiger. %% %%"_s, false, blank, false)
                                && m_data->updateNote(hollow, u"2026-12-15"_s, u"Ton ruhiger, Bogen."_s, false, blank, false);
        NoteFormat::setPrivateRanges(false);
        QCOMPARE(publicChange, u"saved: Ton ruhiger, Bogen. %%Mutter krank.%%"_s);
        QCOMPARE(madePublic, u"saved: Ton ruhiger, Bogen. %%Mutter krank.%%"_s);
        QCOMPARE(otherPart, u"refused: Ton ruhiger. %%Vater krank.%%"_s);
        QCOMPARE(longerPart, u"refused: Ton %%ruhiger. Mutter krank.%%"_s);
        QCOMPARE(oneMore, u"refused: %%Ton ruhiger.%% Bogen %%Mutter krank.%%"_s);
        QCOMPARE(sameTwice, u"refused: %%Mutter krank.%% Ton. %%Mutter krank.%%"_s);
        QVERIFY(prepared);
        QVERIFY(!alsoPublic);
        QCOMPARE(slipped, QStringList());
        QVERIFY(blankSaved);
    }

    void planToNoteRefusesAPlanMadePrivateMeanwhile()
    {
        // "Als Notiz speichern" with the blocks the sheet loaded; meanwhile the plan was marked
        // private elsewhere: refused, no public note (S4, round 6)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Gespräch mit der Mutter"_s;
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, loaded, false, QString());
        QVERIFY(!m_data->savePlan(m, plan, u"2026-12-15"_s, m_data->markedPrivate(loaded), false, stored(u"plan"_s, plan)).isEmpty());
        const QString note = m_data->planToNote(plan, loaded, QString(), false, loaded);
        const QString now = m_data->plans(m).value(0).toMap().value(u"content"_s).toString();
        const QString asLoaded = m_data->planToNote(plan, now, QString(), false, now);
        const QString kept = stored(u"note"_s, asLoaded);
        const QString shown = NoteFormat::publicText(kept);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(note.isEmpty());
        QVERIFY(!asLoaded.isEmpty());
        QVERIFY2(kept.contains(u"Mutter"_s) && !shown.contains(u"Mutter"_s), qPrintable(kept));
    }

    void realDataPlanChangedElsewhereStillBecomesTasks()
    {
        // Real data (no ranges): a plan changed elsewhere meanwhile (a typo put right) still
        // becomes tasks as before – the check is for private ranges only (round 6)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, u"Tonleiter"_s, false, QString());
        QVERIFY(!m_data->savePlan(m, plan, u"2026-12-15"_s, u"Tonleitern"_s, false, stored(u"plan"_s, plan)).isEmpty());
        QVERIFY(m_data->planToTasks(plan, u"Tonleiter"_s, QString(), false, QString(), u"Tonleiter"_s));
    }

    void choosingAVersionTakesItsPauseEndAlone()
    {
        // Both versions paused the task, until different days: choosing one takes its day, also
        // when the states agree (round 6)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-29"_s));
        const QVariantMap other = m_practice->currentState(mia, card);
        const QVariantMap otherInside { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"state"_s, int(Practice::Paused) }, { u"paused_until"_s, u"2027-01-29"_s } } } } };
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-15"_s));
        m_practice->addPoint(t, u"Takt 9-16"_s);
        const QString here = hold(card, u"2026-11-10"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-29"_s));   // the other device's day came in
        m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(other).toJson()) },
              { u"internal_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(otherInside).toJson()) },
              { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(!m_data->choosePracticeVersion(mia, m, here).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), u"2027-01-15"_s);
    }

    void choosingAVersionKeepsAPauseSetAfterwards()
    {
        // One version paused the task until 10.1., the other kept it running; during the conflict
        // the teacher paused it without an end. Choosing the paused version keeps her open pause –
        // set after the closings, it stays (second fresh check before round 6)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        const QVariantMap running = m_practice->currentState(mia, card);
        const QVariantMap runningInside { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"state"_s, int(Practice::Active) }, { u"paused_until"_s, QString() } } } } };
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-10"_s));
        const QString paused = hold(card, u"2026-11-10"_s);
        m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(running).toJson()) },
              { u"internal_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(runningInside).toJson()) },
              { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, QString()));   // paused without an end, afterwards
        QVERIFY(!m_data->choosePracticeVersion(mia, m, paused).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), QString());
    }

    // ---------------------------------------------------------------- reviews of round 6: the gate

    void gateRefusesAnOldTextOnEveryPlanPath()
    {
        // A window loaded the plan; meanwhile it was marked "Nur für mich" elsewhere. Saving the
        // old text, finishing it with the old rest, or making a note of it: all refused at the one
        // gate, the plan stays private (S4, review round 6, B1). A change without anything private
        // still goes through – the last change wins (Leitlinien §3)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Gespräch mit der Mutter\nTonleiter"_s;
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-15"_s, loaded, false, QString());
        QVERIFY(!m_data->savePlan(m, plan, u"2026-12-15"_s, u"%%Gespräch mit der Mutter%%\nTonleiter"_s, false,
                                  stored(u"plan"_s, plan)).isEmpty());   // elsewhere
        const QString saved = m_data->savePlan(m, plan, u"2026-12-15"_s, loaded + u"\nEtüde"_s, false, loaded);
        const bool finished = m_data->finishPlan(plan, u"Gespräch mit der Mutter"_s, false, loaded);
        const bool gate = m_data->gateAllows(u"plan"_s, plan, false, loaded, false);
        const QString now = stored(u"plan"_s, plan);
        const QString shown = NoteFormat::publicText(now);
        const QString plain = m_data->savePlan(m, QString(), u"2026-12-22"_s, u"Bogen"_s, false, QString());
        QVERIFY(!m_data->savePlan(m, plain, u"2026-12-22"_s, u"Bogen gerade"_s, false, stored(u"plan"_s, plain)).isEmpty());
        const bool plainChange = !m_data->savePlan(m, plain, u"2026-12-22"_s, u"Bogen ruhig"_s, false, u"Bogen"_s).isEmpty();
        NoteFormat::setPrivateRanges(false);
        QVERIFY(saved.isEmpty());
        QVERIFY(!finished);
        QVERIFY(!gate);
        QVERIFY2(now.contains(u"Mutter"_s) && !shown.contains(u"Mutter"_s), qPrintable(now));
        QVERIFY(plainChange);
    }

    void gateRefusesARowDeletedMeanwhile()
    {
        // A window loaded a note and a plan; both were deleted elsewhere. Saving says so instead of
        // a silent "saved": nothing is written, nothing new is made of the plan (S1, review round
        // 6, B3) – on real data as well (they keep their rows as they are)
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString note = m_data->addNote(m, u"2026-12-15"_s, u"Ton ruhiger"_s, false);
        const QString plan = m_data->savePlan(m, QString(), u"2026-12-22"_s, u"Tonleiter"_s, false, QString());
        QVERIFY(m_data->deleteNote(note, false));
        QVERIFY(m_data->deletePlan(plan, false));
        const int notesBefore = m_data->notes(m).size();
        const bool noteSaved = m_data->updateNote(note, u"2026-12-15"_s, u"Ton ruhiger. Neu"_s, false, u"Ton ruhiger"_s, false);
        const QString planSaved = m_data->savePlan(m, plan, u"2026-12-22"_s, u"Tonleiter, Etüde"_s, false, u"Tonleiter"_s);
        const QString madeNote = m_data->planToNote(plan, u"Tonleiter"_s, QString(), false, u"Tonleiter"_s);
        const bool finished = m_data->finishPlan(plan, u"Etüde"_s, false, u"Tonleiter"_s);
        QVERIFY(!noteSaved);
        QVERIFY(planSaved.isEmpty());
        QVERIFY(madeNote.isEmpty());
        QVERIFY(!finished);
        QCOMPARE(m_data->notes(m).size(), notesBefore);
        QCOMPARE(m_store->get(u"note"_s, note).value(u"content"_s).toString(), u"Ton ruhiger"_s);
        QCOMPARE(m_store->get(u"plan"_s, plan).value(u"deleted"_s).toInt(), 1);
        QCOMPARE(m_store->get(u"plan"_s, plan).value(u"content"_s).toString(), u"Tonleiter"_s);
    }

    void gateLooksAtEveryCopy()
    {
        // "Für alle speichern" writes every copy of a group note. Another copy got text "Nur für
        // mich" of its own: the window (which shows copy A) is refused, copy B keeps it (S4/S1,
        // review round 6, B4). Saving only copy A still goes through
        NoteFormat::setPrivateRanges(true);
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString loaded = u"Gespräch mit den Eltern"_s;
        const QString a = m_data->addNote(in.at(0), u"2026-12-16"_s, loaded, true);
        QString b;
        for (const QVariant &v : m_data->notes(in.at(1)))
            b = v.toMap().value(u"id"_s).toString();
        QVERIFY(!b.isEmpty() && b != a);
        QVERIFY(m_data->updateNote(b, u"2026-12-16"_s, u"Gespräch mit den Eltern %%Vater krank%%"_s, false,
                                   stored(u"note"_s, b), false));   // only this copy, elsewhere
        const bool forAll = m_data->updateNote(a, u"2026-12-16"_s, u"Gespräch mit den Eltern. Neu"_s, true, loaded, false);
        const QString textB = stored(u"note"_s, b);
        const bool onlyA = m_data->updateNote(a, u"2026-12-16"_s, u"Gespräch mit den Eltern. Neu"_s, false, loaded, false);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(!forAll);
        QVERIFY2(textB.contains(u"%%Vater krank%%"_s), qPrintable(textB));
        QVERIFY(onlyA);
    }

    void copyOfANoteMadePrivateMeanwhileStaysPrivate()
    {
        // "Neue Notiz aus dieser" takes the text of an older note. When that note became private,
        // got a range or was deleted since the window loaded it, the new note is kept private
        // (S4, review round 6, B2); unchanged, it is not. Real data know no privacy: never
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Ton ruhiger. Mutter krank."_s;
        const QString source = m_data->addNote(m, u"2026-12-08"_s, loaded, false);
        const bool unchanged = m_data->sourceNowPrivate(source, loaded);
        QVERIFY(m_data->updateNote(source, u"2026-12-08"_s, u"Ton ruhiger. %%Mutter krank.%%"_s, false, loaded, false));   // elsewhere
        const bool range = m_data->sourceNowPrivate(source, loaded);
        const QString whole = m_data->addNote(m, u"2026-12-01"_s, u"Bogen"_s, false);
        QVERIFY(m_data->setNoteVisibility(m, whole, true));
        const bool switched = m_data->sourceNowPrivate(whole, u"Bogen"_s);
        const QString gone = m_data->addNote(m, u"2026-11-24"_s, u"Etüde"_s, false);
        QVERIFY(m_data->deleteNote(gone, false));
        const bool deleted = m_data->sourceNowPrivate(gone, u"Etüde"_s);
        NoteFormat::setPrivateRanges(false);
        const bool realData = m_data->sourceNowPrivate(gone, u"Etüde"_s);
        QVERIFY(!unchanged);
        QVERIFY(range);
        QVERIFY(switched);
        QVERIFY(deleted);
        QVERIFY(!realData);
    }

    void keepingPrivateMarksEveryCopyAlsoWhenOneIsPrivate()
    {
        // Copy A already has the switch "Nur für mich", copy B (a second student came in) does
        // not: keeping it private must still mark copy B, not stop at A (S4, review round 6, B6)
        NoteFormat::setPrivateRanges(true);
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString a = m_data->addNote(in.at(0), u"2026-12-16"_s, u"Gespräch mit der Mutter"_s, true);
        QString b;
        for (const QVariant &v : m_data->notes(in.at(1)))
            b = v.toMap().value(u"id"_s).toString();
        QVERIFY(!b.isEmpty() && b != a);
        QVERIFY(m_store->update(u"note"_s, a, { { u"visibility"_s, 1 } }));
        const bool kept = m_data->keepNotePrivate(in.at(0), a);
        const QString textB = stored(u"note"_s, b);
        const QString shownB = NoteFormat::publicText(textB);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(kept);
        QVERIFY2(textB.contains(u"Mutter"_s) && !shownB.contains(u"Mutter"_s), qPrintable(textB));
    }

    void sharingLeavesOutANoteWithOnlyPrivateText()
    {
        // A public note whose whole text is a range "Nur für mich" has nothing to send: no share,
        // not an empty message (review round 6); real data (no ranges) as before
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString note = m_data->addNote(m, u"2026-12-15"_s, u"%%Mutter krank%%"_s, false);
        const QString mixed = m_data->addNote(m, u"2026-12-08"_s, u"Tonleiter %%Mutter krank%%"_s, false);
        const QString onlyPrivate = m_data->shareableHomework(note);
        const QString part = m_data->shareableHomework(mixed);
        NoteFormat::setPrivateRanges(false);
        QCOMPARE(onlyPrivate, QString());
        QVERIFY2(part.contains(u"Tonleiter"_s), qPrintable(part));
    }

    void choosingAnOpenPauseClearsTheOtherEnd()
    {
        // Both versions paused the task: the chosen one without an end, the other until 29.1.
        // (the row has the other's day). Choosing takes the open pause – the other's end goes
        // (S1, review round 6, B5)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-29"_s));
        const QVariantMap other = m_practice->currentState(mia, card);
        const QVariantMap otherInside { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"state"_s, int(Practice::Paused) }, { u"paused_until"_s, u"2027-01-29"_s } } } } };
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, QString()));
        m_practice->addPoint(t, u"Takt 9-16"_s);
        const QString here = hold(card, u"2026-11-10"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-29"_s));   // the other device's day came in
        m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(other).toJson()) },
              { u"internal_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(otherInside).toJson()) },
              { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(!m_data->choosePracticeVersion(mia, m, here).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), QString());
    }

    void gateNamesItsReason()
    {
        // The window's message follows the reason: gone, private (the note itself), copy (another
        // copy has text "Nur für mich" the window does not show, also one edited on its own before
        // the window opened – "für alle" would lose it). Saving only this copy goes through (fresh
        // check before round 7)
        NoteFormat::setPrivateRanges(true);
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString a = m_data->addNote(in.at(0), u"2026-12-16"_s, u"Gespräch"_s, true);
        QString b;
        for (const QVariant &v : m_data->notes(in.at(1)))
            b = v.toMap().value(u"id"_s).toString();
        QVERIFY(m_data->updateNote(b, u"2026-12-16"_s, u"Gespräch %%Vater krank%%"_s, false, stored(u"note"_s, b), false));   // before the window
        const QString loaded = stored(u"note"_s, a);   // the window opens now
        const QString copy = m_data->gateRefusal(u"note"_s, a, true, loaded, false);
        const QString alone = m_data->gateRefusal(u"note"_s, a, false, loaded, false);
        QVERIFY(m_data->updateNote(a, u"2026-12-16"_s, u"%%Gespräch%%"_s, false, loaded, false));   // elsewhere
        const QString own = m_data->gateRefusal(u"note"_s, a, false, loaded, false);
        QVERIFY(m_data->deleteNote(a, false));
        const QString gone = m_data->gateRefusal(u"note"_s, a, false, loaded, false);
        NoteFormat::setPrivateRanges(false);
        QCOMPARE(copy, u"copy"_s);
        QCOMPARE(alone, QString());
        QCOMPARE(own, u"private"_s);
        QCOMPARE(gone, u"gone"_s);
    }

    void choosingAnOldClosingWithoutEndKeepsTheEnd()
    {
        // A closing from before the pause ends were kept (internal state without "paused_until")
        // says nothing about the end: choosing it keeps the row's day, it does not open the pause
        // (fresh check before round 7)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-29"_s));
        const QVariantMap old { { u"tasks"_s, QVariantList { QVariantMap {   // given as paused
            { u"id"_s, t }, { u"kind"_s, 0 }, { u"points"_s, QVariantList() }, { u"position"_s, 0 },
            { u"state"_s, int(Practice::Paused) }, { u"title"_s, u"Menuett"_s } } } } };
        const QVariantMap oldInside { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"state"_s, int(Practice::Paused) } } } } };   // no end day: the old format
        m_practice->addPoint(t, u"Takt 9-16"_s);
        hold(card, u"2026-11-10"_s);   // this device: paused until 29.1.
        const QString oldClosing = m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(old).toJson()) },
              { u"internal_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(oldInside).toJson()) },
              { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(!m_data->choosePracticeVersion(mia, m, oldClosing).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), u"2027-01-29"_s);
    }

    // ---------------------------------------------------------------- reviews of round 7

    void gateKnowsANoteSwitchedPrivate()
    {
        // A window loaded the public note; elsewhere a sentence was added and the whole note
        // switched "Nur für mich". The old window must not overwrite that text (S1, review round
        // 7, decision 19.12.2026 case 1 A). Counter-checks: a window that loaded it private may
        // save; a public change elsewhere is overwritten (the last change wins)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString loaded = u"Tonleiter üben"_s;
        const QString note = m_data->addNote(m, u"2026-12-15"_s, loaded, false);
        QVERIFY(m_data->updateNote(note, u"2026-12-15"_s, u"Tonleiter üben. Gespräch mit der Mutter"_s, false,
                                   stored(u"note"_s, note), false));   // elsewhere
        QVERIFY(m_data->setNoteVisibility(m, note, true));
        const bool old = m_data->updateNote(note, u"2026-12-15"_s, u"Tonleiter üben langsam"_s, false, loaded, false);
        const QString reason = m_data->gateRefusal(u"note"_s, note, false, loaded, false);
        const QString kept = stored(u"note"_s, note);
        // A window that loaded it private (with "kept"); elsewhere a word is added: the last change wins
        QVERIFY(m_data->updateNote(note, u"2026-12-15"_s, kept + u" Vater"_s, false, kept, true));
        const bool loadedPrivate = m_data->updateNote(note, u"2026-12-15"_s, kept + u" Gut."_s, false, kept, true);
        const QString other = m_data->addNote(m, u"2026-12-08"_s, u"Bogen"_s, false);
        QVERIFY(m_data->updateNote(other, u"2026-12-08"_s, u"Bogen gerade"_s, false, stored(u"note"_s, other), false));
        const bool plain = m_data->updateNote(other, u"2026-12-08"_s, u"Bogen ruhig"_s, false, u"Bogen"_s, false);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(!old);
        QCOMPARE(reason, u"private"_s);
        QVERIFY2(kept.contains(u"Mutter"_s), qPrintable(kept));
        QVERIFY(loadedPrivate);
        QVERIFY(plain);
    }

    void gateKnowsACopyWithTheSwitch()
    {
        // "Für alle": another copy has the switch "Nur für mich" and a text of its own (no range).
        // Writing all copies would lose it: refused with "copy"; this copy alone goes through (S1,
        // review round 7)
        NoteFormat::setPrivateRanges(true);
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString a = m_data->addNote(in.at(0), u"2026-12-16"_s, u"Tonleiter"_s, true);
        QString b;
        for (const QVariant &v : m_data->notes(in.at(1)))
            b = v.toMap().value(u"id"_s).toString();
        QVERIFY(!b.isEmpty() && b != a);
        QVERIFY(m_store->update(u"note"_s, b, { { u"content"_s, u"Gespräch mit der Mutter"_s }, { u"visibility"_s, 1 } }));
        const QString loaded = stored(u"note"_s, a);
        const bool forAll = m_data->updateNote(a, u"2026-12-16"_s, u"Tonleiter langsam"_s, true, loaded, false);
        const QString reason = m_data->gateRefusal(u"note"_s, a, true, loaded, false);
        const QString textB = stored(u"note"_s, b);
        const bool onlyA = m_data->updateNote(a, u"2026-12-16"_s, u"Tonleiter langsam"_s, false, loaded, false);
        NoteFormat::setPrivateRanges(false);
        QVERIFY(!forAll);
        QCOMPARE(reason, u"copy"_s);
        QCOMPARE(textB, u"Gespräch mit der Mutter"_s);
        QVERIFY(onlyA);
    }

    void forAllSkipsACopyDeletedElsewhere()
    {
        // A copy of a group note deleted elsewhere: "für alle" writes the live copies and leaves
        // the deleted one deleted – no refusal (the gate refuses only the row itself; review round 7)
        const QString anna = m_store->create(u"student"_s, { { u"forename"_s, u"Anna"_s } });
        const QString ben = m_store->create(u"student"_s, { { u"forename"_s, u"Ben"_s } });
        const QStringList in = groupOf({ { anna, u"2026-09-01"_s }, { ben, u"2026-09-01"_s } });
        const QString a = m_data->addNote(in.at(0), u"2026-12-16"_s, u"Tonleiter"_s, true);
        QString b;
        for (const QVariant &v : m_data->notes(in.at(1)))
            b = v.toMap().value(u"id"_s).toString();
        QVERIFY(m_data->deleteNote(b, false));
        QVERIFY(m_data->updateNote(a, u"2026-12-16"_s, u"Tonleiter langsam"_s, true, u"Tonleiter"_s, false));
        QCOMPARE(stored(u"note"_s, a), u"Tonleiter langsam"_s);
        QCOMPARE(m_store->get(u"note"_s, b).value(u"deleted"_s).toInt(), 1);
        QCOMPARE(m_store->get(u"note"_s, b).value(u"content"_s).toString(), u"Tonleiter"_s);
    }

    void choosingKeepsAnOpenPauseOverAnOldClosingWithoutEnd()
    {
        // The version not chosen is an old closing without "paused_until"; the chosen one paused
        // until 29.1.; afterwards the teacher paused the task without an end. Missing says nothing:
        // her open pause stays (review round 7, both reviewers)
        QString mia;
        const QString m = screenLesson(u"Mia"_s, &mia);
        const QString card = m_practice->cardOf(m);
        const QString t = m_practice->addTask(card, mia, u"Menuett"_s);
        const QString base = hold(card, u"2026-11-03"_s);
        const QVariantMap old { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"kind"_s, 0 }, { u"points"_s, QVariantList() }, { u"position"_s, 0 },
            { u"state"_s, int(Practice::Paused) }, { u"title"_s, u"Menuett"_s } } } } };
        const QVariantMap oldInside { { u"tasks"_s, QVariantList { QVariantMap {
            { u"id"_s, t }, { u"state"_s, int(Practice::Paused) } } } } };   // no end day: the old format
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, u"2027-01-29"_s));
        m_practice->addPoint(t, u"Takt 9-16"_s);
        const QString chosen = hold(card, u"2026-11-10"_s);   // paused until 29.1.
        m_store->create(u"lesson_close"_s,
            { { u"entry_id"_s, m_practice->addLesson(card, u"2026-11-10"_s) }, { u"card_id"_s, card }, { u"student_id"_s, mia },
              { u"predecessor"_s, base }, { u"kind"_s, 0 },
              { u"public_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(old).toJson()) },
              { u"internal_state"_s, QString::fromUtf8(QJsonDocument::fromVariant(oldInside).toJson()) },
              { u"new_round"_s, 1 }, { u"closed_at"_s, u"2026-11-10T17:00:00.000Z"_s } });
        QCOMPARE(m_practice->conflicts(mia, card).size(), 1);
        QVERIFY(m_practice->setTaskState(t, Practice::Paused, QString()));   // open pause, afterwards
        QVERIFY(!m_data->choosePracticeVersion(mia, m, chosen).isEmpty());
        QCOMPARE(m_practice->task(t).value(u"state"_s).toInt(), int(Practice::Paused));
        QCOMPARE(m_practice->task(t).value(u"paused_until"_s).toString(), QString());
    }

    // ---------------------------------------------------------------- reviews of round 8

    void lessonPreviewLooksPastTwentyPrivateNotes()
    {
        // One public note, then 21 private ones: the preview reads on past them and shows the
        // public note; all private: empty (review round 8)
        NoteFormat::setPrivateRanges(true);
        QString lena;
        const QString m = screenLesson(u"Lena"_s, &lena);
        const QString lesson = m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString();
        m_data->addNote(m, u"2026-06-02"_s, u"Tonleiter"_s, false);
        QDate day(2026, 7, 1);
        for (int i = 0; i < 21; ++i, day = day.addDays(7))
            m_data->addNote(m, day.toString(Qt::ISODate), u"%%Privat %1%%"_s.arg(i), false);
        const QVariantMap preview = m_data->lesson(lesson).value(u"students"_s).toList().value(0).toMap();
        QString ben;
        const QString other = screenLesson(u"Ben"_s, &ben);
        const QString otherLesson = m_store->get(u"membership"_s, other).value(u"lesson_id"_s).toString();
        day = QDate(2026, 7, 1);
        for (int i = 0; i < 21; ++i, day = day.addDays(7))
            m_data->addNote(other, day.toString(Qt::ISODate), u"%%Privat %1%%"_s.arg(i), false);
        const QVariantMap allPrivate = m_data->lesson(otherLesson).value(u"students"_s).toList().value(0).toMap();
        NoteFormat::setPrivateRanges(false);
        QCOMPARE(preview.value(u"lastNote"_s).toString(), u"Tonleiter"_s);
        QCOMPARE(preview.value(u"lastNoteDate"_s).toString(), u"2026-06-02"_s);
        QCOMPARE(allPrivate.value(u"lastNote"_s).toString(), QString());
    }

    void productiveSchemaHasNoHistory()
    {
        delete m_practice;
        m_practice = nullptr;
        delete m_data;
        m_data = nullptr;
        Database db;
        QVERIFY(db.open(m_dir.filePath(u"productive.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        Practice practice(&data);
        QVERIFY(practice.history(u"s"_s, u"c"_s).isEmpty());
        // A note "only for me" needs the field of schema 9: nothing is written
        const QString m = store.create(u"membership"_s, { { u"student_id"_s, store.create(u"student"_s, {}) } });
        QVERIFY(!data.setNoteVisibility(m, data.addNote(m, u"2026-12-15"_s, u"Notiz"_s, false), true));
    }
};

QTEST_GUILESS_MAIN(TestPracticeHistory)
#include "tst_practice_history.moc"
