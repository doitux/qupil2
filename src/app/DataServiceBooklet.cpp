// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The practice book with the task model of schema 9 (docs/student-app.md, format 2): what goes
// to the student and what comes back. Only what Practice::studentState() gives leaves here.

#include "DataService.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

#include "Clock.h"
#include "AnswerMerge.h"
#include "OldAppName.h"
#include "Practice.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace {

constexpr int kDaysKept = 120;   // practice days older than that are dropped

//! The practice days, without those of long ago
QJsonObject daysOf(const QVariantMap &coupling)
{
    QJsonObject days = QJsonDocument::fromJson(coupling.value(u"practice_days"_s).toString().toUtf8()).object();
    const QString oldest = Qupil::Clock::today().addDays(-kDaysKept).toString(Qt::ISODate);
    for (const QString &day : days.keys())
        if (day < oldest)
            days.remove(day);
    return days;
}

bool daysAllowed(const QVariantMap &coupling)
{
    return coupling.value(u"allow_days"_s).toInt() != 0;
}

//! Asked only where the folder takes answers; what came through another folder counts all the same
bool daysAsked(const QVariantMap &coupling)
{
    return coupling.value(u"receives"_s, 1).toInt() != 0 && daysAllowed(coupling);
}

} // namespace

bool DataService::mayStillCome(double saidAt) const
{
    return saidAt > answersWaitSince();
}

double DataService::answersWaitSince() const
{
    return double(Qupil::Clock::now().addDays(-kDaysKept).toMSecsSinceEpoch());
}

bool DataService::bookletReady(const QString &studentId) const
{
    for (const QString &m : bookletMemberships(studentId))
        if (!m_practice->cardIsHere(m) || !m_practice->stateIsKnown(studentId, m_practice->cardOf(m)))
            return false;
    return true;
}

QJsonObject DataService::practiceBooklet(const QString &studentId, const QString &couplingId) const
{
    const QVariantMap c = couplingOfBooklet(studentId, couplingId);
    if (c.isEmpty() || !m_practice->available() || !bookletReady(studentId))
        return {};
    const QStringList memberships = bookletMemberships(studentId);
    QJsonObject book = bookletFrame(c, memberships);
    book.insert(u"format"_s, 2);
    QJsonObject allow = book.value(u"allow"_s).toObject();
    allow.insert(u"days"_s, daysAsked(c));
    book.insert(u"allow"_s, allow);

    // The cards with something given or a lesson held, in the order of the week
    struct Card
    {
        QString id;
        QList<int> weekdays;
        QString start;
        int kind = 1;   // of the lesson: 1 single, 2 group, 3 ensemble
    };
    QList<Card> cards;
    for (const QString &m : memberships) {
        const QString id = m_practice->cardOf(m);
        if (id.isEmpty())
            continue;
        const QVariantMap lesson = m_store->get(u"lesson"_s, m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString());
        auto it = std::find_if(cards.begin(), cards.end(), [&id](const Card &known) { return known.id == id; });
        if (it == cards.end())
            it = cards.insert(cards.end(), Card { id, {}, {}, lesson.value(u"kind"_s, 1).toInt() });
        const int weekday = lesson.value(u"weekday"_s).toInt();
        if (lesson.value(u"irregular"_s).toInt() != 0 || it->weekdays.contains(weekday))
            continue;
        if (it->weekdays.isEmpty() || weekday < it->weekdays.first())
            it->start = lesson.value(u"start_time"_s).toString();
        it->weekdays << weekday;
        std::sort(it->weekdays.begin(), it->weekdays.end());
    }
    std::stable_sort(cards.begin(), cards.end(), [](const Card &a, const Card &b) {
        const int dayA = a.weekdays.isEmpty() ? 7 : a.weekdays.first();
        const int dayB = b.weekdays.isEmpty() ? 7 : b.weekdays.first();
        return dayA != dayB ? dayA < dayB : a.start < b.start;
    });

    QJsonArray cardArray;
    QJsonArray answers;
    for (const Card &card : std::as_const(cards)) {
        const QVariantList given = m_practice->studentState(studentId, card.id).value(u"tasks"_s).toList();
        // A lesson that gave nothing says when it was: the practice days count since then
        // (decision 24.12.2026, B). The student is coupled, so the card has tasks whatever its own
        // switch says (D-36, I-28)
        const QString last = m_practice->lastLesson(studentId, card.id);
        if (given.isEmpty() && (last.isEmpty() || !daysAsked(c)))
            continue;
        const QString round = m_practice->activeRound(studentId, card.id);
        const QString entry = m_practice->closing(round).value(u"entry_id"_s).toString();
        QJsonArray tasks;
        for (const QVariant &v : given) {
            const QVariantMap t = v.toMap();
            const QString id = t.value(u"id"_s).toString();
            const int state = t.value(u"state"_s).toInt();
            // An answer is asked for where the round gave the task (D-15)
            const bool asks = state == Practice::Active && t.value(u"round"_s).toBool() && !round.isEmpty();
            QJsonArray points;
            for (const QVariant &pv : t.value(u"points"_s).toList()) {
                const QVariantMap p = pv.toMap();
                points.append(QJsonObject { { u"id"_s, p.value(u"id"_s).toString() }, { u"text"_s, p.value(u"text"_s).toString() },
                                            { u"done"_s, p.value(u"done_on"_s).toString() } });
            }
            QJsonObject o { { u"id"_s, id },
                            { u"title"_s, t.value(u"title"_s).toString() },
                            { u"kind"_s, t.value(u"kind"_s).toInt() == Practice::ToDo ? u"todo"_s : u"practice"_s },
                            { u"state"_s, state == Practice::Finished ? u"done"_s : state == Practice::Paused ? u"paused"_s : u"active"_s },
                            { u"answer"_s, asks },
                            { u"since"_s, state == Practice::Active ? m_practice->givenSince(studentId, id) : QString() },
                            { u"points"_s, points } };
            if (state == Practice::Paused)
                o.insert(u"until"_s, m_store->get(u"practice_task"_s, id).value(u"paused_until"_s).toString());
            tasks.append(o);
            if (!asks)
                continue;
            for (const QVariant &fv : m_practice->feedback(id, studentId)) {
                QJsonObject answer = QJsonObject::fromVariantMap(fv.toMap());
                if (answer.value(u"round"_s).toString() != round)
                    continue;
                answer.insert(u"task"_s, id);
                answer.insert(u"at"_s, fv.toMap().value(u"at"_s).toDouble());
                answers.append(answer);
            }
        }
        QJsonArray weekdays;
        for (const int day : card.weekdays)
            weekdays.append(day);
        cardArray.append(QJsonObject { { u"id"_s, card.id }, { u"lesson"_s, card.kind == 3 ? u"ensemble"_s : card.kind == 2 ? u"group"_s : u"single"_s }, { u"weekdays"_s, weekdays },
                                       { u"start"_s, card.start }, { u"round"_s, round },
                                       { u"date"_s, m_store->get(u"lesson_entry"_s, entry).value(u"date"_s).toString() },
                                       { u"last"_s, last },
                                       { u"tasks"_s, tasks } });
    }
    book.insert(u"cards"_s, cardArray);
    book.insert(u"answers"_s, answers);
    if (daysAsked(c))
        book.insert(u"days"_s, daysOf(c));
    return book;
}

QList<QJsonObject> DataService::bookletContents(const QString &studentId, const QString &couplingId) const
{
    QList<QJsonObject> files;
    for (const QJsonObject &book : { practiceBooklet(studentId, couplingId), bookletContent(studentId, couplingId) })
        if (!book.isEmpty())
            files << book;
    return files;
}

QJsonObject DataService::practiceBookletForOldApps(const QString &studentId, const QString &couplingId) const
{
    // Made from format 2, so both say the same and nothing else can leave
    const QJsonObject book = practiceBooklet(studentId, couplingId);
    if (book.isEmpty())
        return {};
    QJsonArray tasks;
    QHash<QString, QString> names;   // task -> its name in this round
    for (const QJsonValue &cv : book.value(u"cards"_s).toArray()) {
        const QJsonObject card = cv.toObject();
        for (const QJsonValue &tv : card.value(u"tasks"_s).toArray()) {
            const QJsonObject t = tv.toObject();
            // All that is running; also what no round asks about (added after a lesson without
            // tasks): given is given. Its name says so, and an answer to it is for no round
            const bool asks = t.value(u"answer"_s).toBool();
            if (t.value(u"state"_s).toString() != u"active")
                continue;
            const QString id = t.value(u"id"_s).toString();
            names.insert(id, Qupil::Booklet::oldAppName(id, asks ? card.value(u"round"_s).toString() : QString()));
            QJsonArray hints;
            for (const QJsonValue &p : t.value(u"points"_s).toArray())
                if (p.toObject().value(u"done"_s).toString().isEmpty())
                    hints.append(p.toObject().value(u"text"_s));
            const QString date = card.value(asks ? u"date"_s : u"last"_s).toString();
            QJsonObject o { { u"id"_s, names.value(id) }, { u"date"_s, date }, { u"since"_s, t.value(u"since"_s) },
                                       { u"title"_s, t.value(u"title"_s) }, { u"hints"_s, hints }, { u"kind"_s, t.value(u"kind"_s) } };
            if (!asks)   // the app of now shows no choices; one of before does not know it
                o.insert(u"answer"_s, false);
            tasks.append(o);
        }
    }
    QJsonObject feedback;
    for (const QJsonValue &v : book.value(u"answers"_s).toArray()) {
        const QJsonObject a = v.toObject();
        const int practised = a.value(u"practised"_s).toInt();
        feedback.insert(names.value(a.value(u"task"_s).toString()),
                        QJsonObject { { u"practiced"_s, practised > Practice::Much ? 0 : practised },   // "not at all" is new
                                      { u"works"_s, a.value(u"works"_s) }, { u"done"_s, a.value(u"done"_s) }, { u"at"_s, a.value(u"at"_s) } });
    }
    // "answers" stay in it: an old app does not look at them, a new one that finds only this file
    // reads there how old each word is (StudentApp::answerFor)
    QJsonObject old = book;
    old.insert(u"format"_s, 1);
    for (const QString &key : { u"cards"_s, u"days"_s })
        old.remove(key);
    QJsonObject allow = old.value(u"allow"_s).toObject();
    allow.remove(u"days"_s);
    old.insert(u"allow"_s, allow);
    old.insert(u"tasks"_s, tasks);
    old.insert(u"feedback"_s, feedback);
    return old;
}

bool DataService::applyAnswers(const QString &studentId, const QVariantList &answers, const QVariantMap &days, bool *kept)
{
    const QVariantMap c = coupling(studentId);
    if (kept)   // without the task model they cannot be stored here: they wait for a device that can
        *kept = !c.isEmpty() && (m_practice->available() || (answers.isEmpty() && days.isEmpty()));
    if (c.isEmpty() || !m_practice->available())
        return false;
    bool news = false;
    // What is refused can be for a task, a lesson or a correction another device of the teacher
    // made, not here yet: it waits. Not for a task that was removed (its record stays) or is another
    // student's – that one never will be taken. A record that does not say whose it is, is not all
    // here yet: a change of it came before it (review round 9)
    bool waiting = false;
    const auto never = [&](const QString &task) {
        const QVariantMap t = m_store->get(u"practice_task"_s, task);
        const QString whose = t.value(u"student_id"_s).toString();
        return !t.isEmpty() && (t.value(u"deleted"_s).toInt() != 0 || (!whose.isEmpty() && whose != studentId));
    };
    const auto newest = [](const QVariantMap &times) {
        double at = 0;
        for (const QVariant &v : times)
            at = std::max(at, v.typeId() == QMetaType::Bool ? 0 : v.toDouble());
        return at;
    };
    // What the teacher sees; that a word was said again, or one that does not count, is no news
    const auto chosen = [&](const QString &task, const QString &round) {
        const QJsonObject a = m_practice->answer(task, studentId, round);
        return QJsonObject { { u"practised"_s, a.value(u"practised"_s).toInt() }, { u"works"_s, a.value(u"works"_s).toInt() },
                             { u"done"_s, a.value(u"done"_s).toBool() } };
    };
    m_store->beginBatch();
    // Every device's word is kept as it was said, with the time of each part; which of them counts
    // is decided by mergeAnswers() (AnswerMerge.h), here as in the student's app. A missing part
    // says nothing: a device that never saw the other answer does not take it away
    for (const QVariant &v : answers) {
        const QVariantMap a = v.toMap();
        const bool old = a.contains(u"name"_s);
        const auto [task, round] = old ? Qupil::Booklet::taskAndRoundOf(a.value(u"name"_s).toString())
                                       : std::pair(a.value(u"task"_s).toString(), a.value(u"round"_s).toString());
        QVariantMap times;
        for (const QString &part : Qupil::Booklet::answerParts())
            if (const double at = Qupil::Booklet::saidAt(QJsonObject::fromVariantMap(a), part); at > 0)
                times.insert(part, at);
        // Without a round it is for no lesson: a task only shown, answered in an app of before
        if (times.isEmpty() || round.isEmpty())
            continue;
        if (old)
            times.insert(u"old"_s, true);
        // Refuses what is not of this student, not of this round, or a value nobody can choose.
        // News is what changes the answer shown; an older word is kept without a message
        const QJsonObject before = chosen(task, round);
        const bool taken = m_practice->recordFeedback(task, studentId, round, a.value(u"practised"_s).toInt(), a.value(u"works"_s).toInt(),
                                                       a.value(u"done"_s).toBool(), 0, times);
        waiting = waiting || (!taken && mayStillCome(newest(times)) && !never(task));
        news = news || chosen(task, round) != before;
    }
    bool ok = true;
    bool newDays = false;
    if (daysAllowed(c)) {
        const QDate today = Qupil::Clock::today();
        QJsonObject known = daysOf(c);
        for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
            const QDate day = QDate::fromString(it.key(), Qt::ISODate);
            const QJsonObject theirs = Qupil::Booklet::wordOfADay(QJsonObject::fromVariantMap(it.value().toMap()));
            // A day further: the student's phone may be in another time zone
            if (theirs.isEmpty() || !day.isValid() || day > today.addDays(1) || day < today.addDays(-kDaysKept)
                || !Qupil::Booklet::dayCounts(theirs, known.value(it.key()).toObject()))
                continue;
            known.insert(it.key(), theirs);
            newDays = true;
        }
        if (newDays) {
            ok = m_store->update(u"coupling"_s, c.value(u"id"_s).toString(),
                                 { { u"practice_days"_s, QString::fromUtf8(QJsonDocument(known).toJson(QJsonDocument::Compact)) } });
        }
    }
    ok = m_store->endBatch(ok) && ok;
    if (kept)
        *kept = ok && !waiting;
    return ok && (newDays || news);
}

QVariantMap DataService::practiceDays(const QString &studentId, const QString &cardId) const
{
    const QVariantMap c = coupling(studentId);
    if (c.isEmpty() || !m_practice->available() || !daysAllowed(c))
        return {};
    // Since the card's own last lesson (decision 24.12.2026, B), also when that began no round;
    // the day of the lesson was practised for it, not after it
    const QString since = m_practice->lastLesson(studentId, cardId);
    QStringList days;
    const QJsonObject known = daysOf(c);
    for (auto it = known.constBegin(); it != known.constEnd(); ++it)
        if (it.value().toObject().value(u"on"_s).toBool() && !since.isEmpty() && it.key() > since)
            days << it.key();
    days.sort();
    // Within a week of the lesson the weekdays say it; after that they would repeat
    QStringList names;
    const bool near = days.isEmpty() || QDate::fromString(since, Qt::ISODate).daysTo(QDate::fromString(days.last(), Qt::ISODate)) <= 7;
    for (const QString &day : std::as_const(days))
        names << (near ? formatDate(day, true).section(u',', 0, 0) : formatDate(day));
    return { { u"since"_s, since }, { u"days"_s, days }, { u"text"_s, names.join(u", "_s) } };
}
