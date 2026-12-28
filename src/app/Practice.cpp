// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "Practice.h"

#include <climits>

#include <functional>

#include "AnswerMerge.h"
#include "Clock.h"
#include "DataService.h"
#include "Database.h"
#include "Ids.h"
#include "Store.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonObject>
#include <QSet>
#include <QUuid>

#include <algorithm>

using namespace Qt::StringLiterals;
using Qupil::Store;

namespace {

//! Namespace of the deterministic card ids (UUIDv5): every device makes the same id
const QUuid kCardNamespace(u"3b0f6c9e-6a4e-4a53-9c5e-2f1d7f0a6b21"_s);

QString toJson(const QVariant &value)
{
    return QString::fromUtf8(QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact));
}

QVariant fromJson(const QString &text)
{
    return text.isEmpty() ? QVariant() : QJsonDocument::fromJson(text.toUtf8()).toVariant();
}

// A list as given: the order is the position (I-14), for tasks and their points
QVariantList numbered(QVariantList list, bool withPoints)
{
    for (int i = 0; i < list.size(); ++i) {
        QVariantMap e = list.at(i).toMap();
        e.insert(QStringLiteral("position"), i);
        if (withPoints)
            e.insert(QStringLiteral("points"), numbered(e.value(QStringLiteral("points")).toList(), false));
        list[i] = e;
    }
    return list;
}

//! The internal state of a closing; "resting": the lesson was held with resting task management
QVariantMap internalOf(const QVariantList &tasks, bool active)
{
    QVariantMap out { { u"tasks"_s, tasks } };
    if (!active)
        out.insert(u"resting"_s, true);
    return out;
}

//! The tasks of a closing's internal state, to go on in another closing. One from a lesson with
//! resting tasks was not given by it: each keeps that mark until a correction gives it
QVariantList internalTasks(const QVariantMap &closing)
{
    const QVariantMap state = fromJson(closing.value(QStringLiteral("internal_state")).toString()).toMap();
    QVariantList out = state.value(QStringLiteral("tasks")).toList();
    if (state.value(QStringLiteral("resting")).toBool())
        for (QVariant &v : out) {
            QVariantMap t = v.toMap();
            t.insert(QStringLiteral("resting"), true);
            v = t;
        }
    return out;
}

QVariantMap findById(const QVariantList &list, const QString &id)
{
    for (const QVariant &v : list)
        if (v.toMap().value(u"id"_s).toString() == id)
            return v.toMap();
    return {};
}

bool isLive(const QVariantMap &record)
{
    return !record.isEmpty() && record.value(u"deleted"_s).toInt() == 0;
}

} // namespace

Practice::Practice(DataService *data, QObject *parent)
    : QObject(parent)
    , m_data(data)
{
}

bool Practice::available() const
{
    const Qupil::Database *db = m_data->m_store->database();
    return db->isOpen() && db->schemaVersion() >= 9;
}

// ------------------------------------------------------------------ cards

QString Practice::rootCard(const QString &cardId) const
{
    // Follows merged_into (linked cards); a guard against cycles from conflicting devices
    QString id = cardId;
    QSet<QString> seen;
    while (!id.isEmpty() && !seen.contains(id)) {
        seen.insert(id);
        const QVariantMap card = m_data->m_store->get(u"lesson_card"_s, id);
        const QString next = card.value(u"merged_into"_s).toString();
        if (next.isEmpty())
            return isLive(card) ? id : QString();
        id = next;
    }
    return {};
}

QStringList Practice::cardFamily(const QString &cardId) const
{
    // The card and every card linked into it (their closings count here, I-23)
    QStringList family { cardId };
    for (qsizetype i = 0; i < family.size(); ++i)
        for (const QVariant &v : m_data->rows(u"SELECT id FROM lesson_card WHERE deleted = 0 AND merged_into = ?"_s, { family.at(i) }))
            if (!family.contains(v.toMap().value(u"id"_s).toString()))
                family << v.toMap().value(u"id"_s).toString();
    return family;
}

QString Practice::inFamily(const QString &column, const QStringList &family, QVariantList *binds)
{
    QStringList marks;
    for (const QString &id : family) {
        marks << u"?"_s;
        binds->append(id);
    }
    return u"%1 IN (%2)"_s.arg(column, marks.join(u','));
}

QString Practice::ensureCard(const QString &membershipId)
{
    Store::Transaction write(m_data->m_store);
    if (!available())
        return {};
    Store *store = m_data->m_store;
    const QVariantMap membership = store->get(u"membership"_s, membershipId);
    if (!isLive(membership))
        return {};
    const QString assigned = rootCard(membership.value(u"card_id"_s).toString());
    if (!assigned.isEmpty())
        return assigned;
    // The same name on every device: a group lesson, linked weekdays, or the lesson alone
    const QVariantMap lesson = store->get(u"lesson"_s, membership.value(u"lesson_id"_s).toString());
    const QString shared = membership.value(u"shared_key"_s).toString();
    const QString name = lesson.value(u"kind"_s, 1).toInt() != 1 ? u"lesson:"_s + lesson.value(u"id"_s).toString()
                         : !shared.isEmpty()                    ? u"shared:"_s + shared
                                                                : u"membership:"_s + membershipId;
    const QString id = QUuid::createUuidV5(kCardNamespace, name).toString(QUuid::WithoutBraces);
    bool ok = true;
    const QVariantMap existing = store->get(u"lesson_card"_s, id);
    if (!existing.isEmpty() && !isLive(existing))
        return {};   // deleted on another device: no card, nothing written to the lesson
    if (existing.isEmpty())
        ok = !store->create(u"lesson_card"_s, { { u"id"_s, id }, { u"tasks_enabled"_s, 1 }, { u"created"_s, m_data->today() } })
                  .isEmpty();
    ok = ok && store->update(u"membership"_s, membershipId, { { u"card_id"_s, id } });
    if (!write.end(ok))
        return {};
    return rootCard(id);   // empty for a card deleted on another device: no card, nothing written there
}

QString Practice::cardOf(const QString &membershipId) const
{
    if (!available())
        return {};
    return rootCard(m_data->m_store->get(u"membership"_s, membershipId).value(u"card_id"_s).toString());
}

bool Practice::cardIsHere(const QString &membershipId) const
{
    // A lesson can say which card it has (or a card, with which one it is linked) before that card is
    // here. That is not "no card" (review round 10). Every card has a day it was made; a removed one
    // keeps its record
    QString id = available() ? m_data->m_store->get(u"membership"_s, membershipId).value(u"card_id"_s).toString() : QString();
    QSet<QString> seen;
    while (!id.isEmpty() && !seen.contains(id)) {
        seen.insert(id);
        const QVariantMap card = m_data->m_store->get(u"lesson_card"_s, id);
        if (card.value(u"created"_s).toString().isEmpty())
            return false;
        id = card.value(u"merged_into"_s).toString();
    }
    return true;
}

bool Practice::isSingle(const QVariantMap &membership) const
{
    const QVariantMap lesson = m_data->m_store->get(u"lesson"_s, membership.value(u"lesson_id"_s).toString());
    return isLive(lesson) && lesson.value(u"kind"_s, 1).toInt() == 1;
}

bool Practice::linkLessons(const QString &membershipId, const QString &otherMembershipId)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || membershipId == otherMembershipId)
        return false;
    Store *store = m_data->m_store;
    const QVariantMap a = store->get(u"membership"_s, membershipId);
    const QVariantMap b = store->get(u"membership"_s, otherMembershipId);
    // One student, single lessons only (groups are never mixed, I-23)
    if (!isLive(a) || !isLive(b) || a.value(u"student_id"_s) != b.value(u"student_id"_s) || !isSingle(a) || !isSingle(b))
        return false;
    const QString card = ensureCard(membershipId);
    const QString other = ensureCard(otherMembershipId);
    if (card.isEmpty() || other.isEmpty())
        return false;
    if (card == other)
        return write.end(true);
    // Different settings are never merged silently (O-14)
    if (tasksEnabled(card) != tasksEnabled(other))
        return false;
    bool ok = m_data->keepTogether({ membershipId, otherMembershipId }, true);
    ok = ok && mergeCards(card, other);
    return write.end(ok);
}

bool Practice::cardHasContent(const QString &cardId) const
{
    QVariantList binds;
    const QString where = inFamily(u"card_id"_s, cardFamily(cardId), &binds);
    for (const char *table : { "practice_task", "lesson_close" })
        if (!m_data->rows(u"SELECT 1 FROM %1 WHERE deleted = 0 AND %2 LIMIT 1"_s.arg(QLatin1StringView(table), where), binds).isEmpty())
            return true;
    // Any lesson, prepared ones too (their preparation is content)
    return !m_data->rows(u"SELECT 1 FROM lesson_entry WHERE deleted = 0 AND "_s + where + u" LIMIT 1"_s, binds).isEmpty();
}

bool Practice::mergeCards(const QString &into, const QString &from)
{
    Store::Transaction write(m_data->m_store);
    Store *store = m_data->m_store;
    // Per student with closings on the card that joins: one closing of kind Joined builds on
    // the chain of the remaining card and settles the other chain, with both states as given,
    // no round – so two chains never become a lasting conflict. An open conflict on either side
    // stays open for the teacher's choice.
    QVariantList binds;
    const QString where = inFamily(u"card_id"_s, cardFamily(from), &binds);
    QList<QVariantMap> joins;
    const QString now = Qupil::Clock::now().toUTC().toString(Qt::ISODateWithMs);
    for (const QVariant &v : m_data->rows(u"SELECT DISTINCT student_id FROM lesson_close WHERE deleted = 0 AND "_s + where, binds)) {
        const QString student = v.toMap().value(u"student_id"_s).toString();
        const Chain mine = chain(student, into);
        const Chain theirs = chain(student, from);
        if (mine.conflict || theirs.conflict || theirs.rows.isEmpty())
            continue;
        if (mine.rows.isEmpty())
            continue;   // no chain here yet: the other chain simply goes on, its round keeps running
        QStringList settles = theirs.alsoSettles;
        settles.prepend(theirs.continueFrom.value(u"id"_s).toString());
        for (const QString &id : mine.alsoSettles)   // equal ends of the remaining card as well
            if (!settles.contains(id))
                settles << id;
        QVariantList pub = fromJson(mine.counts.value(u"public_state"_s).toString()).toMap().value(u"tasks"_s).toList();
        QVariantList internal = internalTasks(mine.counts);
        for (const QVariant &t : fromJson(theirs.counts.value(u"public_state"_s).toString()).toMap().value(u"tasks"_s).toList())
            if (findById(pub, t.toMap().value(u"id"_s).toString()).isEmpty())
                pub << t;
        for (const QVariant &t : internalTasks(theirs.counts))
            if (findById(internal, t.toMap().value(u"id"_s).toString()).isEmpty())
                internal << t;
        joins << QVariantMap { { u"entry_id"_s, QString() }, { u"card_id"_s, into }, { u"student_id"_s, student },
                               { u"predecessor"_s, mine.continueFrom.value(u"id"_s).toString() }, { u"kind"_s, int(Joined) },
                               { u"public_state"_s, toJson(QVariantMap { { u"tasks"_s, numbered(pub, true) } }) },
                               { u"internal_state"_s, toJson(QVariantMap { { u"tasks"_s, internal } }) }, { u"new_round"_s, 0 },
                               { u"closed_at"_s, now }, { u"resolves"_s, toJson(settles) } };
    }
    // Marks of the version before are whole lists, each about its own card: read apart, before the
    // two histories are one (review round 3)
    bool ok = storeMarks(lessonMarks(into)) && storeMarks(lessonMarks(from));
    // The tasks and the open lessons move over (no copies); held lessons and closings stay
    for (const QVariant &v : m_data->rows(u"SELECT id FROM practice_task WHERE deleted = 0 AND card_id = ?"_s, { from }))
        ok = ok && store->update(u"practice_task"_s, v.toMap().value(u"id"_s).toString(), { { u"card_id"_s, into } });
    for (const QVariant &v : m_data->rows(u"SELECT id FROM lesson_entry WHERE deleted = 0 AND card_id = ? AND state = 0"_s, { from }))
        ok = ok && store->update(u"lesson_entry"_s, v.toMap().value(u"id"_s).toString(), { { u"card_id"_s, into } });
    for (const QVariant &v : m_data->rows(u"SELECT id FROM membership WHERE deleted = 0 AND card_id = ?"_s, { from }))
        ok = ok && store->update(u"membership"_s, v.toMap().value(u"id"_s).toString(), { { u"card_id"_s, into } });
    ok = ok && store->update(u"lesson_card"_s, from, { { u"merged_into"_s, into } });
    for (const QVariantMap &j : std::as_const(joins))
        ok = ok && !store->create(u"lesson_close"_s, j).isEmpty();
    return write.end(ok);
}

int Practice::moveStudent(const QString &oldMembershipId, const QString &newMembershipId, int keepTasksEnabled)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || oldMembershipId == newMembershipId)
        return NotMoved;
    Store *store = m_data->m_store;
    const QVariantMap from = store->get(u"membership"_s, oldMembershipId);
    const QVariantMap to = store->get(u"membership"_s, newMembershipId);
    // Single lessons only: a group's tasks stay with the group (decision 17.12.2026); the
    // timetable change itself is never refused, only nothing is taken along
    if (!isLive(from) || !isLive(to) || from.value(u"student_id"_s) != to.value(u"student_id"_s) || !isSingle(from)
        || !isSingle(to))
        return NotMoved;
    const QString card = ensureCard(oldMembershipId);
    if (card.isEmpty())
        return NotMoved;
    const QString target = rootCard(to.value(u"card_id"_s).toString());
    if (target == card)
        return write.end(true) ? Moved : NotMoved;
    if (target.isEmpty() || !cardHasContent(target))
        return write.end(store->update(u"membership"_s, newMembershipId, { { u"card_id"_s, card } })) ? Moved : NotMoved;
    // The new lesson has a card with tasks or history: both are joined, nothing disappears.
    // Different "Aufgaben verwenden" are never decided silently (O-14).
    if (tasksEnabled(card) != tasksEnabled(target)) {
        if (keepTasksEnabled != 0 && keepTasksEnabled != 1)
            return NeedsChoice;
    }
    bool ok = true;
    if (keepTasksEnabled == 0 || keepTasksEnabled == 1)
        ok = store->update(u"lesson_card"_s, card, { { u"tasks_enabled"_s, keepTasksEnabled } });
    ok = ok && mergeCards(card, target);
    return write.end(ok) ? Merged : NotMoved;
}

bool Practice::setTasksEnabled(const QString &cardId, bool on)
{
    Store::Transaction write(m_data->m_store);
    const QString card = available() ? rootCard(cardId) : QString();
    return !card.isEmpty() && write.end(m_data->m_store->update(u"lesson_card"_s, card, { { u"tasks_enabled"_s, on ? 1 : 0 } }));
}

bool Practice::tasksEnabled(const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    return !card.isEmpty() && m_data->m_store->get(u"lesson_card"_s, card).value(u"tasks_enabled"_s).toInt() != 0;
}

bool Practice::tasksAvailable(const QString &studentId, const QString &cardId) const
{
    // I-28: the card's setting or the coupling (a pending uncoupling counts as coupled)
    return available() && (tasksEnabled(cardId) || m_data->linkMayRemain(studentId));
}

bool Practice::taskManagementActive(const QString &studentId, const QString &cardId) const
{
    // The same value as tasksAvailable() today, but its own question (I-28, I-29)
    return available() && (tasksEnabled(cardId) || m_data->linkMayRemain(studentId));
}

QStringList Practice::studentsOf(const QString &cardId, const QString &onDate)
{
    Store::Transaction write(m_data->m_store);
    // The members on that day (today if none): of a group lesson all of them (their memberships
    // get the card), of single lessons the student whose lessons carry the card. end_date is the
    // first day without the student: a lesson before it still counts – also an end planned
    // later, which the old check "end_date = ''" left out (review round 3). start_date the
    // first day with: a lesson entered later does not count for one who joined after it (round 4)
    const QString day = onDate.isEmpty() ? m_data->today() : onDate;
    QStringList students;
    QVariantList binds;
    const QString where = inFamily(u"card_id"_s, cardFamily(cardId), &binds);
    binds << day << day;
    QStringList lessons;
    for (const QVariant &v : m_data->rows(u"SELECT lesson_id FROM membership WHERE deleted = 0 AND "_s + where
                                              + u" AND (end_date = '' OR end_date > ?) AND (start_date = '' OR start_date <= ?)"_s,
                                          binds))
        if (!lessons.contains(v.toMap().value(u"lesson_id"_s).toString()))
            lessons << v.toMap().value(u"lesson_id"_s).toString();
    for (const QString &lesson : std::as_const(lessons)) {
        for (const QVariant &v : m_data->rows(u"SELECT id, student_id FROM membership WHERE deleted = 0 AND lesson_id = ? "
                                              u"AND (end_date = '' OR end_date > ?) AND (start_date = '' OR start_date <= ?)"_s,
                                              { lesson, day, day })) {
            const QVariantMap m = v.toMap();
            if (ensureCard(m.value(u"id"_s).toString()) == cardId && !students.contains(m.value(u"student_id"_s).toString()))
                students << m.value(u"student_id"_s).toString();
        }
    }
    write.end(true);   // the cards made on the way
    return students;
}

// ------------------------------------------------------------------ tasks and points

int Practice::nextPosition(const QString &table, const QString &where, const QVariantList &binds) const
{
    const QVariantList r = m_data->rows(u"SELECT MAX(position) AS p FROM %1 WHERE deleted = 0 AND %2"_s.arg(table, where), binds);
    return r.isEmpty() || r.first().toMap().value(u"p"_s).isNull() ? 0 : r.first().toMap().value(u"p"_s).toInt() + 1;
}

QString Practice::addTask(const QString &cardId, const QString &studentId, const QString &title, int kind, int state,
                          bool isPrivate)
{
    Store::Transaction write(m_data->m_store);
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty() || studentId.isEmpty() || title.trimmed().isEmpty() || state < Planned || state > Finished)
        return {};
    if (!stillHasLesson(card, studentId))
        return {};
    const QString made = m_data->m_store->create(u"practice_task"_s,
                                                 { { u"card_id"_s, card }, { u"student_id"_s, studentId }, { u"title"_s, title.trimmed() },
                                                   { u"kind"_s, kind == ToDo ? 1 : 0 }, { u"state"_s, state }, { u"private"_s, isPrivate ? 1 : 0 },
                                                   { u"position"_s, nextPosition(u"practice_task"_s, u"card_id = ? AND student_id = ?"_s,
                                                                                 { card, studentId }) },
                                                   { u"created"_s, m_data->today() } });
    return write.end(!made.isEmpty()) ? made : QString();
}

QString Practice::addGroupTask(const QString &cardId, const QString &title, int kind, int state)
{
    Store::Transaction write(m_data->m_store);
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    const QStringList students = studentsOf(card);
    if (students.isEmpty())
        return {};
    const QString key = Qupil::newId();
    Store *store = m_data->m_store;
    bool ok = true;
    for (const QString &student : students) {
        const QString id = addTask(card, student, title, kind, state);
        ok = ok && !id.isEmpty() && store->update(u"practice_task"_s, id, { { u"group_key"_s, key } });
    }
    return write.end(ok) ? key : QString();
}

QString Practice::groupCopy(const QString &groupKey, const QString &studentId) const
{
    if (!available() || groupKey.isEmpty())
        return {};
    const QVariantList r = m_data->rows(u"SELECT id FROM practice_task WHERE deleted = 0 AND group_key = ? AND student_id = ?"_s,
                                        { groupKey, studentId });
    return r.isEmpty() ? QString() : r.first().toMap().value(u"id"_s).toString();
}

bool Practice::updateLive(const QString &table, const QString &id, const QVariantMap &fields)
{
    Store::Transaction write(m_data->m_store);
    return available() && isLive(m_data->m_store->get(table, id)) && write.end(m_data->m_store->update(table, id, fields));
}

bool Practice::setTaskTitle(const QString &taskId, const QString &title)
{
    return !title.trimmed().isEmpty() && updateLive(u"practice_task"_s, taskId, { { u"title"_s, title.trimmed() } });
}

bool Practice::setTaskState(const QString &taskId, int state, const QString &pausedUntil)
{
    Store::Transaction write(m_data->m_store);
    if (state < Planned || state > Finished)
        return false;
    // B1 (17.12.2026), D-02: a finished task stays finished once a closing showed it finished
    // (also only in the internal history); before that, finishing by mistake can be undone
    const QVariantMap t = available() ? m_data->m_store->get(u"practice_task"_s, taskId) : QVariantMap();
    if (isLive(t) && t.value(u"state"_s).toInt() == Finished && state != Finished && !canReopen(taskId))
        return false;
    return write.end(updateLive(u"practice_task"_s, taskId,
                                { { u"state"_s, state }, { u"paused_until"_s, state == Paused ? pausedUntil : QString() },
                                  { u"finished"_s, state == Finished ? m_data->today() : QString() } }));
}

bool Practice::setTaskPrivate(const QString &taskId, bool isPrivate, const QStringList &publicPointIds)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || !isLive(m_data->m_store->get(u"practice_task"_s, taskId)))
        return false;
    Store *store = m_data->m_store;
    bool ok = store->update(u"practice_task"_s, taskId, { { u"private"_s, isPrivate ? 1 : 0 } });
    // Private: every point private (I-06). Public again: only the points the teacher chose
    for (const QVariant &v : m_data->rows(u"SELECT id FROM task_point WHERE deleted = 0 AND task_id = ?"_s, { taskId })) {
        const QString id = v.toMap().value(u"id"_s).toString();
        const bool pointPrivate = isPrivate || !publicPointIds.contains(id);
        ok = ok && store->update(u"task_point"_s, id, { { u"private"_s, pointPrivate ? 1 : 0 } });
    }
    return write.end(ok);
}

bool Practice::moveRecord(const QString &table, const QString &id, const QString &scope, const QVariantList &binds, int delta)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || delta == 0)
        return false;
    QStringList order;
    for (const QVariant &v : m_data->rows(u"SELECT id FROM %1 WHERE deleted = 0 AND %2 ORDER BY position, id"_s.arg(table, scope), binds))
        order << v.toMap().value(u"id"_s).toString();
    const qsizetype from = order.indexOf(id);
    const qsizetype to = from + delta;
    if (from < 0 || to < 0 || to >= order.size())
        return false;
    order.move(from, to);
    Store *store = m_data->m_store;
    bool ok = true;
    for (qsizetype i = 0; i < order.size(); ++i)
        if (store->get(table, order.at(i)).value(u"position"_s).toInt() != i)
            ok = ok && store->update(table, order.at(i), { { u"position"_s, int(i) } });
    return write.end(ok);
}

bool Practice::moveTask(const QString &taskId, int delta)
{
    Store::Transaction write(m_data->m_store);
    const QVariantMap t = m_data->m_store->get(u"practice_task"_s, taskId);
    return isLive(t) && write.end(moveRecord(u"practice_task"_s, taskId, u"card_id = ? AND student_id = ?"_s,
                                             { t.value(u"card_id"_s), t.value(u"student_id"_s) }, delta));
}

bool Practice::removeTask(const QString &taskId)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || !isLive(m_data->m_store->get(u"practice_task"_s, taskId)))
        return false;
    Store *store = m_data->m_store;
    bool ok = true;
    for (const QVariant &v : m_data->rows(u"SELECT id FROM task_point WHERE deleted = 0 AND task_id = ?"_s, { taskId }))
        ok = ok && store->remove(u"task_point"_s, v.toMap().value(u"id"_s).toString());
    ok = ok && store->remove(u"practice_task"_s, taskId);
    return write.end(ok);
}

bool Practice::stillHasLesson(const QString &card, const QString &studentId) const
{
    // A student of this card who still has the lesson (end_date: the first day without; OP-02,
    // decision 18.12.2026 A): an ended lesson gets nothing new by any way. A running lesson that
    // shares the card counts; the screen checks the lesson it was opened for itself.
    QVariantList binds { studentId };
    const QString where = inFamily(u"card_id"_s, cardFamily(card), &binds);
    binds << m_data->today();
    return !m_data->rows(u"SELECT 1 FROM membership WHERE deleted = 0 AND student_id = ? AND "_s + where
                             + u" AND (end_date = '' OR end_date > ?) LIMIT 1"_s,
                         binds)
                .isEmpty();
}

QString Practice::addPoint(const QString &taskId, const QString &text, bool isPrivate)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || text.trimmed().isEmpty())
        return {};
    const QVariantMap t = m_data->m_store->get(u"practice_task"_s, taskId);
    if (!isLive(t) || !stillHasLesson(rootCard(t.value(u"card_id"_s).toString()), t.value(u"student_id"_s).toString()))
        return {};
    // A point of a private task is private (I-06)
    const bool pointPrivate = isPrivate || t.value(u"private"_s).toInt() != 0;
    const QString made = m_data->m_store->create(u"task_point"_s,
                                                 { { u"task_id"_s, taskId }, { u"text"_s, text.trimmed() }, { u"private"_s, pointPrivate ? 1 : 0 },
                                                   { u"position"_s, nextPosition(u"task_point"_s, u"task_id = ?"_s, { taskId }) } });
    return write.end(!made.isEmpty()) ? made : QString();
}

bool Practice::setPointText(const QString &pointId, const QString &text)
{
    return !text.trimmed().isEmpty() && updateLive(u"task_point"_s, pointId, { { u"text"_s, text.trimmed() } });
}

bool Practice::setPointPrivate(const QString &pointId, bool isPrivate)
{
    Store::Transaction write(m_data->m_store);
    const QVariantMap p = m_data->m_store->get(u"task_point"_s, pointId);
    // A point of a private task cannot be public on its own (I-06)
    if (!isPrivate && m_data->m_store->get(u"practice_task"_s, p.value(u"task_id"_s).toString()).value(u"private"_s).toInt() != 0)
        return false;
    return write.end(updateLive(u"task_point"_s, pointId, { { u"private"_s, isPrivate ? 1 : 0 } }));
}

bool Practice::tickPoint(const QString &pointId, const QString &date)
{
    return !date.isEmpty() && updateLive(u"task_point"_s, pointId, { { u"done_on"_s, date } });
}

bool Practice::untickPoint(const QString &pointId)
{
    return updateLive(u"task_point"_s, pointId, { { u"done_on"_s, QString() } });
}

bool Practice::movePoint(const QString &pointId, int delta)
{
    Store::Transaction write(m_data->m_store);
    const QVariantMap p = m_data->m_store->get(u"task_point"_s, pointId);
    return isLive(p) && write.end(moveRecord(u"task_point"_s, pointId, u"task_id = ?"_s, { p.value(u"task_id"_s) }, delta));
}

bool Practice::removePoint(const QString &pointId)
{
    Store::Transaction write(m_data->m_store);
    return available() && isLive(m_data->m_store->get(u"task_point"_s, pointId))
           && write.end(m_data->m_store->remove(u"task_point"_s, pointId));
}

QVariantMap Practice::pointRecord(const QVariantMap &row)
{
    return { { u"id"_s, row.value(u"id"_s) },
             { u"task_id"_s, row.value(u"task_id"_s) },
             { u"text"_s, row.value(u"text"_s) },
             { u"position"_s, row.value(u"position"_s).toInt() },
             { u"done_on"_s, row.value(u"done_on"_s).toString() },
             { u"private"_s, row.value(u"private"_s).toInt() != 0 },
             { u"published_in"_s, row.value(u"published_in"_s).toString() } };
}

QVariantMap Practice::taskRecord(const QVariantMap &row) const
{
    QVariantList points;
    for (const QVariant &v : m_data->rows(u"SELECT * FROM task_point WHERE deleted = 0 AND task_id = ? ORDER BY position, id"_s,
                                          { row.value(u"id"_s) }))
        points << pointRecord(v.toMap());
    return { { u"id"_s, row.value(u"id"_s) },
             { u"card_id"_s, row.value(u"card_id"_s) },
             { u"student_id"_s, row.value(u"student_id"_s) },
             { u"group_key"_s, row.value(u"group_key"_s).toString() },
             { u"title"_s, row.value(u"title"_s) },
             { u"kind"_s, row.value(u"kind"_s).toInt() },
             { u"state"_s, row.value(u"state"_s).toInt() },
             { u"paused_until"_s, row.value(u"paused_until"_s).toString() },
             { u"position"_s, row.value(u"position"_s).toInt() },
             { u"private"_s, row.value(u"private"_s).toInt() != 0 },
             { u"created"_s, row.value(u"created"_s).toString() },
             { u"finished"_s, row.value(u"finished"_s).toString() },
             { u"points"_s, points } };
}

QVariantList Practice::tasks(const QString &cardId, const QString &studentId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    QVariantList out;
    for (const QVariant &v : m_data->rows(u"SELECT * FROM practice_task WHERE deleted = 0 AND card_id = ? AND student_id = ? "
                                          u"ORDER BY position, created, id"_s,
                                          { card, studentId }))
        out << taskRecord(v.toMap());
    return out;
}

QVariantMap Practice::task(const QString &taskId) const
{
    const QVariantMap row = available() ? m_data->m_store->get(u"practice_task"_s, taskId) : QVariantMap();
    return isLive(row) ? taskRecord(row) : QVariantMap();
}

QVariantMap Practice::point(const QString &pointId) const
{
    const QVariantMap row = available() ? m_data->m_store->get(u"task_point"_s, pointId) : QVariantMap();
    return isLive(row) ? pointRecord(row) : QVariantMap();
}

// ------------------------------------------------------------------ lessons and closings

QString Practice::addLesson(const QString &cardId, const QString &date, const QString &preparation)
{
    Store::Transaction write(m_data->m_store);
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty() || date.isEmpty())
        return {};
    const QString made = m_data->m_store->create(u"lesson_entry"_s, { { u"card_id"_s, card }, { u"date"_s, date }, { u"state"_s, 0 },
                                                                      { u"preparation"_s, preparation } });
    return write.end(!made.isEmpty()) ? made : QString();
}

bool Practice::moveLesson(const QString &entryId, const QString &date)
{
    Store::Transaction write(m_data->m_store);
    // A different date, the same lesson (I-01); its closings are not touched
    const QVariantMap entry = available() ? m_data->m_store->get(u"lesson_entry"_s, entryId) : QVariantMap();
    if (!isLive(entry) || date.isEmpty())
        return false;
    QList<LessonMarks> lessons = lessonMarks(entry.value(u"card_id"_s).toString());
    const int from = indexOf(lessons, entryId);
    if (from < 0)
        return false;
    if (date != lessons.at(from).date)
        settleDay(lessons, from, false);
    if (date > lessons.at(from).date) {
        // On a later day: what was changed on the way is newer than what this lesson changed. A
        // mark only discarded there with another preparation goes along, one taken back does not
        const int to = lastUntil(lessons, date);
        const QStringList discarded = discardedOnTheWay(lessons, from, to);
        LessonMarks &moved = lessons[from];
        if (from < to && lessons.at(from + 1).date < date) {
            // Lessons between: for them everything stays as it was, the next one takes it over
            LessonMarks &next = lessons[from + 1];
            for (const QString &id : std::as_const(moved.set))
                if (next.change(id) == LessonMarks::None)
                    next.set << id;
            for (const QString &id : std::as_const(moved.taken))
                if (next.change(id) == LessonMarks::None)
                    next.taken << id;
            next.changed = true;
            moved.set.clear();
            moved.taken.clear();
        } else {
            moved.set.removeIf([&](const QString &id) { return lastChange(lessons, id, from, to) != LessonMarks::None; });
            moved.taken.removeIf([&](const QString &id) { return lastChange(lessons, id, from, to) == LessonMarks::Set; });
        }
        moved.changed = true;
        moved.set << discarded;
        notDiscarded(lessons, date, discarded);
    }
    const bool ok = storeMarks(lessons) && updateLive(u"lesson_entry"_s, entryId, { { u"date"_s, date } });
    return write.end(ok);
}

bool Practice::cancelLesson(const QString &entryId)
{
    Store::Transaction write(m_data->m_store);
    // A lesson that was closed is not cancelled afterwards
    if (!available()
        || !m_data->rows(u"SELECT id FROM lesson_close WHERE deleted = 0 AND entry_id = ? LIMIT 1"_s, { entryId }).isEmpty())
        return false;
    QList<LessonMarks> lessons = lessonMarks(m_data->m_store->get(u"lesson_entry"_s, entryId).value(u"card_id"_s).toString());
    if (const int at = indexOf(lessons, entryId); at >= 0)
        settleDay(lessons, at, true);
    const bool ok = storeMarks(lessons) && updateLive(u"lesson_entry"_s, entryId, { { u"state"_s, 2 } });
    return write.end(ok);
}

bool Practice::handMarks(const QString &entryId, const QString &targetId)
{
    Store::Transaction write(m_data->m_store);
    // The preparation goes into a lesson that is there already: its marks stand in it anyway,
    // but for those discarded on the way with another preparation. Also when it is closed: what
    // was given in it is in its closing, a mark stands from there on (review round 3)
    const QVariantMap entry = available() ? m_data->m_store->get(u"lesson_entry"_s, entryId) : QVariantMap();
    QList<LessonMarks> lessons = lessonMarks(entry.value(u"card_id"_s).toString());
    const int from = indexOf(lessons, entryId);
    const int to = indexOf(lessons, targetId);
    if (from < 0 || to <= from)
        return from >= 0 && to >= 0;   // nothing to hand over
    const QStringList discarded = discardedOnTheWay(lessons, from, to);
    if (discarded.isEmpty())
        return true;
    lessons[to].set << discarded;
    lessons[to].changed = true;
    notDiscarded(lessons, lessons.at(to).date, discarded);
    return write.end(storeMarks(lessons));
}

QVariantMap Practice::lesson(const QString &entryId) const
{
    const QVariantMap row = available() ? m_data->m_store->get(u"lesson_entry"_s, entryId) : QVariantMap();
    if (!isLive(row))
        return {};
    return { { u"id"_s, row.value(u"id"_s) },
             { u"card_id"_s, row.value(u"card_id"_s) },
             { u"date"_s, row.value(u"date"_s) },
             { u"state"_s, row.value(u"state"_s).toInt() },
             { u"preparation"_s, row.value(u"preparation"_s).toString() },
             { u"dran"_s, fromJson(row.value(u"dran"_s).toString()).toMap().value(u"set"_s).toStringList() } };
}

QVariantList Practice::lessonRows(const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    // Cancelled ones too: a mark does not go because a lesson did not take place
    QVariantList binds;
    const QString where = inFamily(u"card_id"_s, cardFamily(card), &binds);
    return m_data->rows(u"SELECT * FROM (SELECT id, card_id, date, state, dran, (SELECT MIN(closed_at) FROM lesson_close "
                        u"WHERE deleted = 0 AND kind = 0 AND entry_id = lesson_entry.id) AS closed FROM lesson_entry "
                        u"WHERE deleted = 0 AND "_s + where
                            + u") ORDER BY date, (closed IS NULL AND state <> 2), closed, id"_s,
                        binds);
}

Practice::LessonMarks::Change Practice::LessonMarks::change(const QString &id) const
{
    return set.contains(id) ? Set : taken.contains(id) ? Taken : dropped.contains(id) ? Dropped : None;
}

QList<Practice::LessonMarks> Practice::lessonMarks(const QString &cardId) const
{
    // Each lesson says what changed in it: marks set, taken back by hand, or gone because the
    // preparation was discarded. What stands is the sum of all lessons up to it
    QList<LessonMarks> out;
    QStringList before;
    for (const QVariant &v : lessonRows(cardId)) {
        const QVariantMap row = v.toMap();
        LessonMarks l { row.value(u"id"_s).toString(), row.value(u"date"_s).toString(), row.value(u"state"_s).toInt() };
        const QVariant stored = fromJson(row.value(u"dran"_s).toString());
        if (stored.typeId() == QMetaType::QVariantList) {
            // Of the version before: the whole list. Read as the changes to the lesson before
            const QStringList list = stored.toStringList();
            for (const QString &id : list)
                if (!before.contains(id))
                    l.set << id;
            for (const QString &id : std::as_const(before))
                if (!list.contains(id))
                    l.taken << id;
            l.changed = true;
        } else {
            const QVariantMap changes = stored.toMap();
            l.set = changes.value(u"set"_s).toStringList();
            l.taken = changes.value(u"taken"_s).toStringList();
            l.dropped = changes.value(u"dropped"_s).toStringList();
        }
        out << l;
        before = addChanges(before, l);
    }
    return out;
}

bool Practice::storeMarks(const QList<LessonMarks> &lessons)
{
    Store::Transaction write(m_data->m_store);
    bool ok = true;
    for (const LessonMarks &l : lessons) {
        if (!l.changed)
            continue;
        QVariantMap changes;
        if (!l.set.isEmpty())
            changes.insert(u"set"_s, l.set);
        if (!l.taken.isEmpty())
            changes.insert(u"taken"_s, l.taken);
        if (!l.dropped.isEmpty())
            changes.insert(u"dropped"_s, l.dropped);
        ok = ok && updateLive(u"lesson_entry"_s, l.id, { { u"dran"_s, changes.isEmpty() ? QString() : toJson(changes) } });
    }
    return write.end(ok);
}

QStringList Practice::addChanges(QStringList marks, const LessonMarks &l)
{
    marks.removeIf([&](const QString &id) { return l.taken.contains(id) || l.dropped.contains(id); });
    for (const QString &id : l.set)
        if (!marks.contains(id))
            marks << id;
    return marks;
}

QStringList Practice::standing(const QList<LessonMarks> &lessons, int until)
{
    QStringList marks;
    for (int i = 0; i <= until; ++i)
        marks = addChanges(marks, lessons.at(i));
    return marks;
}

int Practice::indexOf(const QList<LessonMarks> &lessons, const QString &entryId)
{
    for (int i = 0; i < lessons.size(); ++i)
        if (lessons.at(i).id == entryId)
            return i;
    return -1;
}

int Practice::lastUntil(const QList<LessonMarks> &lessons, const QString &date)
{
    int last = -1;
    for (int i = 0; i < lessons.size(); ++i)
        if (lessons.at(i).date <= date)
            last = i;
    return last;
}

Practice::LessonMarks::Change Practice::lastChange(const QList<LessonMarks> &lessons, const QString &id, int after, int until)
{
    for (int i = until; i > after; --i)
        if (const LessonMarks::Change c = lessons.at(i).change(id); c != LessonMarks::None)
            return c;
    return LessonMarks::None;
}

QStringList Practice::discardedOnTheWay(const QList<LessonMarks> &lessons, int from, int to)
{
    // Taken back by hand anywhere on the way: stays away, whatever was discarded after it
    QStringList out;
    for (const QString &id : standing(lessons, from)) {
        const auto byHand = [&](const LessonMarks &l) { return l.taken.contains(id); };
        if (lastChange(lessons, id, from, to) == LessonMarks::Dropped
            && std::none_of(lessons.cbegin() + from + 1, lessons.cbegin() + to + 1, byHand))
            out << id;
    }
    return out;
}

void Practice::notDiscarded(QList<LessonMarks> &lessons, const QString &date, const QStringList &ids)
{
    // They are back from that day on: a preparation discarded there or later says no more that
    // they are gone (nor may the order of two cancelled lessons on a day decide)
    for (LessonMarks &l : lessons)
        if (l.date >= date && l.dropped.removeIf([&](const QString &id) { return ids.contains(id); }) > 0)
            l.changed = true;
}

void Practice::settleDay(QList<LessonMarks> &lessons, int at, bool stays)
{
    // This lesson leaves its place in the order of its day: cancelled (stays) it comes before
    // the closed ones, moved it is gone. What it said last about a task still counts there: the
    // others of the day do not say the opposite any more. When it only moves, that goes for the
    // cancelled ones alone: a closed or open one keeps what it shows
    const LessonMarks here = lessons.at(at);
    for (int i = 0; i < at; ++i) {
        LessonMarks &l = lessons[i];
        if (l.date != here.date || (!stays && l.state != 2))
            continue;
        const auto gone = [&](const QString &id) { return here.taken.contains(id) || here.dropped.contains(id); };
        const auto set = [&](const QString &id) { return here.set.contains(id); };
        const qsizetype changes = l.set.removeIf(gone) + (stays ? l.taken.removeIf(set) + l.dropped.removeIf(set) : 0);
        l.changed = l.changed || changes > 0;
    }
}

void Practice::keepShown(QList<LessonMarks> &lessons, int at)
{
    // Closed, a lesson comes before the open ones of its day. Where it followed one of them (two
    // devices), what it showed because of that becomes its own (review round 3)
    const QStringList shown = standing(lessons, at);
    LessonMarks &here = lessons[at];
    QStringList before;
    for (int i = 0; i < at; ++i)
        if (lessons.at(i).date != here.date || lessons.at(i).state != 0)
            before = addChanges(before, lessons.at(i));
    before = addChanges(before, here);
    for (const QString &id : shown)
        if (!before.contains(id))
            here.set << id, here.changed = true;
    for (const QString &id : std::as_const(before))
        if (!shown.contains(id))
            here.taken << id, here.changed = true;
    // … and the open ones that come after it now say no more the opposite: it was the last word
    for (int i = 0; i < at; ++i) {
        LessonMarks &l = lessons[i];
        if (l.date != here.date || l.state != 0)
            continue;
        const qsizetype changes = l.set.removeIf([&](const QString &id) { return here.taken.contains(id); })
            + l.taken.removeIf([&](const QString &id) { return here.set.contains(id); });
        l.changed = l.changed || changes > 0;
    }
}

void Practice::changeMark(QList<LessonMarks> &lessons, int at, const QString &id, LessonMarks::Change to)
{
    // The newest decision counts: here, in every later lesson, and in the others of this day
    // that are not closed (their order can still change)
    const bool set = to == LessonMarks::Set;
    for (int i = 0; i < lessons.size(); ++i) {
        LessonMarks &l = lessons[i];
        if (i < at && (l.date != lessons.at(at).date || l.state == 1))
            continue;
        const qsizetype gone = set ? l.taken.removeAll(id) + l.dropped.removeAll(id) : l.set.removeAll(id);
        l.changed = l.changed || gone > 0;
    }
    // A mark that stands already needs no second one. Taken back is written down in any case: an
    // older preparation that moves here later must not bring it again
    if (set && standing(lessons, at).contains(id))
        return;
    LessonMarks &here = lessons[at];
    here.taken.removeAll(id);
    here.dropped.removeAll(id);
    (set ? here.set : to == LessonMarks::Taken ? here.taken : here.dropped) << id;
    here.changed = true;
}

QStringList Practice::dueTasks(const QString &cardId, const QString &date, const QString &entryId) const
{
    QStringList out;
    QHash<QString, int> place;
    const QList<LessonMarks> lessons = lessonMarks(cardId);
    for (const QString &id : standing(lessons, entryId.isEmpty() ? lastUntil(lessons, date) : indexOf(lessons, entryId))) {
        const QVariantMap t = m_data->m_store->get(u"practice_task"_s, id);
        if (isLive(t) && t.value(u"state"_s).toInt() != Finished) {
            out << id;
            place.insert(id, t.value(u"position"_s).toInt());
        }
    }
    // In the teacher's order, not in that of marking
    std::stable_sort(out.begin(), out.end(), [&](const QString &a, const QString &b) { return place.value(a) < place.value(b); });
    return out;
}

bool Practice::setDue(const QString &entryId, const QStringList &due, const QStringList &base, bool discarded)
{
    Store::Transaction write(m_data->m_store);
    const QVariantMap entry = available() ? m_data->m_store->get(u"lesson_entry"_s, entryId) : QVariantMap();
    if (!isLive(entry))
        return false;
    QList<LessonMarks> lessons = lessonMarks(entry.value(u"card_id"_s).toString());
    const int at = indexOf(lessons, entryId);
    if (at < 0)
        return false;
    for (const QString &id : base)
        if (!due.contains(id))
            changeMark(lessons, at, id, discarded ? LessonMarks::Dropped : LessonMarks::Taken);
    for (const QString &id : due)
        if (!base.contains(id))
            changeMark(lessons, at, id, LessonMarks::Set);
    return write.end(storeMarks(lessons));
}

QVariantList Practice::closingRows(const QString &studentId, const QString &cardId) const
{
    QVariantList binds { studentId };
    const QString where = inFamily(u"card_id"_s, cardFamily(cardId), &binds);
    const QVariantList byTime = m_data->rows(u"SELECT * FROM lesson_close WHERE deleted = 0 AND student_id = ? AND "_s + where
                                                 + u" ORDER BY closed_at, id"_s,
                                             binds);
    // Chain order: every closing after its predecessor, otherwise by time. Closings of the same
    // millisecond (a fast device, a coarse clock) must not fall back to the random part of
    // the id. A predecessor that is missing or part of a circle does not hold anything back.
    QSet<QString> known;
    for (const QVariant &v : byTime)
        known.insert(v.toMap().value(u"id"_s).toString());
    QHash<QString, QVariantList> waiting;   // predecessor id -> closings, in time order
    QSet<QString> done;
    QVariantList order;
    const std::function<void(const QVariant &)> emitWithFollowers = [&](const QVariant &v) {
        const QString id = v.toMap().value(u"id"_s).toString();
        if (done.contains(id))
            return;
        done.insert(id);
        order << v;
        for (const QVariant &next : waiting.take(id))
            emitWithFollowers(next);
    };
    for (const QVariant &v : byTime) {
        const QString predecessor = v.toMap().value(u"predecessor"_s).toString();
        if (predecessor.isEmpty() || !known.contains(predecessor) || done.contains(predecessor))
            emitWithFollowers(v);
        else
            waiting[predecessor] << v;
    }
    for (const QVariant &v : byTime)   // a circle: by time
        emitWithFollowers(v);
    std::reverse(order.begin(), order.end());   // newest first
    return order;
}

QVariantList Practice::heads(const QVariantList &rows)
{
    // The ends of the chain: closings no other closing builds on and no choice settled,
    // newest first (rows come newest first)
    QSet<QString> settled;
    for (const QVariant &v : rows) {
        const QVariantMap c = v.toMap();
        settled.insert(c.value(u"predecessor"_s).toString());
        for (const QVariant &r : fromJson(c.value(u"resolves"_s).toString()).toList())
            settled.insert(r.toString());
    }
    QVariantList out;
    for (const QVariant &v : rows)
        if (!settled.contains(v.toMap().value(u"id"_s).toString()))
            out << v;
    return out;
}

QVariantMap Practice::lastUndisputed(const QVariantList &rows, const QVariantList &ends, const QSet<QString> &exclude)
{
    // The newest closing every end builds on (walking the predecessors, guarded against circles);
    // closings of a circle never count as clear
    QHash<QString, QVariantMap> byId;
    for (const QVariant &v : rows)
        byId.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
    QSet<QString> common;
    bool firstEnd = true;
    for (const QVariant &e : ends) {
        QSet<QString> ancestors;
        QString id = e.toMap().value(u"predecessor"_s).toString();
        while (byId.contains(id) && !ancestors.contains(id)) {
            ancestors.insert(id);
            id = byId.value(id).value(u"predecessor"_s).toString();
        }
        common = firstEnd ? ancestors : common.intersect(ancestors);
        firstEnd = false;
    }
    for (const QVariant &v : rows) {   // newest first
        const QString id = v.toMap().value(u"id"_s).toString();
        if (common.contains(id) && !exclude.contains(id))
            return v.toMap();
    }
    return {};
}

Practice::Chain Practice::chain(const QString &studentId, const QString &cardId) const
{
    Chain out;
    out.rows = closingRows(studentId, cardId);
    if (out.rows.isEmpty())
        return out;
    QHash<QString, QVariantMap> byId;
    for (const QVariant &v : std::as_const(out.rows))
        byId.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
    const auto walkHits = [&byId](QString id, const QSet<QString> &targets, bool skipSelf) {
        QSet<QString> seen;
        if (skipSelf)
            id = byId.value(id).value(u"predecessor"_s).toString();
        while (byId.contains(id) && !seen.contains(id)) {
            if (targets.contains(id))
                return true;
            seen.insert(id);
            id = byId.value(id).value(u"predecessor"_s).toString();
        }
        return false;
    };
    // Closings in a circle (damaged data) that no choice of the teacher has settled
    QSet<QString> covered;
    for (const QVariant &v : std::as_const(out.rows)) {
        const QVariantMap c = v.toMap();
        if (c.value(u"kind"_s).toInt() != Choice)
            continue;
        covered.insert(c.value(u"predecessor"_s).toString());
        for (const QVariant &r : fromJson(c.value(u"resolves"_s).toString()).toList())
            covered.insert(r.toString());
    }
    QSet<QString> circle;
    for (auto it = byId.cbegin(); it != byId.cend(); ++it)
        if (walkHits(it.key(), { it.key() }, true))
            circle.insert(it.key());
    QSet<QString> unclear = circle;
    unclear.subtract(covered);

    const QVariantList ends = heads(out.rows);
    // The same closing: the same public state and the same round decision
    const auto key = [](const QVariant &v) {
        const QVariantMap c = v.toMap();
        return toJson(fromJson(c.value(u"public_state"_s).toString())) + u'|' + QString::number(c.value(u"new_round"_s).toInt());
    };
    const auto distinct = [&key](const QVariantList &list) {
        QSet<QString> keys;
        for (const QVariant &v : list)
            keys.insert(key(v));
        return keys.size();
    };
    out.conflict = distinct(ends) > 1 || !unclear.isEmpty();
    if (!out.conflict) {
        out.counts = ends.value(0).toMap();
        out.continueFrom = out.counts;
        for (int i = 1; i < ends.size(); ++i)
            out.alsoSettles << ends.at(i).toMap().value(u"id"_s).toString();
        return out;
    }
    for (const QVariant &v : std::as_const(out.rows)) {
        const QString id = v.toMap().value(u"id"_s).toString();
        if (unclear.contains(id) || !findById(ends, id).isEmpty())
            out.conflictIds << id;
    }
    // Until the teacher chooses: only a state that is certain, the newest closing every end and
    // every closing of an unsettled circle builds on (roadmap §5.2, C1); often none
    QVariantList all = ends;
    for (const QString &id : std::as_const(unclear))
        all << byId.value(id);
    out.counts = lastUndisputed(out.rows, all, circle);
    // The next closing builds on the newest end; the conflict stays until the teacher chooses
    out.continueFrom = ends.isEmpty() ? out.rows.first().toMap() : ends.first().toMap();
    return out;
}

QVariantMap Practice::stateEntry(const QVariantMap &task, const QVariantList &points, bool round)
{
    QVariantMap entry { { u"id"_s, task.value(u"id"_s) },
                        { u"title"_s, task.value(u"title"_s) },
                        { u"kind"_s, task.value(u"kind"_s) },
                        { u"state"_s, task.value(u"state"_s) },
                        { u"position"_s, task.value(u"position"_s) },
                        { u"round"_s, round } };
    QVariantList list;
    for (const QVariant &v : points) {
        const QVariantMap p = v.toMap();
        list << QVariantMap { { u"id"_s, p.value(u"id"_s) },
                              { u"text"_s, p.value(u"text"_s) },
                              { u"position"_s, p.value(u"position"_s) },
                              { u"done_on"_s, p.value(u"done_on"_s) } };
    }
    entry.insert(u"points"_s, list);
    return entry;
}

QVariantMap Practice::internalEntry(const QVariantMap &task)
{
    QVariantMap entry = stateEntry(task, {}, false);
    entry.insert(u"private"_s, task.value(u"private"_s));
    entry.insert(u"paused_until"_s, task.value(u"paused_until"_s));
    QVariantList points;
    for (const QVariant &v : task.value(u"points"_s).toList()) {
        const QVariantMap p = v.toMap();
        points << QVariantMap { { u"id"_s, p.value(u"id"_s) },
                                { u"text"_s, p.value(u"text"_s) },
                                { u"position"_s, p.value(u"position"_s) },
                                { u"done_on"_s, p.value(u"done_on"_s) },
                                { u"private"_s, p.value(u"private"_s) } };
    }
    entry.insert(u"points"_s, points);
    return entry;
}

QStringList Practice::closeLesson(const QString &entryId, const QDateTime &at)
{
    Store::Transaction write(m_data->m_store);
    if (!available())
        return {};
    Store *store = m_data->m_store;
    const QVariantMap entry = store->get(u"lesson_entry"_s, entryId);
    if (!isLive(entry) || entry.value(u"state"_s).toInt() == 2)
        return {};   // a cancelled lesson closes nothing (§7.6)
    const QString card = rootCard(entry.value(u"card_id"_s).toString());
    if (card.isEmpty())
        return {};
    QString closedAt = at.toUTC().toString(Qt::ISODateWithMs);
    // After the lessons of that day that are closed already, also when the clock of the device
    // that closed them is ahead: their order says what each of them shows (review round 4)
    for (const QVariant &v : lessonRows(card)) {
        const QVariantMap row = v.toMap();
        const QString closed = row.value(u"closed"_s).toString();
        if (row.value(u"id"_s) != entryId && row.value(u"date"_s) == entry.value(u"date"_s) && closed >= closedAt)
            closedAt = QDateTime::fromString(closed, Qt::ISODateWithMs).addMSecs(1).toUTC().toString(Qt::ISODateWithMs);
    }
    QList<LessonMarks> lessons = lessonMarks(card);   // in the order before the closing
    QStringList made;
    QList<QPair<QString, QString>> publish;   // point, closing
    bool ok = true;
    // The students who had the lesson on its day (a lesson before the end still closes, A)
    for (const QString &student : studentsOf(card, entry.value(u"date"_s).toString())) {
        // Closing again makes nothing new (I-09); a change since is a correction
        if (!m_data->rows(u"SELECT id FROM lesson_close WHERE deleted = 0 AND entry_id = ? AND student_id = ? LIMIT 1"_s,
                          { entryId, student })
                 .isEmpty())
            continue;
        const Chain before = chain(student, card);
        const QVariantMap previous = before.continueFrom;
        const QVariantMap previousState = fromJson(previous.value(u"public_state"_s).toString()).toMap();
        const bool active = taskManagementActive(student, card);
        const QString id = Qupil::newId();
        QVariantList given;
        QVariantList internal;
        for (const QVariant &v : tasks(card, student)) {
            const QVariantMap t = v.toMap();
            internal << internalEntry(t);   // everything, private parts too (history, archive)
            if (!active || t.value(u"private"_s).toBool())
                continue;
            const int state = t.value(u"state"_s).toInt();
            const bool wasGiven = !findById(previousState.value(u"tasks"_s).toList(), t.value(u"id"_s).toString()).isEmpty();
            // Given now: the active tasks (a new round); paused or finished ones only if they
            // were given before (their state becomes visible); planned ones never (I-11)
            if (state == Planned || ((state == Paused || state == Finished) && !wasGiven))
                continue;
            const bool round = state == Active;
            QVariantList points;
            for (const QVariant &pv : t.value(u"points"_s).toList()) {
                const QVariantMap p = pv.toMap();
                if (p.value(u"private"_s).toBool())
                    continue;
                const bool draft = p.value(u"published_in"_s).toString().isEmpty();
                if (draft && !round)
                    continue;   // a draft is published only with a round
                if (draft)
                    publish.append({ p.value(u"id"_s).toString(), id });
                points << p;
            }
            given << stateEntry(t, points, round);
        }
        // A round only when something is given for practice now (no empty round)
        bool anyRound = false;
        for (const QVariant &g : std::as_const(given))
            anyRound = anyRound || g.toMap().value(u"round"_s).toBool();
        // Resting task management: the lesson is recorded, the student's state stays (I-10)
        const QVariantMap publicState = active ? QVariantMap { { u"tasks"_s, numbered(given, true) } } : previousState;
        ok = ok && !store->create(u"lesson_close"_s,
                                  { { u"id"_s, id }, { u"entry_id"_s, entryId }, { u"card_id"_s, card }, { u"student_id"_s, student },
                                    { u"predecessor"_s, previous.value(u"id"_s).toString() }, { u"kind"_s, int(Closing) },
                                    { u"public_state"_s, toJson(publicState) },
                                    { u"internal_state"_s, toJson(internalOf(internal, active)) },
                                    { u"new_round"_s, active && anyRound ? 1 : 0 }, { u"closed_at"_s, closedAt },
                                    { u"resolves"_s, before.alsoSettles.isEmpty() ? QString() : toJson(before.alsoSettles) } })
                         .isEmpty();
        made << id;
    }
    for (const auto &[pointId, closingId] : std::as_const(publish))
        ok = ok && store->update(u"task_point"_s, pointId, { { u"published_in"_s, closingId } });
    if (!made.isEmpty() && entry.value(u"state"_s).toInt() != 1) {
        if (const int here = indexOf(lessons, entryId); here >= 0)
            keepShown(lessons, here);
        ok = ok && storeMarks(lessons) && store->update(u"lesson_entry"_s, entryId, { { u"state"_s, 1 } });
    }
    if (!write.end(ok))
        return {};
    return made;
}

QString Practice::correct(const QString &studentId, const QString &cardId, const QDateTime &at,
                          const QStringList &additions)
{
    Store::Transaction write(m_data->m_store);
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    const Chain before = chain(studentId, card);
    // An open conflict: the correction would go to a version the teacher cannot see; an ended
    // lesson is corrected no more (decision 18.12.2026, A)
    if (before.conflict || !stillHasLesson(card, studentId))
        return {};
    const QVariantMap previous = before.continueFrom;
    // A join or a takeover is no lesson: nothing to correct until the next lesson
    if (previous.value(u"entry_id"_s).toString().isEmpty())
        return {};
    if (previous.isEmpty())
        return {};
    const QVariantMap previousState = fromJson(previous.value(u"public_state"_s).toString()).toMap();
    const QString id = Qupil::newId();
    const QStringList family = cardFamily(card);
    const QSet<QString> chosen(additions.cbegin(), additions.cend());
    QList<QString> publish;
    QVariantList given;
    // The points as given, in their order, with their current text; then the points the teacher
    // marks as really given (A1). A withdrawn point (private or removed) goes.
    const auto pointsOf = [&](const QVariantMap &t, const QVariantList &wasPoints) {
        QVariantList points;
        QSet<QString> taken;
        QHash<QString, QVariantMap> current;
        for (const QVariant &pv : t.value(u"points"_s).toList())
            current.insert(pv.toMap().value(u"id"_s).toString(), pv.toMap());
        // A point keeps its tick of then: ticked or unticked since waits for the next closing
        // (I-24, second pre-check before round 11)
        for (const QVariant &wv : wasPoints) {
            const QString pid = wv.toMap().value(u"id"_s).toString();
            QVariantMap p = current.value(pid);
            if (p.isEmpty() || p.value(u"private"_s).toBool())
                continue;
            p.insert(u"done_on"_s, wv.toMap().value(u"done_on"_s));
            points << p;
            taken.insert(pid);
        }
        for (const QVariant &pv : t.value(u"points"_s).toList()) {
            QVariantMap p = pv.toMap();
            const QString pid = p.value(u"id"_s).toString();
            if (taken.contains(pid) || !chosen.contains(pid) || p.value(u"private"_s).toBool())
                continue;
            if (p.value(u"published_in"_s).toString().isEmpty())
                publish << pid;
            p.insert(u"done_on"_s, QString());   // given open in that lesson
            points << p;
        }
        return points;
    };
    QSet<QString> givenTasks;
    for (const QVariant &v : previousState.value(u"tasks"_s).toList()) {
        const QVariantMap was = v.toMap();
        const QVariantMap t = task(was.value(u"id"_s).toString());
        givenTasks.insert(was.value(u"id"_s).toString());
        if (t.isEmpty() || t.value(u"private"_s).toBool())
            continue;   // withdrawn
        // The state as given: a state decided since waits for the next closing (I-24)
        QVariantMap asGiven = t;
        asGiven.insert(u"state"_s, was.value(u"state"_s));
        given << stateEntry(asGiven, pointsOf(t, was.value(u"points"_s).toList()), was.value(u"round"_s).toBool());
    }
    // Did the lesson itself begin a round? When it gave nothing to practise (or its tasks rest), the
    // running round is of a lesson before, and what is added here was not given there (review round 7)
    bool ownRound = false;
    QSet<QString> seen;
    for (QVariantMap at = previous; !ownRound && isLive(at) && at.value(u"entry_id"_s) == previous.value(u"entry_id"_s)
                                    && !seen.contains(at.value(u"id"_s).toString());
         at = m_data->m_store->get(u"lesson_close"_s, at.value(u"predecessor"_s).toString())) {
        seen.insert(at.value(u"id"_s).toString());
        ownRound = at.value(u"new_round"_s).toInt() == 1;
    }
    // A whole task really given but not entered (A1, D-13): only when the teacher marks it, and
    // only a task of this student on this card; a later idea is never a correction (I-17)
    for (const QVariant &v : tasks(card, studentId)) {
        const QVariantMap t = v.toMap();
        const QString tid = t.value(u"id"_s).toString();
        if (givenTasks.contains(tid) || !chosen.contains(tid) || t.value(u"private"_s).toBool() || t.value(u"state"_s).toInt() == Planned
            || t.value(u"student_id"_s).toString() != studentId || !family.contains(t.value(u"card_id"_s).toString()))
            continue;
        // Given as running work in that lesson: finished or paused since waits for the next
        // closing (I-24) and does not lock "Doch nicht geschafft" (pre-check before round 11)
        QVariantMap asRunning = t;
        if (t.value(u"state"_s).toInt() == Finished || t.value(u"state"_s).toInt() == Paused)
            asRunning.insert(u"state"_s, int(Active));
        given << stateEntry(asRunning, pointsOf(t, {}), ownRound && asRunning.value(u"state"_s).toInt() == Active);
    }
    const QVariantMap publicState { { u"tasks"_s, numbered(given, true) } };
    if (toJson(publicState) == toJson(previousState))
        return {};   // nothing changed
    // The internal state starts from the one the lesson left, in its order, and takes only what
    // the correction gives (review rounds 10 and 11): a task decided since (finished, paused)
    // waits for the next closing (I-24); a task or point of the lesson gone since keeps its words
    // there. What the correction gives is public, in the state as given, with its points as given;
    // a private point of then that it does not give stays. A task the correction adds brings its
    // given points only, no private thought made since. Nothing created since comes in otherwise
    const QVariantList previousInternal = internalTasks(previous);
    const QVariantList now = internalState(card, studentId);
    const auto asGivenEntry = [](QVariantMap base, const QVariantMap &asGiven) {
        base.insert(u"private"_s, false);
        base.remove(u"resting"_s);
        base.insert(u"state"_s, asGiven.value(u"state"_s));
        base.insert(u"title"_s, asGiven.value(u"title"_s));   // the words the public state has
        if (asGiven.value(u"state"_s).toInt() != Paused)
            base.insert(u"paused_until"_s, QString());        // given running: no pause left (round 12)
        QVariantList points;
        QSet<QString> givenPoints;
        for (const QVariant &pv : asGiven.value(u"points"_s).toList()) {
            QVariantMap point = pv.toMap();
            point.insert(u"private"_s, false);
            givenPoints.insert(point.value(u"id"_s).toString());
            points << point;
        }
        for (const QVariant &pv : base.value(u"points"_s).toList())
            if (pv.toMap().value(u"private"_s).toBool() && !givenPoints.contains(pv.toMap().value(u"id"_s).toString()))
                points << pv;
        base.insert(u"points"_s, points);
        return base;
    };
    QVariantList internal;
    QSet<QString> inInternal;
    for (const QVariant &v : previousInternal) {
        const QVariantMap was = v.toMap();
        const QString tid = was.value(u"id"_s).toString();
        const QVariantMap asGiven = findById(given, tid);
        internal << (asGiven.isEmpty() ? was : asGivenEntry(was, asGiven));
        inInternal.insert(tid);
    }
    for (const QVariant &v : given) {
        const QVariantMap asGiven = v.toMap();
        const QString tid = asGiven.value(u"id"_s).toString();
        if (inInternal.contains(tid))
            continue;
        QVariantMap base = findById(now, tid);
        if (base.isEmpty())
            base = asGiven;
        base.insert(u"points"_s, QVariantList());   // only what is given (no thought made since)
        internal << asGivenEntry(base, asGiven);
    }
    Store *store = m_data->m_store;
    bool ok = !store->create(u"lesson_close"_s,
                             { { u"id"_s, id }, { u"entry_id"_s, previous.value(u"entry_id"_s) }, { u"card_id"_s, card },
                               { u"student_id"_s, studentId }, { u"predecessor"_s, previous.value(u"id"_s) },
                               { u"kind"_s, int(Correction) }, { u"public_state"_s, toJson(publicState) },
                               { u"internal_state"_s, toJson(QVariantMap { { u"tasks"_s, internal } }) },
                               { u"new_round"_s, 0 }, { u"closed_at"_s, at.toUTC().toString(Qt::ISODateWithMs) },
                               { u"resolves"_s, before.alsoSettles.isEmpty() ? QString() : toJson(before.alsoSettles) } })
                   .isEmpty();
    for (const QString &pointId : std::as_const(publish))
        ok = ok && store->update(u"task_point"_s, pointId, { { u"published_in"_s, id } });
    return write.end(ok) ? id : QString();
}

QVariantList Practice::internalState(const QString &cardId, const QString &studentId) const
{
    QVariantList out;
    for (const QVariant &v : tasks(cardId, studentId))
        out << internalEntry(v.toMap());
    return out;
}

QVariantMap Practice::currentState(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    return fromJson(chain(studentId, card).counts.value(u"public_state"_s).toString()).toMap();
}

bool Practice::stateIsKnown(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return true;
    const Chain c = chain(studentId, card);
    if (c.rows.isEmpty())
        return true;
    if (c.counts.isEmpty())
        return false;
    // What stateEntry() writes: a list of tasks, each with its points. Anything else in it is no
    // state somebody gave; a task that is private or gone by now still is one (review round 2)
    const auto each = [](const QJsonValue &list, const auto &fine) {
        if (list.isUndefined())
            return true;
        const QJsonArray items = list.toArray();
        return list.isArray() && std::all_of(items.begin(), items.end(), [&fine](const QJsonValue &v) {
            return !v.toObject().value(u"id"_s).toString().isEmpty() && fine(v.toObject());
        });
    };
    const QJsonDocument state = QJsonDocument::fromJson(c.counts.value(u"public_state"_s).toString().toUtf8());
    if (!state.isObject() || !each(state.object().value(u"tasks"_s), [&each](const QJsonObject &task) {
            return task.value(u"title"_s).isString() && task.value(u"state"_s).isDouble()
                   && each(task.value(u"points"_s), [](const QJsonObject &point) { return point.value(u"text"_s).isString(); });
        }))
        return false;
    const QJsonArray tasks = state.object().value(u"tasks"_s).toArray();
    // The closing can be here before what it names: another device of the teacher made that, and its
    // part of the sync comes later (what was removed keeps its record). A record without its student or
    // its task is a change that came before it
    for (const QJsonValue &v : tasks) {
        if (m_data->m_store->get(u"practice_task"_s, v.toObject().value(u"id"_s).toString()).value(u"student_id"_s).toString().isEmpty())
            return false;
        for (const QJsonValue &p : v.toObject().value(u"points"_s).toArray())
            if (m_data->m_store->get(u"task_point"_s, p.toObject().value(u"id"_s).toString()).value(u"task_id"_s).toString().isEmpty())
                return false;
    }
    // A task no lesson says it gave does not go out (studentState). When one of them cannot be read,
    // nobody can say that: the student keeps what there is (review round 4)
    const Given given = givenTasks(studentId, card);
    return given.readable || std::all_of(tasks.begin(), tasks.end(), [&given](const QJsonValue &v) {
        return given.tasks.contains(v.toObject().value(u"id"_s).toString());
    });
}

Practice::Given Practice::givenTasks(const QString &studentId, const QString &card) const
{
    // Written only when it is so, or as true and false; anything else says neither (review round 5)
    const auto yesOrNo = [](const QJsonValue &v) { return v.isUndefined() || v.isBool(); };
    Given given;
    QSet<QString> closings;
    QSet<QString> before;
    for (const QVariant &v : card.isEmpty() ? QVariantList() : closingRows(studentId, card)) {
        const QVariantMap row = v.toMap();
        closings.insert(row.value(u"id"_s).toString());
        before.insert(row.value(u"predecessor"_s).toString());
        const QJsonObject state = QJsonDocument::fromJson(row.value(u"internal_state"_s).toString().toUtf8()).object();
        const QJsonArray tasks = state.value(u"tasks"_s).toArray();
        const bool readable = state.value(u"tasks"_s).isArray() && yesOrNo(state.value(u"resting"_s))
                              && std::all_of(tasks.begin(), tasks.end(), [&yesOrNo](const QJsonValue &v) {
                                     const QJsonObject task = v.toObject();
                                     return !task.value(u"id"_s).toString().isEmpty() && task.value(u"state"_s).isDouble()
                                            && yesOrNo(task.value(u"resting"_s)) && yesOrNo(task.value(u"private"_s));
                                 });
        given.readable = given.readable && readable;
        // One that cannot be read says nothing, also not that it gave a task (review round 6); a
        // lesson with resting tasks gave none
        if (!readable || state.value(u"resting"_s).toBool())
            continue;
        for (const QJsonValue &t : tasks) {
            const QJsonObject task = t.toObject();
            // What is given for the first time is running then. Paused, finished or planned is only
            // what the teacher noted; the lesson that gave it says so itself (review round 4)
            if (!task.value(u"resting"_s).toBool() && !task.value(u"private"_s).toBool() && task.value(u"state"_s).toInt() == Active)
                given.tasks.insert(task.value(u"id"_s).toString());
        }
    }
    before.remove(QString());
    given.allHere = closings.contains(before);
    return given;
}

QString Practice::lastLesson(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    QString last;
    for (const QVariant &v : card.isEmpty() ? QVariantList() : closingRows(studentId, card))
        last = std::max(last, m_data->m_store->get(u"lesson_entry"_s, v.toMap().value(u"entry_id"_s).toString()).value(u"date"_s).toString());
    return last;
}

QString Practice::givenSince(const QString &studentId, const QString &taskId) const
{
    if (!available())
        return {};
    const QString card = rootCard(m_data->m_store->get(u"practice_task"_s, taskId).value(u"card_id"_s).toString());
    QString first;
    for (const QVariant &v : card.isEmpty() ? QVariantList() : closingRows(studentId, card)) {
        const QVariantMap row = v.toMap();
        const QVariantMap entry = findById(fromJson(row.value(u"public_state"_s).toString()).toMap().value(u"tasks"_s).toList(), taskId);
        if (entry.isEmpty() || entry.value(u"state"_s).toInt() != Active)
            continue;
        const QString day = m_data->m_store->get(u"lesson_entry"_s, row.value(u"entry_id"_s).toString()).value(u"date"_s).toString();
        if (!day.isEmpty() && (first.isEmpty() || day < first))
            first = day;
    }
    return first;
}

QVariantMap Practice::studentState(const QString &studentId, const QString &cardId) const
{
    QVariantMap state = currentState(studentId, cardId);
    // By what holds now: a closing never changes, what is private can. And only what belongs to
    // this student and this card (or one linked with it) and was given: no task that was only
    // planned (D-15), no point that is a draft (D-05), whatever a damaged closing holds (S4)
    const auto now = [this](const QString &entity, const QVariantMap &given) {
        const QVariantMap row = m_data->m_store->get(entity, given.value(u"id"_s).toString());
        return isLive(row) && row.value(u"private"_s).toInt() == 0 ? row : QVariantMap();
    };
    // … and that a lesson of theirs gave. When a closing before these has not arrived yet, it may be
    // the one that did
    const QString card = rootCard(cardId);
    const Given given = givenTasks(studentId, card);
    QVariantList shown;
    for (const QVariant &v : state.value(u"tasks"_s).toList()) {
        QVariantMap task = v.toMap();
        const QVariantMap row = now(u"practice_task"_s, task);
        if (row.isEmpty() || row.value(u"student_id"_s).toString() != studentId || rootCard(row.value(u"card_id"_s).toString()) != card
            || task.value(u"state"_s).toInt() == Planned)
            continue;
        if (!given.tasks.contains(row.value(u"id"_s).toString()) && (given.allHere || row.value(u"state"_s).toInt() == Planned))
            continue;
        QVariantList points = task.value(u"points"_s).toList();
        points.removeIf([&](const QVariant &p) {
            const QVariantMap point = now(u"task_point"_s, p.toMap());
            return point.value(u"task_id"_s) != row.value(u"id"_s) || point.value(u"published_in"_s).toString().isEmpty();
        });
        task.insert(u"points"_s, points);
        shown << task;
    }
    if (state.contains(u"tasks"_s))
        state.insert(u"tasks"_s, shown);
    return state;
}

QString Practice::activeRound(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    const Chain c = chain(studentId, card);
    QHash<QString, QVariantMap> byId;
    for (const QVariant &v : c.rows)
        byId.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
    // Back along the predecessors to the newest round (guarded against circles)
    QVariantMap at = c.counts;
    QSet<QString> seen;
    while (!at.isEmpty()) {
        const QString id = at.value(u"id"_s).toString();
        if (seen.contains(id))
            break;
        seen.insert(id);
        if (at.value(u"new_round"_s).toInt() == 1)
            return id;
        at = byId.value(at.value(u"predecessor"_s).toString());
    }
    return {};
}

QVariantList Practice::conflicts(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    const Chain c = chain(studentId, card);
    if (!c.conflict)
        return {};
    return { QVariantMap { { u"closings"_s, c.conflictIds } } };
}

QString Practice::choose(const QString &studentId, const QString &cardId, const QString &closingId, const QDateTime &at)
{
    Store::Transaction write(m_data->m_store);
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    // An ended lesson's card is a record (decision 18.12.2026 A, review round 4): no choice
    if (!stillHasLesson(card, studentId))
        return {};
    const Chain c = chain(studentId, card);
    if (!c.conflict || !c.conflictIds.contains(closingId))
        return {};   // only a closing of the conflict
    const QVariantMap chosen = findById(c.rows, closingId);
    QStringList others = c.conflictIds;
    others.removeAll(closingId);
    // The chosen state continues; the others stay, settled; no round (roadmap §5.2). A task the
    // chosen version shows finished is finished (B1): the next closing does not show it again
    Store *store = m_data->m_store;
    bool ok = true;
    // The choice decides the states in which the versions differ, and the tasks follow it:
    // a task the chosen version shows finished is finished (B1); otherwise a task still in the
    // state of a version not chosen takes the chosen state; a state set after the closings
    // (none of the versions has it) stays. States the versions agree on are not touched.
    const auto statesIn = [](const QVariantMap &closingRow) {
        QHash<QString, int> states;
        for (const char *field : { "internal_state", "public_state" })   // public wins: what was given
            for (const QVariant &v : fromJson(closingRow.value(QLatin1StringView(field)).toString()).toMap().value(u"tasks"_s).toList())
                states.insert(v.toMap().value(u"id"_s).toString(), v.toMap().value(u"state"_s).toInt());
        return states;
    };
    const QHash<QString, int> chosenStates = statesIn(chosen);
    // The end day of a pause in the chosen version (internal state; older closings have none:
    // then none, as before – review round 5)
    QHash<QString, QString> chosenUntil;
    for (const QVariant &v : fromJson(chosen.value(u"internal_state"_s).toString()).toMap().value(u"tasks"_s).toList())
        if (v.toMap().contains(u"paused_until"_s))   // "" is an open pause; missing says nothing (fresh check, round 7)
            chosenUntil.insert(v.toMap().value(u"id"_s).toString(), v.toMap().value(u"paused_until"_s).toString());
    QList<QHash<QString, int>> otherStates;
    QHash<QString, QSet<QString>> otherUntil;   // the pause ends of the versions not chosen
    for (const QString &id : std::as_const(others)) {
        const QVariantMap row = findById(c.rows, id);
        otherStates << statesIn(row);
        for (const QVariant &v : fromJson(row.value(u"internal_state"_s).toString()).toMap().value(u"tasks"_s).toList())
            // A running version has no end day (round 6); an old closing without "paused_until"
            // says nothing about it (review round 7)
            if (v.toMap().value(u"state"_s).toInt() == Paused && v.toMap().contains(u"paused_until"_s))
                otherUntil[v.toMap().value(u"id"_s).toString()].insert(v.toMap().value(u"paused_until"_s).toString());
    }
    for (auto it = chosenStates.cbegin(); it != chosenStates.cend(); ++it) {
        QSet<int> discarded;
        for (const QHash<QString, int> &states : std::as_const(otherStates))
            if (states.contains(it.key()) && states.value(it.key()) != it.value())
                discarded.insert(states.value(it.key()));
        const QVariantMap row = store->get(u"practice_task"_s, it.key());
        // Paused already, with the end day of a version not chosen: the chosen day (both versions
        // paused until different days, or the row has the chosen state already, round 6) – also
        // an open pause of the chosen version ("" clears the other's end, review round 6)
        const QString chosenDay = chosenUntil.value(it.key());
        const QString nowDay = row.value(u"paused_until"_s).toString();
        if (it.value() == Paused && isLive(row) && row.value(u"state"_s).toInt() == Paused && chosenUntil.contains(it.key())
            && nowDay != chosenDay && otherUntil.value(it.key()).contains(nowDay)) {
            ok = ok && store->update(u"practice_task"_s, it.key(), { { u"paused_until"_s, chosenDay } });
            continue;
        }
        if (discarded.isEmpty())
            continue;   // the versions agree on this task: not decided here
        if (!isLive(row) || row.value(u"state"_s).toInt() == it.value())
            continue;
        const int now = row.value(u"state"_s).toInt();
        if (it.value() != Finished && !discarded.contains(now))
            continue;   // decided after the closings: stays
        ok = ok && store->update(u"practice_task"_s, it.key(),
                                 { { u"state"_s, it.value() },
                                   { u"paused_until"_s, it.value() == Paused ? chosenUntil.value(it.key()) : QString() },
                                   { u"finished"_s, it.value() == Finished ? m_data->today() : QString() } });
    }
    const QString made = ok ? store->create(u"lesson_close"_s,
                                   { { u"entry_id"_s, chosen.value(u"entry_id"_s) }, { u"card_id"_s, card },
                                     { u"student_id"_s, studentId }, { u"predecessor"_s, closingId }, { u"kind"_s, int(Choice) },
                                     { u"public_state"_s, chosen.value(u"public_state"_s) },
                                     { u"internal_state"_s, chosen.value(u"internal_state"_s) }, { u"new_round"_s, 0 },
                                     { u"closed_at"_s, at.toUTC().toString(Qt::ISODateWithMs) },
                                     { u"resolves"_s, toJson(others) } })
                            : QString();
    return write.end(ok && !made.isEmpty()) ? made : QString();
}

QVariantMap Practice::closing(const QString &closingId) const
{
    const QVariantMap row = available() ? m_data->m_store->get(u"lesson_close"_s, closingId) : QVariantMap();
    if (!isLive(row))
        return {};
    return { { u"id"_s, row.value(u"id"_s) },
             { u"entry_id"_s, row.value(u"entry_id"_s) },
             { u"card_id"_s, row.value(u"card_id"_s) },
             { u"student_id"_s, row.value(u"student_id"_s) },
             { u"predecessor"_s, row.value(u"predecessor"_s).toString() },
             { u"kind"_s, row.value(u"kind"_s).toInt() },
             { u"new_round"_s, row.value(u"new_round"_s).toInt() },
             { u"closed_at"_s, row.value(u"closed_at"_s).toString() },
             { u"public_state"_s, fromJson(row.value(u"public_state"_s).toString()).toMap() },
             { u"internal_state"_s, fromJson(row.value(u"internal_state"_s).toString()).toMap() } };
}

QVariantList Practice::closings(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    QVariantList out;
    const QVariantList rows = closingRows(studentId, card);   // newest first, in chain order
    for (auto it = rows.crbegin(); it != rows.crend(); ++it)
        out << closing(it->toMap().value(u"id"_s).toString());
    return out;
}

// ------------------------------------------------------------------ feedback

bool Practice::recordFeedback(const QString &taskId, const QString &studentId, const QString &round, int practised,
                              int works, bool done, qint64 at, const QVariantMap &times)
{
    Store::Transaction write(m_data->m_store);
    if (!available() || round.isEmpty())
        return false;
    if (practised < NotChosen || practised > NotAtAll || works < 0 || works > 3)
        return false;   // outside the scales (Practised; works 0 … 3)
    // When each part was said; without times all three at once
    QJsonObject said { { u"practised"_s, practised }, { u"works"_s, works }, { u"done"_s, done }, { u"at"_s, double(at) } };
    if (!times.isEmpty())
        said.insert(u"times"_s, QJsonObject::fromVariantMap(times));
    const QJsonObject mine = Qupil::Booklet::mergeAnswers({ said });
    if (mine.isEmpty())
        return false;   // nothing said
    // Each answer is a record of its own that never changes. Its content is its name: the same
    // answer is one record, however often its file is read and on whichever device. Every other one
    // is kept, also when it changes nothing now: with one that comes later it can (review round 2)
    QJsonObject keptTimes = mine.value(u"times"_s).toObject();
    if (said.value(u"times"_s).toObject().value(u"old"_s).toBool())
        keptTimes.insert(u"old"_s, true);
    const QString text = QString::fromUtf8(QJsonDocument(keptTimes).toJson(QJsonDocument::Compact));
    const int saidPractised = mine.value(u"practised"_s).toInt();
    const int saidWorks = mine.value(u"works"_s).toInt();
    const int saidDone = mine.value(u"done"_s).toBool() ? 1 : 0;
    const QString id = QUuid::createUuidV5(kCardNamespace, u"feedback:%1|%2|%3|%4|%5|%6|%7"_s.arg(taskId, studentId, round)
                                                               .arg(saidPractised)
                                                               .arg(saidWorks)
                                                               .arg(saidDone)
                                                               .arg(text))
                           .toString(QUuid::WithoutBraces);
    Store *store = m_data->m_store;
    if (store->exists(u"task_feedback"_s, id))
        return true;   // already taken in
    const QVariantMap t = store->get(u"practice_task"_s, taskId);
    if (!isLive(t) || t.value(u"student_id"_s).toString() != studentId)
        return false;   // not this student's task
    // The round: a closing of this student on the task's card (or a card linked with it)
    const QVariantMap closingRow = store->get(u"lesson_close"_s, round);
    const QString card = rootCard(t.value(u"card_id"_s).toString());
    if (!isLive(closingRow) || closingRow.value(u"student_id"_s).toString() != studentId || card.isEmpty()
        || rootCard(closingRow.value(u"card_id"_s).toString()) != card || closingRow.value(u"new_round"_s).toInt() != 1)
        return false;   // a real round only, not a correction, choice or closing without a round
    // The task was given for practice in that round: in its closing or in a correction of it
    // (a forgotten task added by correction belongs to the round it was corrected into, A1)
    const QVariantList rows = closingRows(studentId, card);
    QHash<QString, QVariantMap> byId;
    for (const QVariant &v : rows)
        byId.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
    bool given = false;
    for (const QVariant &v : rows) {
        QVariantMap at = v.toMap();
        const QVariantMap entry = findById(fromJson(at.value(u"public_state"_s).toString()).toMap().value(u"tasks"_s).toList(), taskId);
        if (!entry.value(u"round"_s).toBool())
            continue;
        QSet<QString> seen;   // the round this closing belongs to (guarded against circles)
        while (!at.isEmpty() && !seen.contains(at.value(u"id"_s).toString()) && at.value(u"new_round"_s).toInt() != 1) {
            seen.insert(at.value(u"id"_s).toString());
            at = byId.value(at.value(u"predecessor"_s).toString());
        }
        if (at.value(u"id"_s).toString() == round && at.value(u"new_round"_s).toInt() == 1) {
            given = true;
            break;
        }
    }
    if (!given)
        return false;
    return write.end(!store->create(u"task_feedback"_s, { { u"id"_s, id }, { u"task_id"_s, taskId }, { u"student_id"_s, studentId },
                                                { u"round"_s, round }, { u"practised"_s, saidPractised }, { u"works"_s, saidWorks },
                                                { u"done"_s, saidDone }, { u"at"_s, qint64(mine.value(u"at"_s).toDouble()) }, { u"times"_s, text } })
                .isEmpty());
}

QJsonObject Practice::answer(const QString &taskId, const QString &studentId, const QString &round) const
{
    return available() ? Qupil::Booklet::mergeAnswers(storedAnswers(taskId, studentId).value(round)) : QJsonObject();
}

QHash<QString, QList<QJsonObject>> Practice::storedAnswers(const QString &taskId, const QString &studentId) const
{
    QHash<QString, QList<QJsonObject>> out;
    for (const QVariant &v : m_data->rows(u"SELECT round, practised, works, done, at, times FROM task_feedback "
                                          u"WHERE deleted = 0 AND task_id = ? AND student_id = ?"_s, { taskId, studentId })) {
        const QVariantMap r = v.toMap();
        QJsonObject said { { u"practised"_s, r.value(u"practised"_s).toInt() }, { u"works"_s, r.value(u"works"_s).toInt() },
                           { u"done"_s, r.value(u"done"_s).toInt() != 0 }, { u"at"_s, r.value(u"at"_s).toDouble() } };
        const QVariantMap times = fromJson(r.value(u"times"_s).toString()).toMap();
        if (!times.isEmpty())   // without: all parts at once
            said.insert(u"times"_s, QJsonObject::fromVariantMap(times));
        out[r.value(u"round"_s).toString()] << said;
    }
    return out;
}

QVariantList Practice::feedback(const QString &taskId, const QString &studentId) const
{
    if (!available())
        return {};
    QVariantList out;
    // In the order of the rounds (the chain of closings), not of the arrival; an answer for a
    // round this device does not know yet comes last
    QHash<QString, int> position;
    const QString card = m_data->m_store->get(u"practice_task"_s, taskId).value(u"card_id"_s).toString();
    const QVariantList chain = card.isEmpty() ? QVariantList() : closingRows(studentId, rootCard(card));
    for (int i = 0; i < chain.size(); ++i)
        position.insert(chain.at(i).toMap().value(u"id"_s).toString(), chain.size() - i);
    // One answer per round, put together from all that is stored
    QVariantList rows;
    const QHash<QString, QList<QJsonObject>> stored = storedAnswers(taskId, studentId);
    for (auto it = stored.constBegin(); it != stored.constEnd(); ++it) {
        QVariantMap answer = Qupil::Booklet::mergeAnswers(it.value()).toVariantMap();
        answer.insert(u"round"_s, it.key());
        rows << answer;
    }
    std::sort(rows.begin(), rows.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(u"round"_s).toString() < b.toMap().value(u"round"_s).toString();
    });
    std::stable_sort(rows.begin(), rows.end(), [&position](const QVariant &a, const QVariant &b) {
        return position.value(a.toMap().value(u"round"_s).toString(), INT_MAX)
               < position.value(b.toMap().value(u"round"_s).toString(), INT_MAX);
    });
    for (const QVariant &v : std::as_const(rows)) {
        const QVariantMap r = v.toMap();
        QVariantMap answer { { u"round"_s, r.value(u"round"_s) },
                             { u"practised"_s, r.value(u"practised"_s).toInt() },
                             { u"works"_s, r.value(u"works"_s).toInt() },
                             { u"done"_s, r.value(u"done"_s).toBool() },
                             { u"at"_s, qint64(r.value(u"at"_s).toDouble()) },
                             { u"times"_s, r.value(u"times"_s) } };
        if (r.contains(u"seen"_s))   // a later word that does not count just now (AnswerMerge.h)
            answer.insert(u"seen"_s, r.value(u"seen"_s));
        out << answer;
    }
    return out;
}

int Practice::practisedFill(int practised)
{
    if (practised == NotAtAll)
        return 0;
    return practised >= Little && practised <= Much ? practised : -1;
}

// ------------------------------------------------------------------ history (phase 3)

QVariantList Practice::history(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return {};
    Store *store = m_data->m_store;
    const Chain c = chain(studentId, card);
    QHash<QString, QVariantMap> byId;
    for (const QVariant &v : c.rows)
        byId.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
    // The closings that count: back from the one that counts along the predecessors (guarded
    // against circles); a join also brings the history of the card that joined (its resolves).
    // A version not chosen is settled by a choice, not joined: it stays out.
    QSet<QString> counted;
    QStringList todo { c.counts.value(u"id"_s).toString() };
    while (!todo.isEmpty()) {
        const QVariantMap at = byId.value(todo.takeLast());
        const QString id = at.value(u"id"_s).toString();
        if (at.isEmpty() || counted.contains(id))
            continue;
        counted.insert(id);
        todo << at.value(u"predecessor"_s).toString();
        if (at.value(u"kind"_s).toInt() == Joined)
            for (const QVariant &r : fromJson(at.value(u"resolves"_s).toString()).toList())
                todo << r.toString();
    }
    // One lesson: its closing, then corrections or a choice of it; it starts from the state of
    // its closing's predecessor. Joining two cards or a takeover is no lesson.
    struct Lesson { QVariantMap first, last, base; QString correctedAt; };
    QList<Lesson> lessons;
    QHash<QString, int> lessonOf;   // entry id -> index
    for (auto it = c.rows.crbegin(); it != c.rows.crend(); ++it) {   // oldest first, chain order
        const QVariantMap row = it->toMap();
        const QString entry = row.value(u"entry_id"_s).toString();
        if (entry.isEmpty() || !counted.contains(row.value(u"id"_s).toString()))
            continue;
        if (!lessonOf.contains(entry)) {
            lessonOf.insert(entry, lessons.size());
            lessons << Lesson { row, row, byId.value(row.value(u"predecessor"_s).toString()), {} };
            continue;
        }
        Lesson &l = lessons[lessonOf.value(entry)];
        l.last = row;
        if (row.value(u"kind"_s).toInt() == Correction)
            l.correctedAt = row.value(u"closed_at"_s).toString();
    }

    QHash<QString, QVariantList> answers;   // task id -> feedback, read once
    QVariantList out;
    for (auto it = lessons.crbegin(); it != lessons.crend(); ++it) {   // newest first
        const QVariantMap &first = it->first;
        const bool resting = fromJson(first.value(u"internal_state"_s).toString()).toMap().value(u"resting"_s).toBool();
        const QString round = first.value(u"new_round"_s).toInt() == 1 ? first.value(u"id"_s).toString() : QString();
        const QVariantList lines = resting ? QVariantList() : linesOf(it->last, it->base);
        QVariantMap feedback;
        if (!round.isEmpty()) {
            for (const QVariant &lv : lines) {
                const QString task = lv.toMap().value(u"task_id"_s).toString();
                if (!answers.contains(task))
                    answers.insert(task, this->feedback(task, studentId));
                for (const QVariant &a : answers.value(task))
                    if (a.toMap().value(u"round"_s).toString() == round)
                        feedback.insert(task, a);
            }
        }
        out << QVariantMap { { u"id"_s, first.value(u"id"_s) },
                             { u"entry_id"_s, first.value(u"entry_id"_s) },
                             { u"date"_s, lesson(first.value(u"entry_id"_s).toString()).value(u"date"_s) },
                             { u"round"_s, round },
                             { u"resting"_s, resting },
                             { u"corrected_at"_s, it->correctedAt },
                             { u"lines"_s, lines },
                             { u"original"_s, it->correctedAt.isEmpty() || resting ? QVariantList() : linesOf(first, it->base) },
                             { u"feedback"_s, feedback } };
    }
    return out;
}

QVariantList Practice::linesOf(const QVariantMap &row, const QVariantMap &base) const
{
    Store *store = m_data->m_store;
    // A task or point reads as it reads now; one that is gone keeps its words
    const auto title = [store](const QVariantMap &t) {
        const QVariantMap now = store->get(u"practice_task"_s, t.value(u"id"_s).toString());
        return isLive(now) ? now.value(u"title"_s).toString() : t.value(u"title"_s).toString();
    };
    const auto text = [store](const QVariantMap &p) {
        const QVariantMap now = store->get(u"task_point"_s, p.value(u"id"_s).toString());
        return isLive(now) ? now.value(u"text"_s).toString() : p.value(u"text"_s).toString();
    };
    const auto tasksIn = [](const QVariantMap &closing, const char *field) {
        return fromJson(closing.value(QLatin1StringView(field)).toString()).toMap().value(u"tasks"_s).toList();
    };
    QVariantList lines;
    const QVariantList given = tasksIn(row, "public_state");
    const QVariantList internal = tasksIn(row, "internal_state");
    const QVariantList baseGiven = tasksIn(base, "public_state");
    const QVariantList baseInternal = tasksIn(base, "internal_state");
    // Teacher's order: the internal state has every task; a public task counts as given
    QStringList order;
    for (const QVariant &v : internal)
        order << v.toMap().value(u"id"_s).toString();
    for (const QVariant &v : given)
        if (!order.contains(v.toMap().value(u"id"_s).toString()))
            order << v.toMap().value(u"id"_s).toString();
    for (const QString &id : std::as_const(order)) {
        const QVariantMap inside = findById(internal, id);
        const bool isPrivate = inside.value(u"private"_s).toBool();
        const QVariantMap now = isPrivate ? inside : findById(given, id);
        if (now.isEmpty())
            continue;   // not given (planned, or only a draft)
        const QVariantMap before = isPrivate ? findById(baseInternal, id) : findById(baseGiven, id);
        const int state = now.value(u"state"_s).toInt();
        const int was = before.isEmpty() ? Planned : before.value(u"state"_s).toInt();
        QString kind;
        if (was == Planned)
            kind = state == Active ? u"new"_s : state == Finished ? u"done"_s : QString();
        else if (state == Finished && was != Finished)
            kind = u"done"_s;
        else if (state == Paused && was != Paused)
            kind = u"paused"_s;
        else if (state == Active)
            kind = was == Paused ? u"resumed"_s : u"on"_s;
        if (kind.isEmpty())
            continue;   // nothing new about it (still paused, finished earlier, planned)
        // The points as given, then the teacher's own points of the task
        QVariantList points;
        QVariantList beforePoints = before.value(u"points"_s).toList();
        for (const QVariant &pv : now.value(u"points"_s).toList()) {
            QVariantMap p = pv.toMap();
            p.insert(u"private"_s, isPrivate || p.value(u"private"_s).toBool());
            points << p;
        }
        if (!isPrivate) {
            for (const QVariant &pv : inside.value(u"points"_s).toList())
                if (pv.toMap().value(u"private"_s).toBool())
                    points << pv;
            for (const QVariant &pv : findById(baseInternal, id).value(u"points"_s).toList())
                if (pv.toMap().value(u"private"_s).toBool())
                    beforePoints << pv;
        }
        QVariantList changes;
        int open = 0;
        for (const QVariant &pv : std::as_const(points)) {
            const QVariantMap p = pv.toMap();
            const QVariantMap had = findById(beforePoints, p.value(u"id"_s).toString());
            const bool done = !p.value(u"done_on"_s).toString().isEmpty();
            QString mark;
            if (done && (had.isEmpty() || had.value(u"done_on"_s).toString().isEmpty()))
                mark = u"✓"_s;
            else if (had.isEmpty() && !done)
                mark = u"+"_s;
            else if (!done)
                ++open;   // goes on unchanged
            if (!mark.isEmpty())
                changes << QVariantMap { { u"kind"_s, mark }, { u"point_id"_s, p.value(u"id"_s) }, { u"text"_s, text(p) },
                                         { u"private"_s, p.value(u"private"_s).toBool() } };
        }
        lines << QVariantMap { { u"task_id"_s, id },
                               { u"title"_s, title(now) },
                               { u"kind"_s, kind },
                               { u"until"_s, kind == u"paused"_s ? inside.value(u"paused_until"_s).toString() : QString() },
                               { u"private"_s, isPrivate },
                               { u"open"_s, open },
                               { u"changes"_s, changes } };
    }
    return lines;
}

QVariantList Practice::closingLines(const QString &closingId) const
{
    if (!available())
        return {};
    const QVariantMap row = m_data->m_store->get(u"lesson_close"_s, closingId);
    if (!isLive(row))
        return {};
    const QVariantMap base = m_data->m_store->get(u"lesson_close"_s, row.value(u"predecessor"_s).toString());
    return linesOf(row, isLive(base) ? base : QVariantMap());
}

bool Practice::canCorrect(const QString &studentId, const QString &cardId) const
{
    const QString card = available() ? rootCard(cardId) : QString();
    if (card.isEmpty())
        return false;
    // While two versions disagree the history shows neither: first choose (review round 2)
    const Chain c = chain(studentId, card);
    return !c.conflict && !c.continueFrom.value(u"entry_id"_s).toString().isEmpty();
}

bool Practice::canReopen(const QString &taskId) const
{
    const QVariantMap t = available() ? m_data->m_store->get(u"practice_task"_s, taskId) : QVariantMap();
    if (!isLive(t) || t.value(u"state"_s).toInt() != Finished)
        return false;
    const QString card = rootCard(t.value(u"card_id"_s).toString());
    // Only the valid chain: the closing that counts and what it builds on, not a version
    // the teacher did not choose
    QVariantList valid;
    if (!card.isEmpty()) {
        const Chain c = chain(t.value(u"student_id"_s).toString(), card);
        QHash<QString, QVariantMap> byId;
        for (const QVariant &v : c.rows)
            byId.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
        QVariantMap at = c.counts;
        QSet<QString> seen;
        while (!at.isEmpty() && !seen.contains(at.value(u"id"_s).toString())) {
            seen.insert(at.value(u"id"_s).toString());
            valid << at;
            at = byId.value(at.value(u"predecessor"_s).toString());
        }
        // While a conflict is open, every version of it counts: the teacher may still
        // choose the one that shows the task finished
        for (const QString &id : c.conflictIds)
            valid << byId.value(id);
    }
    for (const QVariant &v : std::as_const(valid)) {
        const QVariantMap c = v.toMap();
        for (const char *field : { "public_state", "internal_state" })
            if (findById(fromJson(c.value(QLatin1StringView(field)).toString()).toMap().value(u"tasks"_s).toList(), taskId)
                    .value(u"state"_s)
                    .toInt()
                == Finished)
                return false;
    }
    return true;
}
