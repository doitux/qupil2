// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The functions of the test-mode teacher screen (prototype UI) on top of the schema-9 task
// model (Practice, docs/tasks-model.md). They keep the screen's data shape; the model is
// Practice's. Productive databases (schema 8) cannot reach any of it: Practice::available()
// is false there.

#include "DataService.h"

#include <QDate>

#include "Clock.h"
#include "Practice.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace {

QString stateName(int state)
{
    switch (state) {
    case Practice::Planned: return u"plan"_s;
    case Practice::Paused: return u"pause"_s;
    case Practice::Finished: return u"done"_s;
    default: return u"run"_s;
    }
}

//! A point as the screen shows it
QVariantMap screenPoint(const QVariantMap &p)
{
    return { { u"id"_s, p.value(u"id"_s) },
             { u"text"_s, p.value(u"text"_s).toString() },
             { u"done"_s, !p.value(u"done_on"_s).toString().isEmpty() },
             { u"priv"_s, p.value(u"private"_s).toBool() },
             { u"position"_s, p.value(u"position"_s).toInt() } };
}

QVariantMap screenTask(const QVariantMap &t)
{
    QVariantList points;
    for (const QVariant &v : t.value(u"points"_s).toList())
        points << screenPoint(v.toMap());
    QVariantMap task = t;
    task.insert(u"points"_s, points);
    task.insert(u"state"_s, stateName(t.value(u"state"_s).toInt()));
    task.insert(u"until"_s, t.value(u"paused_until"_s).toString());
    return task;
}

} // namespace

bool DataService::practiceTasksAvailable() const
{
    return m_practice->available();
}

QVariantList DataService::practiceTasks(const QString &membershipId) const
{
    const QString card = m_practice->cardOf(membershipId);
    if (card.isEmpty())
        return {};
    QVariantList out;
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    for (const QVariant &v : m_practice->tasks(card, student))
        out << screenTask(v.toMap());
    return out;
}

QString DataService::savePracticeTask(const QString &studentId, const QString &membershipId, const QString &id,
                                       const QString &title, const QVariantList &points)
{
    if (!m_practice->available() || studentId.isEmpty() || title.trimmed().isEmpty())
        return {};
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (membership.value(u"student_id"_s).toString() != studentId)
        return {};
    const QString card = m_practice->ensureCard(membershipId);
    if (card.isEmpty())
        return {};
    QVariantMap existing;
    if (!id.isEmpty()) {
        existing = m_practice->task(id);
        if (existing.isEmpty() || existing.value(u"card_id"_s).toString() != card
            || existing.value(u"student_id"_s).toString() != studentId)
            return {};
    }
    QSet<QString> before;
    for (const QVariant &v : existing.value(u"points"_s).toList())
        before.insert(v.toMap().value(u"id"_s).toString());

    m_store->beginBatch();
    QString taskId = id;
    bool ok = true;
    if (taskId.isEmpty()) {
        taskId = m_practice->addTask(card, studentId, title);
        ok = !taskId.isEmpty();
    } else if (existing.value(u"title"_s).toString() != title.trimmed()) {
        ok = m_practice->setTaskTitle(taskId, title);
    }
    QSet<QString> kept;
    int position = 0;
    for (const QVariant &v : points) {
        if (!ok)
            break;
        const QVariantMap in = v.toMap();
        const QString text = in.value(u"text"_s).toString().trimmed();
        if (text.isEmpty())
            continue;
        QString pointId = in.value(u"id"_s).toString();
        const bool priv = in.value(u"priv"_s, in.value(u"private"_s)).toBool();
        if (pointId.isEmpty()) {
            pointId = m_practice->addPoint(taskId, text, priv);
            ok = !pointId.isEmpty();
        } else if (!before.contains(pointId)) {
            ok = false;   // a point of another task
        } else {
            const QVariantMap now = m_practice->point(pointId);
            if (now.value(u"text"_s).toString() != text)
                ok = ok && m_practice->setPointText(pointId, text);
            if (now.value(u"private"_s).toBool() != priv)
                ok = ok && m_practice->setPointPrivate(pointId, priv);
        }
        if (!ok)
            break;
        // Ticked today, or untick; a day already set stays
        const bool done = in.value(u"done"_s).toBool();
        const bool wasDone = !m_practice->point(pointId).value(u"done_on"_s).toString().isEmpty();
        if (done && !wasDone)
            ok = m_practice->tickPoint(pointId, today());
        else if (!done && wasDone)
            ok = m_practice->untickPoint(pointId);
        if (ok && m_practice->point(pointId).value(u"position"_s).toInt() != position)
            ok = m_store->update(u"task_point"_s, pointId, { { u"position"_s, position } });
        kept.insert(pointId);
        ++position;
    }
    for (const QString &pointId : std::as_const(before))
        if (ok && !kept.contains(pointId))
            ok = m_practice->removePoint(pointId);
    const bool committed = m_store->endBatch(ok);
    return ok && committed ? taskId : QString();
}

bool DataService::movePracticeTask(const QString &membershipId, const QString &id, int delta)
{
    const QString card = m_practice->cardOf(membershipId);
    return !card.isEmpty() && m_practice->task(id).value(u"card_id"_s).toString() == card && m_practice->moveTask(id, delta);
}

bool DataService::deletePracticeTask(const QString &id)
{
    return m_practice->removeTask(id);
}

QString DataService::completePracticeLesson(const QString &studentId, const QString &membershipId, const QString &date)
{
    if (!m_practice->available() || !QDate::fromString(date, Qt::ISODate).isValid()
        || m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString() != studentId)
        return {};
    const QString card = m_practice->ensureCard(membershipId);
    if (card.isEmpty())
        return {};
    // The screen closes "today's lesson": one lesson of the card on that day
    QString entry;
    for (const QVariant &v : rows(u"SELECT id FROM lesson_entry WHERE deleted = 0 AND card_id = ? AND date = ? AND state <> 2 "
                                  u"ORDER BY id LIMIT 1"_s,
                                  { card, date }))
        entry = v.toMap().value(u"id"_s).toString();
    if (entry.isEmpty())
        entry = m_practice->addLesson(card, date);
    if (entry.isEmpty())
        return {};
    m_practice->closeLesson(entry, Qupil::Clock::now());
    // The closing of the lesson itself, not a correction or choice that refers to the same lesson
    const QVariantList made = rows(u"SELECT id FROM lesson_close WHERE deleted = 0 AND entry_id = ? AND student_id = ? AND kind = 0 "
                                   u"ORDER BY closed_at, id LIMIT 1"_s,
                                   { entry, studentId });
    return made.isEmpty() ? QString() : made.first().toMap().value(u"id"_s).toString();
}

QVariantList DataService::practiceLessons(const QString &membershipId) const
{
    const QString card = m_practice->cardOf(membershipId);
    if (card.isEmpty())
        return {};
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    QVariantList out;
    const QVariantList list = m_practice->closings(student, card);
    for (auto it = list.crbegin(); it != list.crend(); ++it) {   // newest first
        const QVariantMap c = it->toMap();
        if (c.value(u"entry_id"_s).toString().isEmpty())
            continue;   // no lesson (joining two cards, or a correction of that): not in the history
        QVariantList tasks;
        for (const QVariant &v : c.value(u"internal_state"_s).toMap().value(u"tasks"_s).toList()) {
            QVariantMap t = v.toMap();
            QVariantList points;
            for (const QVariant &pv : t.value(u"points"_s).toList())
                points << screenPoint(pv.toMap());
            t.insert(u"points"_s, points);
            tasks << t;
        }
        out << QVariantMap { { u"id"_s, c.value(u"id"_s) },
                             { u"student_id"_s, student },
                             { u"membership_id"_s, membershipId },
                             { u"date"_s, m_practice->lesson(c.value(u"entry_id"_s).toString()).value(u"date"_s) },
                             { u"completed_at"_s, c.value(u"closed_at"_s) },
                             { u"tasks"_s, tasks } };
    }
    return out;
}

// ------------------------------------------------------------------ teacher screen, phase 3

QVariantMap DataService::practiceCardInfo(const QString &) const { return {}; }
bool DataService::setPracticeTasksEnabled(const QString &, bool) { return false; }
QVariantList DataService::practiceHistory(const QString &) const { return {}; }
bool DataService::setPracticeTaskState(const QString &, const QString &, const QString &, const QString &) { return false; }
QVariantMap DataService::practiceLesson(const QString &, const QString &) const { return {}; }
QString DataService::savePracticeLesson(const QString &, const QString &, const QString &, const QVariantMap &, const QString &,
                                        bool)
{
    return {};
}
bool DataService::savePracticePreparation(const QString &, const QString &, const QStringList &, const QString &) { return false; }
QString DataService::correctPracticeLesson(const QString &, const QString &, const QStringList &) { return {}; }
QVariantList DataService::practiceConflict(const QString &) const { return {}; }
QString DataService::choosePracticeVersion(const QString &, const QString &, const QString &) { return {}; }
