// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

// Phase 3: what the teacher's history says about each lesson (decision 17.12.2026: the
// history shows per lesson what came new, what was done – single points too – what goes
// on, and the feedback of the practice phase after it) and the feedback level "not at all"
// (decision 17.12.2026). Written before the code (guidelines, rule 2). Invented data only.

#include <QTemporaryDir>
#include <QTest>

#include "DataService.h"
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

    QString singleCard(const QString &name, QString *student)
    {
        *student = m_store->create(u"student"_s, { { u"forename"_s, name }, { u"surname"_s, u"Beispiel"_s } });
        const QString lesson = m_store->create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 },
                                                             { u"start_time"_s, u"15:00"_s }, { u"end_time"_s, u"15:45"_s } });
        const QString m = m_store->create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, *student },
                                                             { u"start_date"_s, u"2026-09-01"_s } });
        return m_practice->ensureCard(m);
    }
    static QDateTime at(const QString &day) { return QDateTime(QDate::fromString(day, Qt::ISODate), QTime(16, 0)); }
    QString hold(const QString &card, const QString &day)
    {
        return m_practice->closeLesson(m_practice->addLesson(card, day), at(day)).value(0);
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
    }
};

QTEST_GUILESS_MAIN(TestPracticeHistory)
#include "tst_practice_history.moc"
