// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The functions of the test-mode teacher screen (prototype UI) on top of the schema-9 task
// model (Practice, docs/tasks-model.md). They keep the screen's data shape; the model is
// Practice's. Productive databases (schema 8) cannot reach any of it: Practice::available()
// is false there.

#include "DataService.h"

#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

#include "Clock.h"
#include "NoteFormat.h"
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
             // Not published yet: goes out with the next closing (D-05)
             { u"draft"_s, p.value(u"published_in"_s).toString().isEmpty() && !p.value(u"private"_s).toBool() },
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
    const QString round = m_practice->activeRound(student, card);
    for (const QVariant &v : m_practice->tasks(card, student)) {
        QVariantMap t = screenTask(v.toMap());
        // The student's answer of the round that runs (fill bars on the task card), as his app
        // shows it: empty again after a lesson; earlier ones are in the history (OP-12)
        for (const QVariant &a : m_practice->feedback(t.value(u"id"_s).toString(), student))
            if (!round.isEmpty() && a.toMap().value(u"round"_s).toString() == round)
                t.insert(u"feedback"_s, a);
        // B1: "Geschafft" by mistake can be taken back until a closing showed it (review round 2)
        t.insert(u"reopenable"_s, v.toMap().value(u"state"_s).toInt() == Practice::Finished
                                      && m_practice->canReopen(t.value(u"id"_s).toString()));
        out << t;
    }
    return out;
}

QString DataService::savePracticeTask(const QString &studentId, const QString &membershipId, const QString &id,
                                       const QString &title, const QVariantList &points, const QVariantMap &base)
{
    Qupil::Store::Transaction write(m_store);
    if (!m_practice->available() || studentId.isEmpty() || title.trimmed().isEmpty())
        return {};
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (membership.value(u"student_id"_s).toString() != studentId)
        return {};
    // An ended lesson's card is a record (decision 18.12.2026, A)
    if (lessonEnded(membership, today()))
        return {};
    // The card in the batch too: a refused save leaves none behind
    const QString card = m_practice->ensureCard(membershipId);
    bool ok = !card.isEmpty();
    QVariantMap existing;
    if (ok && !id.isEmpty()) {
        // A task deleted elsewhere meanwhile is not brought back (review round 4)
        existing = m_practice->task(id);
        ok = !existing.isEmpty() && existing.value(u"card_id"_s).toString() == card
             && existing.value(u"student_id"_s).toString() == studentId;
    }
    QSet<QString> before;
    for (const QVariant &v : existing.value(u"points"_s).toList())
        before.insert(v.toMap().value(u"id"_s).toString());
    // What the sheet loaded (review round 3): points added elsewhere meanwhile stay, only what
    // the sheet removed goes; a value the sheet did not change keeps what another device set
    QSet<QString> loaded = before;
    if (base.contains(u"pointIds"_s)) {
        loaded.clear();
        for (const QString &pid : base.value(u"pointIds"_s).toStringList())
            loaded.insert(pid);
    }

    QString taskId = id;
    if (ok && taskId.isEmpty()) {
        taskId = m_practice->addTask(card, studentId, title);
        ok = !taskId.isEmpty();
    } else if (ok) {
        const bool changed = base.contains(u"title"_s) ? title.trimmed() != base.value(u"title"_s).toString().trimmed()
                                                       : existing.value(u"title"_s).toString() != title.trimmed();
        if (changed && existing.value(u"title"_s).toString() != title.trimmed())
            ok = m_practice->setTaskTitle(taskId, title);
    }
    QSet<QString> kept;
    QStringList order;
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
            // Deleted elsewhere meanwhile (a point the sheet loaded): stays deleted; any other
            // point of another task refuses the whole sheet (review round 4)
            const QVariantMap gone = m_store->get(u"task_point"_s, pointId);
            if (loaded.contains(pointId) && gone.value(u"deleted"_s).toInt() != 0 && gone.value(u"task_id"_s).toString() == taskId)
                continue;
            ok = false;
        } else {
            const QVariantMap now = m_practice->point(pointId);
            const bool textChanged = in.contains(u"baseText"_s) ? text != in.value(u"baseText"_s).toString().trimmed()
                                                                : now.value(u"text"_s).toString() != text;
            if (textChanged && now.value(u"text"_s).toString() != text)
                ok = ok && m_practice->setPointText(pointId, text);
            const bool privChanged = in.contains(u"basePriv"_s) ? priv != in.value(u"basePriv"_s).toBool()
                                                                : now.value(u"private"_s).toBool() != priv;
            if (privChanged && now.value(u"private"_s).toBool() != priv)
                ok = ok && m_practice->setPointPrivate(pointId, priv);
        }
        if (!ok)
            break;
        // Ticked today, or untick; a day already set stays; unchanged in the sheet: as it is now
        const bool done = in.value(u"done"_s).toBool();
        const bool wasDone = !m_practice->point(pointId).value(u"done_on"_s).toString().isEmpty();
        const bool doneChanged = !in.contains(u"baseDone"_s) || done != in.value(u"baseDone"_s).toBool();
        if (doneChanged && done && !wasDone)
            ok = m_practice->tickPoint(pointId, today());
        else if (doneChanged && !done && wasDone)
            ok = m_practice->untickPoint(pointId);
        kept.insert(pointId);
        order << pointId;
    }
    for (const QString &pointId : std::as_const(loaded))
        if (ok && before.contains(pointId) && !kept.contains(pointId))
            ok = m_practice->removePoint(pointId);
    // The order only when the sheet changed it (review round 4): the loaded points in the
    // sheet's order against the order it loaded, and new points only after them. Unchanged, the
    // positions as they are now stay – another device may have moved the points
    bool reordered = !base.contains(u"pointIds"_s);
    if (!reordered) {
        QStringList shown;
        bool newSeen = false;
        for (const QString &pid : std::as_const(order)) {
            if (!before.contains(pid)) {
                newSeen = true;
                continue;
            }
            reordered = reordered || newSeen;   // a new point in the sheet before a loaded one
            shown << pid;
        }
        QStringList wasShown;
        for (const QString &pid : base.value(u"pointIds"_s).toStringList())
            if (shown.contains(pid))
                wasShown << pid;
        reordered = reordered || shown != wasShown;
    }
    // The sheet's order first; points added elsewhere keep theirs after them
    if (ok && reordered) {
        for (const QVariant &v : m_practice->task(taskId).value(u"points"_s).toList()) {
            const QString pid = v.toMap().value(u"id"_s).toString();
            if (!kept.contains(pid))
                order << pid;
        }
        for (int position = 0; ok && position < order.size(); ++position)
            if (m_practice->point(order.at(position)).value(u"position"_s).toInt() != position)
                ok = m_store->update(u"task_point"_s, order.at(position), { { u"position"_s, position } });
    }
    return write.end(ok) ? taskId : QString();
}

bool DataService::practiceWritable(const QString &membershipId, QString *card, QString *student) const
{
    // The card of a running lesson (decision 18.12.2026, A: an ended lesson's card is a record)
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    *student = membership.value(u"student_id"_s).toString();
    *card = m_practice->cardOf(membershipId);
    return !card->isEmpty() && !student->isEmpty() && !lessonEnded(membership, today());
}

bool DataService::movePracticeTask(const QString &membershipId, const QString &id, int delta)
{
    Qupil::Store::Transaction write(m_store);
    QString card;
    QString student;
    // Only a task of this lesson's card and student (review round 4: a group card holds others')
    const QVariantMap task = m_practice->task(id);
    return practiceWritable(membershipId, &card, &student) && task.value(u"card_id"_s).toString() == card
           && task.value(u"student_id"_s).toString() == student && write.end(m_practice->moveTask(id, delta));
}

bool DataService::deletePracticeTask(const QString &membershipId, const QString &id)
{
    Qupil::Store::Transaction write(m_store);
    // Only a task of this lesson's card and student (review round 3: it took any id before)
    QString card;
    QString student;
    const QVariantMap task = m_practice->task(id);
    return practiceWritable(membershipId, &card, &student) && task.value(u"card_id"_s).toString() == card
           && task.value(u"student_id"_s).toString() == student && write.end(m_practice->removeTask(id));
}

QString DataService::completePracticeLesson(const QString &studentId, const QString &membershipId, const QString &date,
                                            const QString &entryId)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (!m_practice->available() || !QDate::fromString(date, Qt::ISODate).isValid()
        || membership.value(u"student_id"_s).toString() != studentId)
        return {};
    // No lesson from the end on or before the start (decision 18.12.2026 A, review round 4);
    // a lesson before the end can still be closed
    if (lessonEnded(membership, date) || lessonNotYet(membership, date))
        return {};
    const QString card = m_practice->ensureCard(membershipId);
    if (card.isEmpty())
        return {};
    // Older test API: the lesson it names (I-15), else the day's open lesson, else a new one
    if (!entryId.isEmpty() && !isLessonOf(entryId, card, date))
        return {};
    QString entry = entryId.isEmpty() ? lessonOfDay(card, date) : entryId;
    if (entry.isEmpty())
        entry = m_practice->addLesson(card, date);
    if (entry.isEmpty())
        return {};
    m_practice->closeLesson(entry, Qupil::Clock::now());
    // The closing of the lesson itself, not a correction or choice that refers to the same lesson
    const QVariantList made = rows(u"SELECT id FROM lesson_close WHERE deleted = 0 AND entry_id = ? AND student_id = ? AND kind = 0 "
                                   u"ORDER BY closed_at, id LIMIT 1"_s,
                                   { entry, studentId });
    return write.end(!made.isEmpty()) ? made.first().toMap().value(u"id"_s).toString() : QString();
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

bool DataService::setNoteVisibility(const QString &membershipId, const QString &id, bool onlyForMe)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap note = m_store->get(u"note"_s, id);
    if (!m_practice->available() || note.isEmpty() || note.value(u"deleted"_s).toInt() != 0)
        return false;   // schema 8 has no such field
    // Only a note of the lesson's student, and not in group lessons yet (phase 7: the copies of
    // a note for all must never differ)
    const QVariantMap owner = m_store->get(u"membership"_s, note.value(u"membership_id"_s).toString());
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    if (student.isEmpty() || owner.value(u"student_id"_s).toString() != student
        || m_store->get(u"lesson"_s, owner.value(u"lesson_id"_s).toString()).value(u"kind"_s).toInt() != 1)
        return false;
    // Two copies (a single lesson that ended up with two students): one private, one not would
    // leak; refused until phase 7 sets all copies together (S4, review round 3)
    if (onlyForMe && groupCopies(u"note"_s, id).size() > 1)
        return false;
    if (note.value(u"visibility"_s).toInt() == (onlyForMe ? 1 : 0))
        return true;
    return write.end(m_store->update(u"note"_s, id, { { u"visibility"_s, onlyForMe ? 1 : 0 } }));
}

bool DataService::keepNotePrivate(const QString &membershipId, const QString &id)
{
    Qupil::Store::Transaction write(m_store);
    // The whole-note switch where it is allowed; else all of the text as a range "Nur für mich"
    // (a group lesson, two copies), in every copy. Never a public copy (S4, review round 4)
    const QVariantMap note = m_store->get(u"note"_s, id);
    if (!m_practice->available() || note.isEmpty() || note.value(u"deleted"_s).toInt() != 0)
        return false;
    // Only a note of the lesson's student (another student's note is not touched)
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    if (student.isEmpty()
        || m_store->get(u"membership"_s, note.value(u"membership_id"_s).toString()).value(u"student_id"_s).toString() != student)
        return false;
    // One copy: the switch (or it has it already). Two or more: every copy as a range, also when
    // one has the switch already – the others would stay public (S4, review round 6)
    const QStringList copies = groupCopies(u"note"_s, id);
    if (copies.size() == 1 && (note.value(u"visibility"_s).toInt() == 1 || setNoteVisibility(membershipId, id, true)))
        return write.end(true);
    if (!NoteFormat::privateRanges())
        return false;   // real notes know neither (schema 8)
    // Each copy keeps its own text (copies edited one by one may differ, S1, review round 5)
    bool ok = true;
    for (const QString &copy : copies) {
        const QString own = m_store->get(u"note"_s, copy).value(u"content"_s).toString();
        ok = ok && m_store->update(u"note"_s, copy, { { u"content"_s, NoteFormat::markedPrivate(NoteFormat::normalized(own)) } });
    }
    return write.end(ok);
}

// ------------------------------------------------------------------ the gate (decision 19.12.2026)
//
// The last change wins (Leitlinien §3) – with one exception, here and nowhere else: every save of
// a note or plan from a window passes this gate. It refuses when a row it writes is gone (S1: a
// silent "saved" would lose what was typed), or when one of them got text "Nur für mich" since the
// window loaded it (S4: the old text would make it public). Every copy counts ("für alle"
// writes them all). tools/dev/check-rules.py fails when a writing function of notes or plans
// neither calls it nor stands in its list of the ones that need none.

bool DataService::gateAllows(const QString &entity, const QString &id, bool forAll, const QString &loaded,
                             bool loadedPrivate) const
{
    return gateRefusal(entity, id, forAll, loaded, loadedPrivate).isEmpty();
}

QString DataService::gateRefusal(const QString &entity, const QString &id, bool forAll, const QString &loaded,
                                 bool loadedPrivate) const
{
    if (entity != u"note"_s && entity != u"plan"_s)
        return u"gone"_s;
    // A whole note "Nur für mich" (the switch, schema 9 only) whose text differs from what the
    // window shows: writing it would lose that private text (S1, review round 7, decision
    // 19.12.2026 case 1 A). Real data have no switch: never
    const auto privateWithOtherText = [&](const QVariantMap &r) {
        return entity == u"note"_s && r.value(u"visibility"_s).toInt() == 1
               && NoteFormat::normalized(r.value(u"content"_s).toString()) != NoteFormat::normalized(loaded);
    };
    const QVariantMap row = m_store->get(entity, id);
    if (row.isEmpty() || row.value(u"deleted"_s).toInt() != 0)
        return u"gone"_s;
    if (changedToPrivate(row.value(u"content"_s).toString(), loaded) || (!loadedPrivate && privateWithOtherText(row)))
        return u"private"_s;
    // "Für alle": every other copy (a deleted one is not written, groupCopies leaves it out). One
    // whose text differs from what the window shows and has text "Nur für mich" – a range or the
    // switch, changed elsewhere or edited on its own before – would lose it: refused, the window
    // says to save for this student only (S1/S4, review rounds 6 and 7)
    if (forAll)
        for (const QString &copy : groupCopies(entity, id)) {
            if (copy == id)
                continue;
            const QVariantMap other = m_store->get(entity, copy);
            if (changedToPrivate(other.value(u"content"_s).toString(), loaded) || privateWithOtherText(other))
                return u"copy"_s;
        }
    return {};
}

bool DataService::sourceNowPrivate(const QString &noteId, const QString &loaded) const
{
    // Real data know no privacy (schema 8): never
    if (!NoteFormat::privateRanges())
        return false;
    // Gone: it may have been made private before it was deleted (review round 5)
    const QVariantMap note = m_store->get(u"note"_s, noteId);
    if (note.isEmpty() || note.value(u"deleted"_s).toInt() != 0)
        return true;
    return note.value(u"visibility"_s).toInt() == 1 || changedToPrivate(note.value(u"content"_s).toString(), loaded);
}

bool DataService::changedToPrivate(const QString &current, const QString &loaded) const
{
    // Real data know no ranges (schema 8): never (their behaviour stays as it was)
    if (!NoteFormat::privateRanges())
        return false;
    const QString now = NoteFormat::normalized(current);
    const QString shown = NoteFormat::normalized(loaded);
    if (now == shown)
        return false;
    // Only what the window does not show as private counts (OP-56): each private part of now must
    // have been one of the loaded text – the same words, as often – and not stand in its public
    // text as well. A change of the public part alone does not block. Compared without regard to
    // the spaces: publicText() tidies them, a part keeps them (review round 1 of PR #30)
    QStringList known = NoteFormat::privateParts(shown);
    const QString open = NoteFormat::publicText(shown).simplified();
    const QStringList parts = NoteFormat::privateParts(now);
    return std::any_of(parts.cbegin(), parts.cend(), [&](const QString &part) {
        const QString words = part.simplified();
        return !words.isEmpty() && (!known.removeOne(part) || open.contains(words));
    });
}

namespace {

//! lesson_entry.preparation of a lesson that was prepared and not yet written down or closed
const QString kPrepared = u"prepared"_s;
//! The lesson window's id for another lesson on a day whose lesson is closed (OP-59)
const QString kNewLesson = u"new"_s;

int stateValue(const QString &name)
{
    if (name == u"run"_s)
        return Practice::Active;
    if (name == u"pause"_s)
        return Practice::Paused;
    if (name == u"done"_s)
        return Practice::Finished;
    if (name == u"plan"_s)
        return Practice::Planned;
    return -1;
}

} // namespace

QVariantMap DataService::practiceCardInfo(const QString &membershipId) const
{
    QVariantMap info { { u"available"_s, m_practice->available() }, { u"enabled"_s, true }, { u"managed"_s, false },
                       { u"coupled"_s, false }, { u"since"_s, QString() }, { u"conflict"_s, false },
                       { u"pauseOver"_s, QStringList() }, { u"unclosed"_s, QString() },
                       { u"unclosedId"_s, QString() } };
    if (!m_practice->available())
        return info;
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    if (student.isEmpty())
        return info;
    const bool coupled = linkMayRemain(student);
    info.insert(u"coupled"_s, coupled);
    const QString card = m_practice->cardOf(membershipId);
    info.insert(u"practised"_s, practiceDays(student, card));   // {since, days, text}
    if (card.isEmpty()) {
        info.insert(u"managed"_s, true);   // a new card has "Aufgaben verwenden" on (D-36)
        return info;
    }
    info.insert(u"enabled"_s, m_practice->tasksEnabled(card));
    info.insert(u"managed"_s, m_practice->taskManagementActive(student, card));
    const QString round = m_practice->activeRound(student, card);
    if (!round.isEmpty())
        info.insert(u"since"_s,
                    m_practice->lesson(m_practice->closing(round).value(u"entry_id"_s).toString()).value(u"date"_s).toString());
    info.insert(u"conflict"_s, !m_practice->conflicts(student, card).isEmpty());
    QStringList over;
    const QString day = today();
    for (const QVariant &v : m_practice->tasks(card, student)) {
        const QVariantMap t = v.toMap();
        const QString until = t.value(u"paused_until"_s).toString();
        if (t.value(u"state"_s).toInt() == Practice::Paused && !until.isEmpty() && until <= day)
            over << t.value(u"id"_s).toString();
    }
    info.insert(u"pauseOver"_s, over);
    // A lesson saved in the window but not closed (today or before): a gentle hint, with the
    // lesson's id so that the window opens exactly that lesson (I-15, review round 2)
    for (const QVariant &v : rows(u"SELECT * FROM lesson_entry WHERE deleted = 0 AND card_id = ? AND state = 0 AND date <= ? "
                                  u"ORDER BY date DESC, id"_s,
                                  { card, day })) {
        const QVariantMap e = v.toMap();
        // Only prepared, and the lesson has not begun: nothing was forgotten (OP-61)
        if (onlyPrepared(e) && !lessonBegun(membershipId, e.value(u"date"_s).toString()))
            continue;
        info.insert(u"unclosed"_s, e.value(u"date"_s).toString());
        info.insert(u"unclosedId"_s, e.value(u"id"_s).toString());
        break;
    }
    return info;
}

bool DataService::onlyPrepared(const QVariantMap &entry)
{
    return entry.value(u"preparation"_s).toString() == kPrepared && entry.value(u"note_id"_s).toString().isEmpty()
           && entry.value(u"state"_s).toInt() == 0;
}

bool DataService::lessonBegun(const QString &membershipId, const QString &date) const
{
    if (date != today())
        return date < today();
    // Without a fixed time (irregular): when the day is over
    const QVariantMap lesson = m_store->get(u"lesson"_s, m_store->get(u"membership"_s, membershipOn(membershipId, date))
                                                             .value(u"lesson_id"_s).toString());
    const QTime start = QTime::fromString(lesson.value(u"start_time"_s).toString(), u"hh:mm"_s);
    return lesson.value(u"irregular"_s).toInt() == 0 && start.isValid() && Qupil::Clock::now().time() >= start;
}

bool DataService::setPracticeTasksEnabled(const QString &membershipId, bool on)
{
    Qupil::Store::Transaction write(m_store);
    // Not through an ended lesson: the card may be shared with a running one (round 4)
    if (lessonEnded(m_store->get(u"membership"_s, membershipId), today()))
        return false;
    const QString card = m_practice->ensureCard(membershipId);
    return !card.isEmpty() && write.end(m_practice->setTasksEnabled(card, on));
}

QVariantList DataService::practiceHistory(const QString &membershipId) const
{
    const QString card = m_practice->cardOf(membershipId);
    if (card.isEmpty())
        return {};
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    const QString student = membership.value(u"student_id"_s).toString();
    // An ended lesson is corrected no more (decision 18.12.2026, A)
    const bool ended = lessonEnded(membership, today());
    QVariantList out;
    for (const QVariant &v : m_practice->history(student, card)) {
        QVariantMap e = v.toMap();
        const QString noteId = m_store->get(u"lesson_entry"_s, e.value(u"entry_id"_s).toString()).value(u"note_id"_s).toString();
        const QVariantMap note = noteId.isEmpty() ? QVariantMap() : m_store->get(u"note"_s, noteId);
        if (!note.isEmpty() && note.value(u"deleted"_s).toInt() == 0)
            e.insert(u"note"_s, QVariantMap { { u"id"_s, noteId },
                                              { u"content"_s, note.value(u"content"_s).toString() },
                                              { u"private"_s, note.value(u"visibility"_s).toInt() == 1 } });
        // Only the newest lesson can be corrected (decision 17.12.2026)
        e.insert(u"correctable"_s, out.isEmpty() && !e.value(u"resting"_s).toBool() && !ended && m_practice->canCorrect(student, card));
        out << e;
    }
    // Several lessons on one day are numbered in their order (OP-59); 0: the only one
    QHash<QString, int> onDay;
    for (const QVariant &v : std::as_const(out))
        ++onDay[v.toMap().value(u"date"_s).toString()];
    QHash<QString, int> left = onDay;
    for (QVariant &v : out) {   // newest first
        QVariantMap e = v.toMap();
        const QString date = e.value(u"date"_s).toString();
        const int n = left[date]--;
        e.insert(u"of_day"_s, onDay.value(date) > 1 ? n : 0);
        v = e;
    }
    return out;
}

bool DataService::setPracticeTaskState(const QString &membershipId, const QString &taskId, const QString &state,
                                       const QString &until)
{
    Qupil::Store::Transaction write(m_store);
    const int value = stateValue(state);
    QString card;
    QString student;
    if (value < 0 || !practiceWritable(membershipId, &card, &student))
        return false;
    bool ours = false;
    for (const QVariant &v : m_practice->tasks(card, student))
        ours = ours || v.toMap().value(u"id"_s).toString() == taskId;
    return ours && write.end(m_practice->setTaskState(taskId, value, value == Practice::Paused ? until : QString()));
}

QString DataService::lessonOfDay(const QString &card, const QString &date) const
{
    // The open lesson first: a window opened for "today" never lands in one already closed. Of
    // several closed ones the one closed last (OP-59)
    const QVariantList found = rows(u"SELECT id FROM lesson_entry WHERE deleted = 0 AND card_id = ? AND date = ? AND state <> 2 "
                                    u"ORDER BY state = 1, (SELECT MIN(closed_at) FROM lesson_close WHERE deleted = 0 "
                                    u"AND kind = 0 AND entry_id = lesson_entry.id) DESC, id LIMIT 1"_s,
                                    { card, date });
    return found.isEmpty() ? QString() : found.first().toMap().value(u"id"_s).toString();
}

bool DataService::isLessonOf(const QString &entryId, const QString &card, const QString &date) const
{
    const QVariantMap e = m_store->get(u"lesson_entry"_s, entryId);
    return !e.isEmpty() && e.value(u"deleted"_s).toInt() == 0 && e.value(u"state"_s).toInt() != 2
           && e.value(u"card_id"_s).toString() == card && e.value(u"date"_s).toString() == date;
}

bool DataService::lessonNotYet(const QVariantMap &membership, const QString &date)
{
    const QString started = membership.value(u"start_date"_s).toString();
    return !started.isEmpty() && date < started;
}

bool DataService::lessonEnded(const QVariantMap &membership, const QString &date)
{
    // end_date is the first day without the student (active: end_date > today)
    const QString ended = membership.value(u"end_date"_s).toString();
    return !ended.isEmpty() && ended <= date;
}

QVariantMap DataService::practiceLesson(const QString &membershipId, const QString &date, const QString &entryId) const
{
    QVariantMap out { { u"entry_id"_s, QString() }, { u"state"_s, -1 }, { u"closed"_s, false }, { u"due"_s, QStringList() },
                      { u"note_id"_s, QString() }, { u"plan_id"_s, QString() }, { u"prepared"_s, false } };
    const QString card = m_practice->cardOf(membershipId);
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    if (card.isEmpty() || student.isEmpty())
        return out;
    // The lesson the window was opened for (I-15), else that day's; "new": another one (OP-59)
    const QString id = entryId == kNewLesson ? QString() : entryId.isEmpty() ? lessonOfDay(card, date) : entryId;
    if (id.isEmpty() || !isLessonOf(id, card, date)) {
        if (id.isEmpty())
            out.insert(u"due"_s, m_practice->dueTasks(card, date));
        return out;
    }
    const QVariantMap e = m_store->get(u"lesson_entry"_s, id);
    out.insert(u"entry_id"_s, e.value(u"id"_s));
    out.insert(u"state"_s, e.value(u"state"_s).toInt());
    out.insert(u"due"_s, m_practice->dueTasks(card, date, id));
    out.insert(u"note_id"_s, e.value(u"note_id"_s).toString());
    out.insert(u"plan_id"_s, e.value(u"plan_id"_s).toString());
    out.insert(u"prepared"_s, onlyPrepared(e));
    out.insert(u"closed"_s, !rows(u"SELECT id FROM lesson_close WHERE deleted = 0 AND entry_id = ? AND student_id = ? LIMIT 1"_s,
                                  { e.value(u"id"_s), student })
                                 .isEmpty());
    return out;
}

QString DataService::savePracticeLesson(const QString &studentId, const QString &membershipId, const QString &date,
                                        const QVariantMap &draft, const QString &noteId, bool close, const QString &entryId)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (!m_practice->available() || studentId.isEmpty() || !QDate::fromString(date, Qt::ISODate).isValid()
        || membership.value(u"student_id"_s).toString() != studentId)
        return {};
    // A lesson from the student's last day on gets nothing (a lesson before still keeps its
    // ticks; new tasks Practice::addTask refuses for an ended lesson)
    if (lessonEnded(membership, date) || lessonNotYet(membership, date))
        return {};   // ... and none before the first day (review round 4)
    // The note must be one of this student's notes
    if (!noteId.isEmpty()) {
        const QVariantMap note = m_store->get(u"note"_s, noteId);
        if (note.isEmpty() || note.value(u"deleted"_s).toInt() != 0
            || m_store->get(u"membership"_s, note.value(u"membership_id"_s).toString()).value(u"student_id"_s).toString() != studentId)
            return {};
    }
    // The card too in the batch: a refused save leaves nothing behind
    const QString card = m_practice->ensureCard(membershipId);
    bool ok = !card.isEmpty();
    // "Vorbereiten" changes no state (D-27): no tick, no pause, no "geschafft", no resuming
    const bool prepare = draft.value(u"prepare"_s).toBool();
    // An ended lesson (decision 18.12.2026, A): for a lesson before the end ticks, "geschafft",
    // the note and the closing; nothing new and no other change
    const bool record = lessonEnded(membership, today());
    QSet<QString> ours;
    for (const QVariant &v : m_practice->tasks(card, studentId))
        ours.insert(v.toMap().value(u"id"_s).toString());
    for (const QVariant &tv : draft.value(u"tasks"_s).toList()) {
        if (!ok)
            break;
        const QVariantMap d = tv.toMap();
        QString taskId = d.value(u"id"_s).toString();
        const QString title = d.value(u"title"_s).toString().trimmed();
        if (taskId.isEmpty() || taskId.startsWith(u"new:"_s)) {
            if (title.isEmpty())
                continue;
            if (record) {
                ok = false;
                break;
            }
            taskId = m_practice->addTask(card, studentId, title);
            ok = !taskId.isEmpty();
            if (!ok)
                break;
            ours.insert(taskId);
        } else if (!ours.contains(taskId)) {
            // Deleted elsewhere meanwhile (this card's and student's): stays deleted, the rest of
            // the window is saved; a task of another card or student refuses it all (round 4)
            const QVariantMap gone = m_store->get(u"practice_task"_s, taskId);
            if (gone.value(u"deleted"_s).toInt() != 0 && gone.value(u"card_id"_s).toString() == card
                && gone.value(u"student_id"_s).toString() == studentId)
                continue;
            ok = false;
            break;
        } else {
            // Only a title changed in the window; one renamed elsewhere meanwhile stays (round 3)
            const QString now = m_practice->task(taskId).value(u"title"_s).toString();
            const bool changed = d.contains(u"baseTitle"_s) ? title != d.value(u"baseTitle"_s).toString().trimmed()
                                                            : !title.isEmpty() && now != title;
            if (changed && !title.isEmpty() && now != title)
                ok = !record && m_practice->setTaskTitle(taskId, title);
        }
        for (const QVariant &pv : d.value(u"points"_s).toList()) {
            if (!ok)
                break;
            const QVariantMap p = pv.toMap();
            const QString text = p.value(u"text"_s).toString().trimmed();
            const bool priv = p.value(u"priv"_s).toBool();
            QString pointId = p.value(u"id"_s).toString();
            if (pointId.isEmpty() || pointId.startsWith(u"new:"_s)) {
                if (text.isEmpty())
                    continue;
                if (record) {
                    ok = false;
                    break;
                }
                pointId = m_practice->addPoint(taskId, text, priv);
                ok = !pointId.isEmpty();
            } else {
                const QVariantMap now = m_practice->point(pointId);
                if (now.value(u"task_id"_s).toString() != taskId) {
                    // Deleted elsewhere meanwhile: stays deleted (review round 4)
                    const QVariantMap gone = m_store->get(u"task_point"_s, pointId);
                    if (gone.value(u"deleted"_s).toInt() != 0 && gone.value(u"task_id"_s).toString() == taskId)
                        continue;
                    ok = false;   // a point of another task
                    break;
                }
                const bool textChanged = p.contains(u"baseText"_s) ? text != p.value(u"baseText"_s).toString().trimmed()
                                                                   : !text.isEmpty() && now.value(u"text"_s).toString() != text;
                if (textChanged && !text.isEmpty() && now.value(u"text"_s).toString() != text)
                    ok = !record && m_practice->setPointText(pointId, text);
                const bool privChanged = p.contains(u"basePriv"_s) ? priv != p.value(u"basePriv"_s).toBool()
                                                                   : now.value(u"private"_s).toBool() != priv;
                if (ok && privChanged && now.value(u"private"_s).toBool() != priv)
                    ok = !record && m_practice->setPointPrivate(pointId, priv);
            }
            if (!ok)
                break;
            if (prepare)
                continue;
            // A tick of this window; one set or taken back elsewhere meanwhile stays (round 3)
            const bool done = p.value(u"done"_s).toBool();
            if (p.contains(u"baseDone"_s) && done == p.value(u"baseDone"_s).toBool())
                continue;
            const bool wasDone = !m_practice->point(pointId).value(u"done_on"_s).toString().isEmpty();
            if (done && !wasDone)
                ok = m_practice->tickPoint(pointId, date);
            else if (!done && wasDone)
                ok = m_practice->untickPoint(pointId);
        }
        if (!ok)
            break;
        if (prepare)
            continue;
        // The state decided in the window: finished, paused (until about), running again. A state
        // the window only loaded stays as it is now (another device may have changed it, round 3)
        const int now = m_practice->task(taskId).value(u"state"_s).toInt();
        const QString until = d.value(u"until"_s).toString();
        const bool stateChanged = !d.contains(u"baseState"_s) || d.value(u"state"_s) != d.value(u"baseState"_s)
                                  || until != d.value(u"baseUntil"_s).toString();
        if (d.value(u"ticked"_s).toBool()) {
            if (now != Practice::Finished)
                ok = m_practice->setTaskState(taskId, Practice::Finished);
        } else if (!stateChanged) {
            continue;
        } else if (record && (d.value(u"state"_s).toString() == u"pause"_s
                              || (d.value(u"state"_s).toString() == u"run"_s && now == Practice::Paused))) {
            ok = false;   // an ended lesson: no pause, no resuming
        } else if (d.value(u"state"_s).toString() == u"pause"_s) {
            if (now != Practice::Paused || m_practice->task(taskId).value(u"paused_until"_s).toString() != until)
                ok = m_practice->setTaskState(taskId, Practice::Paused, until);
        } else if (d.value(u"state"_s).toString() == u"run"_s && now == Practice::Paused) {
            ok = m_practice->setTaskState(taskId, Practice::Active);
        }
    }
    // The lesson the window showed (two on one day stay two, I-15), else that day's or a new one;
    // "new": another one on that day (OP-59)
    QString entry;
    if (ok && entryId == kNewLesson) {
    } else if (ok && !entryId.isEmpty()) {
        ok = isLessonOf(entryId, card, date);
        entry = ok ? entryId : QString();
    } else if (ok) {
        entry = lessonOfDay(card, date);
    }
    if (ok && entry.isEmpty()) {
        entry = m_practice->addLesson(card, date, prepare ? kPrepared : QString());
        ok = !entry.isEmpty();
    }
    if (ok && !noteId.isEmpty() && m_store->get(u"lesson_entry"_s, entry).value(u"note_id"_s).toString() != noteId)
        ok = m_store->update(u"lesson_entry"_s, entry, { { u"note_id"_s, noteId } });
    // The marks of the window ("dran", OP-60): what it changed. An ended lesson changes none
    if (ok && !prepare && !record && draft.contains(u"due"_s)) {
        const QStringList base = draft.value(u"baseDue"_s).toStringList();
        const QStringList due = dueOf(draft.value(u"due"_s).toStringList(), card, studentId, ours, &ok);
        ok = ok && m_practice->setDue(entry, due, base);
    }
    // Written down in the lesson window: no longer only prepared
    if (ok && !prepare && !m_store->get(u"lesson_entry"_s, entry).value(u"preparation"_s).toString().isEmpty())
        ok = m_store->update(u"lesson_entry"_s, entry, { { u"preparation"_s, QString() } });
    if (!write.end(ok))
        return {};
    if (close) {
        m_practice->closeLesson(entry, Qupil::Clock::now());   // closing again makes nothing new (I-09)
        if (rows(u"SELECT id FROM lesson_close WHERE deleted = 0 AND entry_id = ? AND student_id = ? LIMIT 1"_s,
                 { entry, studentId }).isEmpty())
            return {};
    }
    return entry;
}

QStringList DataService::dueOf(const QStringList &due, const QString &card, const QString &student, const QSet<QString> &ours,
                               bool *ok) const
{
    // Only tasks of this card are due here; one deleted elsewhere meanwhile (this card's and
    // student's) is left out, the rest is kept (review round 5)
    QStringList kept;
    for (const QString &id : due) {
        const QVariantMap gone = m_store->get(u"practice_task"_s, id);
        if (!ours.contains(id) && gone.value(u"deleted"_s).toInt() != 0 && gone.value(u"card_id"_s).toString() == card
            && gone.value(u"student_id"_s).toString() == student)
            continue;
        *ok = *ok && ours.contains(id);
        kept << id;
    }
    return kept;
}

bool DataService::savePracticePreparation(const QString &membershipId, const QString &date, const QStringList &due,
                                          const QString &planId, const QString &entryId, const QVariant &loadedDue)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    const QString student = membership.value(u"student_id"_s).toString();
    if (!m_practice->available() || student.isEmpty() || !QDate::fromString(date, Qt::ISODate).isValid())
        return false;
    // An ended lesson is prepared no more (decision 18.12.2026, A), whatever its date
    if (lessonEnded(membership, date) || lessonEnded(membership, today()) || lessonNotYet(membership, date))
        return false;
    if (!planOf(planId, student))
        return false;
    // The card in the batch: a refused preparation leaves none behind (review round 3)
    const QString card = m_practice->ensureCard(membershipId);
    bool ok = !card.isEmpty();
    QSet<QString> ours;
    for (const QVariant &v : m_practice->tasks(card, student))
        ours.insert(v.toMap().value(u"id"_s).toString());
    const QStringList kept = dueOf(due, card, student, ours, &ok);
    // The lesson the window showed (I-15), else that day's
    ok = ok && (entryId.isEmpty() || isLessonOf(entryId, card, date));
    QString entry = !ok ? QString() : entryId.isEmpty() ? lessonOfDay(card, date) : entryId;
    // Prepared, not written down: its card shows the chosen tasks (OP-58). Only a lesson made
    // here – one saved in the lesson window is written down, also without a note
    if (ok && entry.isEmpty()) {
        entry = m_practice->addLesson(card, date, kPrepared);
        ok = !entry.isEmpty();
    }
    // One saved for a later day without a note: nothing was held yet, it is a preparation too
    const QVariantMap now = m_store->get(u"lesson_entry"_s, entry);
    if (ok && date > today() && now.value(u"note_id"_s).toString().isEmpty() && now.value(u"state"_s).toInt() == 0
        && now.value(u"preparation"_s).toString().isEmpty())
        ok = m_store->update(u"lesson_entry"_s, entry, { { u"preparation"_s, kPrepared } });
    // Without what the window loaded: the list as a whole
    ok = ok && m_practice->setDue(entry, kept, loadedDue.isValid() ? loadedDue.toStringList() : m_practice->dueTasks(card, date, entry));
    if (ok && m_store->get(u"lesson_entry"_s, entry).value(u"plan_id"_s).toString() != planId)
        ok = m_store->update(u"lesson_entry"_s, entry, { { u"plan_id"_s, planId } });
    return write.end(ok);
}

QVariantList DataService::practicePreparations(const QString &membershipId) const
{
    const QVariantList written = plans(membershipId);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    const QString student = membership.value(u"student_id"_s).toString();
    const QString card = m_practice->cardOf(membershipId);
    // No card yet (it comes with the first task or lesson): "Aufgaben verwenden" is on there
    // (D-36, as in practiceCardInfo), so its plans offer the same
    if (!m_practice->available() || student.isEmpty() || lessonEnded(membership, today())
        || (!card.isEmpty() && !m_practice->taskManagementActive(student, card)))
        return written;
    // The chosen tasks with what is still open, for the teacher only (private points too)
    const auto chosen = [&](const QString &date, const QString &entry) {
        QVariantList out;
        for (const QString &id : m_practice->dueTasks(card, date, entry)) {
            const QVariantMap t = m_practice->task(id);
            if (t.value(u"state"_s).toInt() != Practice::Active)
                continue;   // paused: not for this lesson
            QStringList points;
            for (const QVariant &pv : t.value(u"points"_s).toList())
                if (pv.toMap().value(u"done_on"_s).toString().isEmpty())
                    points << pv.toMap().value(u"text"_s).toString();
            // In the shape of blocks(): the card shows tasks and written blocks with the same rows
            QStringList lines;
            for (const QString &p : std::as_const(points))
                lines << u"– "_s + NoteFormat::fromPlainText(p);
            const QString title = t.value(u"title"_s).toString();
            out << QVariantMap { { u"id"_s, id }, { u"title"_s, NoteFormat::fromPlainText(title) }, { u"heading"_s, title },
                                 { u"body"_s, lines.join(u'\n') }, { u"more"_s, int(lines.size()) }, { u"points"_s, points } };
        }
        return out;
    };
    QVariantList out;
    QSet<QString> days;
    for (const QVariant &v : written) {
        QVariantMap p = v.toMap();
        const QString date = p.value(u"date"_s).toString();
        days.insert(date);
        const QVariantMap lesson = practiceLesson(membershipId, date);
        const QString entry = lesson.value(u"entry_id"_s).toString();
        const bool closed = lesson.value(u"closed"_s).toBool();
        p.insert(u"entry"_s, entry);
        p.insert(u"tasks"_s, closed ? QVariantList() : chosen(date, entry));
        // Closed without it (question 2 A, 22.12.2026): to the next lesson
        p.insert(u"next"_s, closed ? u"postpone"_s : date <= today() ? u"lesson"_s : QString());
        out << p;
    }
    // Chosen tasks and nothing written: a card of its own
    for (const QVariant &v : rows(u"SELECT * FROM lesson_entry WHERE deleted = 0 AND card_id = ? AND state = 0 AND preparation = ? "
                                  u"ORDER BY date, id"_s,
                                  { card.isEmpty() ? u"-"_s : card, kPrepared })) {
        const QVariantMap e = v.toMap();
        const QString date = e.value(u"date"_s).toString();
        const QVariantList tasks = days.contains(date) || !onlyPrepared(e) ? QVariantList() : chosen(date, e.value(u"id"_s).toString());
        if (tasks.isEmpty())
            continue;
        days.insert(date);
        out << QVariantMap { { u"id"_s, QString() }, { u"entry"_s, e.value(u"id"_s) }, { u"date"_s, date }, { u"shared"_s, 1 },
                             { u"content"_s, QString() }, { u"blocks"_s, QVariantList() }, { u"points"_s, QStringList() },
                             { u"when"_s, lessonWhen(membershipOn(membershipId, date), date) }, { u"tasks"_s, tasks },
                             { u"next"_s, date <= today() ? u"lesson"_s : QString() } };
    }
    std::stable_sort(out.begin(), out.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(u"date"_s).toString() < b.toMap().value(u"date"_s).toString();
    });
    return out;
}

QString DataService::preparedLesson(const QString &card, const QString &date) const
{
    const QString id = lessonOfDay(card, date);
    return !id.isEmpty() && onlyPrepared(m_store->get(u"lesson_entry"_s, id)) ? id : QString();
}

bool DataService::planOf(const QString &planId, const QString &student) const
{
    return !student.isEmpty()
           && (planId.isEmpty()
               || m_store->get(u"membership"_s, m_store->get(u"plan"_s, planId).value(u"membership_id"_s).toString())
                          .value(u"student_id"_s).toString() == student);
}

QString DataService::postponePreparation(const QString &membershipId, const QString &date, const QString &planId)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    const QString card = m_practice->cardOf(membershipId);
    // Not through an ended lesson, nor beyond the last day; the student's own plan only
    if (lessonEnded(membership, today()) || !planOf(planId, membership.value(u"student_id"_s).toString())
        || lessonEnded(membership, nextLessonDate(membershipId, date)))
        return {};
    const QString target = planId.isEmpty() ? nextLessonDate(membershipId, date)
                                            : postponePlan(planId, groupCopies(u"plan"_s, planId).size() > 1);
    bool ok = !target.isEmpty();
    // A lesson only prepared goes along; one written down or closed stays where it was. A lesson
    // on the new day has the marks already (they stand until taken back)
    const QString entry = ok ? preparedLesson(card, date) : QString();
    if (!entry.isEmpty()) {
        const QString there = lessonOfDay(card, target);
        ok = there.isEmpty() ? m_practice->moveLesson(entry, target)
                             : m_practice->handMarks(entry, there) && m_practice->cancelLesson(entry);
    }
    return write.end(ok) ? target : QString();
}

bool DataService::discardPreparation(const QString &membershipId, const QString &date, const QString &planId)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    const QString card = m_practice->cardOf(membershipId);
    if (!planOf(planId, membership.value(u"student_id"_s).toString()))
        return false;
    if (lessonEnded(membership, today()))   // the card is a record; a text left over can go
        return !planId.isEmpty() && write.end(deletePlan(planId, groupCopies(u"plan"_s, planId).size() > 1));
    bool ok = (planId.isEmpty() || deletePlan(planId, groupCopies(u"plan"_s, planId).size() > 1));
    const QString entry = ok ? preparedLesson(card, date) : QString();
    if (!entry.isEmpty()) {   // with the marks the card shows: they would stand in the next lesson
        QStringList shown;
        for (const QString &id : m_practice->dueTasks(card, date, entry))
            if (m_practice->task(id).value(u"state"_s).toInt() == Practice::Active)
                shown << id;
        ok = m_practice->setDue(entry, {}, shown, true) && m_practice->cancelLesson(entry);
    }
    return write.end(ok);
}

bool DataService::discardClearsMarks(const QString &membershipId, const QString &date) const
{
    return !lessonEnded(m_store->get(u"membership"_s, membershipId), today())
           && !preparedLesson(m_practice->cardOf(membershipId), date).isEmpty();
}

QString DataService::joinedNote(const QString &text, const QString &more) const
{
    // The note stays as it was written. Only plain lines before a block get empty lines between
    // them: the first would become a heading and fold the others away
    const QString own = NoteFormat::normalized(text);
    const QList<NoteFormat::Block> added = NoteFormat::blocks(more);
    const bool addsBlocks = NoteFormat::hasBlocks(added);
    const bool hasGaps = own.contains(u"\n\n"_s) || NoteFormat::hasBlocks(NoteFormat::blocks(own));
    if (own.trimmed().isEmpty() || (addsBlocks && !hasGaps))
        return NoteFormat::joined(own, more);
    const QString gap = hasGaps || addsBlocks ? u"\n\n"_s : u"\n"_s;
    QStringList parts { own };
    for (const NoteFormat::Block &b : added)
        parts << b.text();
    return parts.join(gap);
}

bool DataService::planIntoNote(const QString &planId, const QString &noteId, const QString &content, const QString &rest,
                               const QString &loadedPlan, const QString &loadedNote, bool loadedPrivate)
{
    Qupil::Store::Transaction write(m_store);   // the gate and the write in one
    // The gate for both rows before anything is written (S1/S4): the note and the plan as loaded
    if (!gateAllows(u"plan"_s, planId, false, loadedPlan, false))
        return false;
    if (!gateAllows(u"note"_s, noteId, false, loadedNote, loadedPrivate))
        return false;
    const QVariantMap note = m_store->get(u"note"_s, noteId);
    const auto studentOf = [&](const QVariantMap &row) {
        return m_store->get(u"membership"_s, row.value(u"membership_id"_s).toString()).value(u"student_id"_s).toString();
    };
    if (studentOf(note).isEmpty() || studentOf(note) != studentOf(m_store->get(u"plan"_s, planId)))
        return false;
    return write.end(updateNote(noteId, note.value(u"date"_s).toString(), content, false, loadedNote, loadedPrivate)
                     && finishPlan(planId, rest, false, loadedPlan));
}

QString DataService::correctPracticeLesson(const QString &studentId, const QString &membershipId, const QStringList &additions)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (studentId.isEmpty() || membership.value(u"student_id"_s).toString() != studentId || lessonEnded(membership, today()))
        return {};
    const QString card = m_practice->cardOf(membershipId);
    const QString made = card.isEmpty() ? QString() : m_practice->correct(studentId, card, Qupil::Clock::now(), additions);
    return write.end(!made.isEmpty()) ? made : QString();
}

QVariantList DataService::practiceCorrectionCandidates(const QString &membershipId) const
{
    QString card;
    QString student;
    if (!practiceWritable(membershipId, &card, &student) || m_practice->closings(student, card).isEmpty())
        return {};
    const QVariantList given = m_practice->currentState(student, card).value(u"tasks"_s).toList();
    QVariantList out;
    for (const QVariant &v : m_practice->tasks(card, student)) {
        const QVariantMap t = v.toMap();
        if (t.value(u"private"_s).toBool() || t.value(u"state"_s).toInt() == Practice::Planned)
            continue;
        QVariantMap was;
        for (const QVariant &g : given)
            if (g.toMap().value(u"id"_s) == t.value(u"id"_s))
                was = g.toMap();
        // A task not given yet comes with its points: choosing a point chooses the task too
        if (was.isEmpty())
            out << QVariantMap { { u"id"_s, t.value(u"id"_s) }, { u"kind"_s, u"task"_s }, { u"title"_s, t.value(u"title"_s) },
                                 { u"text"_s, t.value(u"title"_s) }, { u"task_id"_s, t.value(u"id"_s) }, { u"new_task"_s, true } };
        QSet<QString> givenPoints;
        for (const QVariant &p : was.value(u"points"_s).toList())
            givenPoints.insert(p.toMap().value(u"id"_s).toString());
        for (const QVariant &pv : t.value(u"points"_s).toList()) {
            const QVariantMap p = pv.toMap();
            if (p.value(u"private"_s).toBool() || givenPoints.contains(p.value(u"id"_s).toString()))
                continue;
            out << QVariantMap { { u"id"_s, p.value(u"id"_s) }, { u"kind"_s, u"point"_s }, { u"title"_s, t.value(u"title"_s) },
                                 { u"text"_s, p.value(u"text"_s) }, { u"task_id"_s, t.value(u"id"_s) }, { u"new_task"_s, was.isEmpty() } };
        }
    }
    return out;
}

QVariantList DataService::practiceConflict(const QString &membershipId) const
{
    const QString card = m_practice->cardOf(membershipId);
    const QString student = m_store->get(u"membership"_s, membershipId).value(u"student_id"_s).toString();
    if (card.isEmpty() || student.isEmpty())
        return {};
    QVariantList out;
    for (const QVariant &c : m_practice->conflicts(student, card))
        for (const QString &id : c.toMap().value(u"closings"_s).toStringList()) {
            const QVariantMap closing = m_practice->closing(id);
            out << QVariantMap { { u"id"_s, id },
                                 { u"closed_at"_s, closing.value(u"closed_at"_s) },
                                 { u"date"_s, m_practice->lesson(closing.value(u"entry_id"_s).toString()).value(u"date"_s) },
                                 { u"lines"_s, m_practice->closingLines(id) } };
        }
    return out;
}

QString DataService::choosePracticeVersion(const QString &studentId, const QString &membershipId, const QString &closingId)
{
    Qupil::Store::Transaction write(m_store);
    // Not through an ended lesson (decision 18.12.2026 A, review round 4); a running one sharing
    // the card chooses
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (studentId.isEmpty() || membership.value(u"student_id"_s).toString() != studentId || lessonEnded(membership, today()))
        return {};
    const QString card = m_practice->cardOf(membershipId);
    const QString made = card.isEmpty() ? QString() : m_practice->choose(studentId, card, closingId, Qupil::Clock::now());
    return write.end(!made.isEmpty()) ? made : QString();
}

bool DataService::hasPrivate(const QString &text) const
{
    return NoteFormat::privateRanges() && NoteFormat::hasPrivate(NoteFormat::normalized(text));
}

QString DataService::markedPrivate(const QString &text) const
{
    // Real notes know no ranges (decision A, 18.12.2026): unchanged there
    return NoteFormat::privateRanges() ? NoteFormat::markedPrivate(NoteFormat::normalized(text)) : text;
}
