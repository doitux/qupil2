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
    return coupling.value(u"receives"_s, 1).toInt() != 0 && coupling.value(u"allow_days"_s).toInt() != 0;
}

} // namespace

bool DataService::bookletReady(const QString &studentId) const
{
    for (const QString &m : bookletMemberships(studentId))
        if (!m_practice->stateIsKnown(studentId, m_practice->cardOf(m)))
            return false;
    return true;
}

QJsonObject DataService::practiceBooklet(const QString &studentId) const
{
    const QVariantMap c = coupling(studentId);
    if (c.isEmpty() || !m_practice->available() || !bookletReady(studentId))
        return {};
    const QStringList memberships = bookletMemberships(studentId);
    QJsonObject book = bookletFrame(c, memberships);
    book.insert(u"format"_s, 2);
    QJsonObject allow = book.value(u"allow"_s).toObject();
    allow.insert(u"days"_s, daysAllowed(c));
    book.insert(u"allow"_s, allow);

    // The cards with something given, in the order of the week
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
        if (given.isEmpty())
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
                                       { u"last"_s, m_practice->lastLesson(studentId, card.id) },
                                       { u"tasks"_s, tasks } });
    }
    book.insert(u"cards"_s, cardArray);
    book.insert(u"answers"_s, answers);
    if (daysAllowed(c))
        book.insert(u"days"_s, daysOf(c));
    return book;
}

QList<QJsonObject> DataService::bookletContents(const QString &studentId) const
{
    QList<QJsonObject> files;
    for (const QJsonObject &book : { practiceBooklet(studentId), bookletContent(studentId) })
        if (!book.isEmpty())
            files << book;
    return files;
}

QJsonObject DataService::practiceBookletForOldApps(const QString &studentId) const
{
    // Made from format 2, so both say the same and nothing else can leave
    const QJsonObject book = practiceBooklet(studentId);
    if (book.isEmpty())
        return {};
    QJsonArray tasks;
    QHash<QString, QString> names;   // task -> its name in this round
    for (const QJsonValue &cv : book.value(u"cards"_s).toArray()) {
        const QJsonObject card = cv.toObject();
        for (const QJsonValue &tv : card.value(u"tasks"_s).toArray()) {
            const QJsonObject t = tv.toObject();
            if (!t.value(u"answer"_s).toBool())
                continue;
            const QString id = t.value(u"id"_s).toString();
            names.insert(id, Qupil::Booklet::oldAppName(id, card.value(u"round"_s).toString()));
            QJsonArray hints;
            for (const QJsonValue &p : t.value(u"points"_s).toArray())
                if (p.toObject().value(u"done"_s).toString().isEmpty())
                    hints.append(p.toObject().value(u"text"_s));
            const QString date = card.value(u"date"_s).toString();
            tasks.append(QJsonObject { { u"id"_s, names.value(id) }, { u"date"_s, date }, { u"since"_s, t.value(u"since"_s) },
                                       { u"title"_s, t.value(u"title"_s) }, { u"hints"_s, hints }, { u"kind"_s, t.value(u"kind"_s) } });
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
    QJsonObject old = book;
    old.insert(u"format"_s, 1);
    for (const QString &key : { u"cards"_s, u"answers"_s, u"days"_s })
        old.remove(key);
    QJsonObject allow = old.value(u"allow"_s).toObject();
    allow.remove(u"days"_s);
    old.insert(u"allow"_s, allow);
    old.insert(u"tasks"_s, tasks);
    old.insert(u"feedback"_s, feedback);
    return old;
}

QPair<QString, QString> DataService::taskAndRound(const QString &studentId, const QString &oldAppName) const
{
    const QString task = oldAppName.section(u'~', 0, 0);
    QString round;
    for (const QVariant &v : m_practice->closings(studentId, m_store->get(u"practice_task"_s, task).value(u"card_id"_s).toString())) {
        const QString id = v.toMap().value(u"id"_s).toString();
        if (Qupil::Booklet::oldAppName(task, id) == oldAppName)
            round = id;
    }
    return { task, round };
}

bool DataService::applyAnswers(const QString &studentId, const QVariantList &answers, const QVariantMap &days)
{
    const QVariantMap c = coupling(studentId);
    if (c.isEmpty() || !m_practice->available())
        return false;
    // What every device said, per task and round. Which of it counts is decided here and nowhere
    // else: per part (practised, works, done) the newest word. A part that is missing says nothing –
    // a device that never saw the other answer does not take it away
    QMap<QPair<QString, QString>, QVariantList> said;
    for (const QVariant &v : answers) {
        const QVariantMap a = v.toMap();
        const bool old = a.contains(u"name"_s);
        const QPair<QString, QString> key = old ? taskAndRound(studentId, a.value(u"name"_s).toString())
                                                : QPair<QString, QString>(a.value(u"task"_s).toString(), a.value(u"round"_s).toString());
        const int practised = a.value(u"practised"_s).toInt();
        const int works = a.value(u"works"_s).toInt();
        if (key.first.isEmpty() || key.second.isEmpty() || a.value(u"at"_s).toDouble() <= 0 || practised < Practice::NotChosen
            || practised > Practice::NotAtAll || works < 0 || works > 3)
            continue;   // a value nobody can choose is no answer
        said[key] << a;
    }
    bool newAnswers = false;
    m_store->beginBatch();
    for (auto it = said.constBegin(); it != said.constEnd(); ++it) {
        const auto &[task, round] = it.key();
        QVariantList list;
        // What is stored does not know any more what was said and what was missing: only what was
        // chosen counts as said. Taken back on purpose it comes again in the device's file
        QVariantMap known;
        for (const QVariant &v : m_practice->feedback(task, studentId))
            if (v.toMap().value(u"round"_s).toString() == round)
                known = v.toMap();
        if (!known.isEmpty()) {
            QVariantMap stored { { u"at"_s, known.value(u"at"_s) } };
            for (const QString &part : { u"practised"_s, u"works"_s, u"done"_s })
                if (known.value(part).toInt() != 0)
                    stored.insert(part, known.value(part));
            list << stored;
        }
        list << it.value();
        std::stable_sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
            const QVariantMap x = a.toMap();
            const QVariantMap y = b.toMap();
            // The same instant on two devices: any order, but the same everywhere
            const double atX = x.value(u"at"_s).toDouble();
            const double atY = y.value(u"at"_s).toDouble();
            return atX != atY ? atX < atY
                              : std::pair(x.value(u"practised"_s).toInt(), x.value(u"works"_s).toInt()) < std::pair(y.value(u"practised"_s).toInt(), y.value(u"works"_s).toInt());
        });
        QVariantMap now;
        for (const QVariant &v : std::as_const(list)) {
            const QVariantMap a = v.toMap();
            for (const QString &part : { u"practised"_s, u"works"_s, u"done"_s }) {
                // "Not at all" is "nothing chosen" in an old app: its nothing does not take it away
                const bool unknown = part == u"practised" && a.contains(u"name"_s) && a.value(part).toInt() == Practice::NotChosen
                                     && now.value(part).toInt() == Practice::NotAtAll;
                if (a.contains(part) && !unknown)
                    now.insert(part, a.value(part));
            }
            now.insert(u"at"_s, a.value(u"at"_s));
        }
        const auto same = [&known, &now](const QString &part) { return known.value(part).toInt() == now.value(part).toInt(); };
        if (!known.isEmpty() && same(u"practised"_s) && same(u"works"_s) && same(u"done"_s)
            && known.value(u"at"_s).toLongLong() == qint64(now.value(u"at"_s).toDouble()))
            continue;
        // Refuses what is not of this student or not of this round
        newAnswers = m_practice->recordFeedback(task, studentId, round, now.value(u"practised"_s).toInt(), now.value(u"works"_s).toInt(),
                                                now.value(u"done"_s).toBool(), qint64(now.value(u"at"_s).toDouble()))
                     || newAnswers;
    }
    bool ok = true;
    bool newDays = false;
    if (daysAllowed(c)) {
        const QDate today = Qupil::Clock::today();
        QJsonObject known = daysOf(c);
        for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
            const QDate day = QDate::fromString(it.key(), Qt::ISODate);
            const QVariantMap theirs = it.value().toMap();
            const double at = theirs.value(u"at"_s).toDouble();
            // A day further: the student's phone may be in another time zone
            if (!day.isValid() || day > today.addDays(1) || day < today.addDays(-kDaysKept) || at <= 0
                || at <= known.value(it.key()).toObject().value(u"at"_s).toDouble())
                continue;
            known.insert(it.key(), QJsonObject { { u"on"_s, theirs.value(u"on"_s).toBool() }, { u"at"_s, at } });
            newDays = true;
        }
        if (newDays) {
            ok = m_store->update(u"coupling"_s, c.value(u"id"_s).toString(),
                                 { { u"practice_days"_s, QString::fromUtf8(QJsonDocument(known).toJson(QJsonDocument::Compact)) } });
        }
    }
    return m_store->endBatch(ok) && ok && (newDays || newAnswers);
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
