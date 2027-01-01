// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The practice book's data in the teacher's Qupil: tasks of coupled students and their
// coupling (see docs/student-app.md). Kept apart from DataService.cpp.

#include "DataService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <QDateTime>

#include <algorithm>
#include <optional>

#include "AnswerMerge.h"
#include "Clock.h"
#include "Database.h"
#include "Ids.h"
#include "NoteFormat.h"
#include "Practice.h"
#include "Schema.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace {

QStringList hintList(const QVariant &value)
{
    QStringList lines = value.typeId() == QMetaType::QStringList || value.typeId() == QMetaType::QVariantList
                            ? value.toStringList()
                            : value.toString().split(u'\n');
    QStringList out;
    for (QString &line : lines) {
        line = line.simplified();
        if (!line.isEmpty())
            out << line;
    }
    return out;
}

QVariantMap feedbackMap(const QString &json)
{
    return json.isEmpty() ? QVariantMap() : QJsonDocument::fromJson(json.toUtf8()).object().toVariantMap();
}

} // namespace

namespace {
const QStringList kAllowed { u"allow_feedback"_s, u"allow_questions"_s, u"allow_days"_s };
} // namespace

QVariantList DataService::activeCouplings(const QString &studentId) const
{
    // The one that takes answers first, then the newest: its code is the one to show
    return rows(u"SELECT * FROM coupling WHERE deleted = 0 AND student_id = ? AND ended = '' "
                u"ORDER BY receives <> 0 DESC, created DESC, id DESC"_s, { studentId });
}

namespace {
QJsonObject objectOf(const QVariantMap &row, const QString &field)
{
    return QJsonDocument::fromJson(row.value(field).toString().toUtf8()).object();
}

QJsonArray arrayOf(const QVariantMap &row, const QString &field)
{
    return QJsonDocument::fromJson(row.value(field).toString().toUtf8()).array();
}

//! What a new coupling notes about one that has ended: what the teacher and the student had said there
QJsonObject noteOf(const QVariantMap &coupling)
{
    QJsonObject note;
    QJsonArray off, questions;
    for (const QString &what : kAllowed)
        if (coupling.contains(what) && coupling.value(what).toInt() == 0)
            off.append(what);
    for (const QJsonValue &q : arrayOf(coupling, u"questions"_s))
        questions.append(q.toObject().value(u"id"_s));
    if (!off.isEmpty())
        note.insert(u"off"_s, off);
    if (!questions.isEmpty())
        note.insert(u"questions"_s, questions);
    if (const QJsonObject days = objectOf(coupling, u"practice_days"_s); !days.isEmpty())
        note.insert(u"days"_s, days);
    return note;
}

/*!
    What the device that made the new coupling \a one knew of \a other, one that had ended ({}: it
    noted nothing). What was switched off belongs to a coupling; questions and days are the student's
    and go from one to another (markQuestionsRead, applyAnswers), so known is known, in whichever of
    the ended ones it stood (review round 10).
*/
std::optional<QJsonObject> knownTo(const QVariantMap &one, const QString &other)
{
    const QJsonObject after = objectOf(one, u"written"_s).value(u"after"_s).toObject();
    if (!after.contains(other))
        return {};
    QJsonArray questions;
    QJsonObject days;
    for (const QJsonValue &v : after) {
        const QJsonObject note = v.toObject();
        for (const QJsonValue &id : note.value(u"questions"_s).toArray())
            questions.append(id);
        const QJsonObject said = note.value(u"days"_s).toObject();
        for (auto it = said.constBegin(); it != said.constEnd(); ++it)
            if (Qupil::Booklet::dayCounts(it.value().toObject(), days.value(it.key()).toObject()))
                days.insert(it.key(), it.value());
    }
    return QJsonObject { { u"off"_s, after.value(other).toObject().value(u"off"_s) }, { u"questions"_s, questions }, { u"days"_s, days } };
}

//! What both knew: two new starts, neither of which knew of the other
QJsonObject knownToBoth(const QJsonObject &a, const QJsonObject &b)
{
    QJsonObject both;
    for (const QString &list : { u"off"_s, u"questions"_s }) {
        QJsonArray common;
        const QJsonArray others = b.value(list).toArray();
        for (const QJsonValue &v : a.value(list).toArray())
            if (others.contains(v))
                common.append(v);
        both.insert(list, common);
    }
    QJsonObject days;
    const QJsonObject one = a.value(u"days"_s).toObject(), other = b.value(u"days"_s).toObject();
    for (auto it = one.constBegin(); it != one.constEnd(); ++it)
        if (other.contains(it.key()))   // the older word: the newer one was news to one of them
            days.insert(it.key(), Qupil::Booklet::dayCounts(it.value().toObject(), other.value(it.key()).toObject()) ? other.value(it.key()) : it.value());
    both.insert(u"days"_s, days);
    return both;
}

//! \a coupling with only what came to it after \a note was written ({}: nothing)
QVariantMap sinceThen(QVariantMap coupling, const QJsonObject &note)
{
    bool more = false;
    const QJsonArray off = note.value(u"off"_s).toArray(), asked = note.value(u"questions"_s).toArray();
    for (const QString &what : kAllowed) {
        if (!coupling.contains(what) || coupling.value(what).toInt() != 0)
            continue;
        if (off.contains(what))
            coupling.insert(what, 1);
        else
            more = true;
    }
    QJsonArray questions;
    for (const QJsonValue &q : arrayOf(coupling, u"questions"_s))
        if (!asked.contains(q.toObject().value(u"id"_s)))
            questions.append(q);
    QJsonObject days = objectOf(coupling, u"practice_days"_s);
    for (const QString &day : days.keys())
        if (!Qupil::Booklet::dayCounts(days.value(day).toObject(), note.value(u"days"_s).toObject().value(day).toObject()))
            days.remove(day);
    if (!more && questions.isEmpty() && days.isEmpty())
        return {};
    coupling.insert(u"questions"_s, QString::fromUtf8(QJsonDocument(questions).toJson(QJsonDocument::Compact)));
    if (coupling.contains(u"practice_days"_s))
        coupling.insert(u"practice_days"_s, QString::fromUtf8(QJsonDocument(days).toJson(QJsonDocument::Compact)));
    return coupling;
}
} // namespace

bool DataService::startedAfter(const QVariantMap &coupling, const QVariantMap &other) const
{
    if (other.value(u"ended"_s).toString().isEmpty())
        return false;
    // What the device knew when it coupled (startCoupling). The clocks of two devices cannot say it:
    // before the sync nobody compared them (review round 9)
    if (const QJsonValue after = objectOf(coupling, u"written"_s).value(u"after"_s); after.isObject())
        return after.toObject().contains(other.value(u"id"_s).toString());
    // Coupled by a version that did not note it: the order of what was written is the best there is
    return m_store->writtenAt(u"coupling"_s, coupling.value(u"id"_s).toString(), u"created"_s)
           > m_store->writtenAt(u"coupling"_s, other.value(u"id"_s).toString(), u"ended"_s);
}

QVariantList DataService::couplingsTogether(const QString &studentId) const
{
    QVariantList out = activeCouplings(studentId);
    if (out.isEmpty())
        return out;
    QVariantList ended = rows(u"SELECT * FROM coupling WHERE deleted = 0 AND student_id = ? AND ended <> '' ORDER BY created DESC, id DESC"_s, { studentId });
    // One belongs to another unless one of them was a new start after the other, also through a third
    for (qsizetype i = 0; i < out.size() && !ended.isEmpty(); ++i) {
        const QVariantMap one = out.at(i).toMap();
        for (qsizetype j = 0; j < ended.size();) {
            const QVariantMap other = ended.at(j).toMap();
            if (startedAfter(one, other) || startedAfter(other, one))
                ++j;
            else
                out << ended.takeAt(j);
        }
    }
    // From before the new start. What came to it since, on a device that did not know the new one
    // yet, is not: it counts too (fresh check of round 9). What was known then all that belong together
    // say, not only those still active: the end of one of them changes nothing (review round 11)
    const QVariantList belonging = out;
    for (const QVariant &v : std::as_const(ended)) {
        const QVariantMap other = v.toMap();
        std::optional<QJsonObject> known;
        for (const QVariant &one : belonging)
            if (const auto note = knownTo(one.toMap(), other.value(u"id"_s).toString()))
                known = known ? knownToBoth(*known, *note) : *note;
        if (!known)
            continue;
        if (const QVariantMap more = sinceThen(other, *known); !more.isEmpty())
            out << more;
    }
    return out;
}

QVariantMap DataService::coupling(const QString &studentId) const
{
    // Coupled on two devices of the teacher before they knew of each other, a student has two.
    // What is the student's and not the folder's is put together here, for everyone who asks:
    // what one of them forbids is forbidden (the other one may only not know of it), and of each
    // practice day the newest word counts (review round 7). Also of one that has ended since: it can
    // end on a device that does not know the other one, or not the newest of it (review round 8)
    const QVariantList all = couplingsTogether(studentId);
    if (all.isEmpty())
        return {};
    QVariantMap c = all.first().toMap();
    if (all.size() == 1)
        return c;
    QJsonObject days;
    for (const QVariant &v : all) {
        const QVariantMap one = v.toMap();
        for (const QString &what : kAllowed)
            if (c.contains(what) && one.value(what).toInt() == 0)
                c.insert(what, 0);
        const QJsonObject said = QJsonDocument::fromJson(one.value(u"practice_days"_s).toString().toUtf8()).object();
        for (auto it = said.constBegin(); it != said.constEnd(); ++it)
            if (Qupil::Booklet::dayCounts(it.value().toObject(), days.value(it.key()).toObject()))
                days.insert(it.key(), it.value());
    }
    if (c.contains(u"practice_days"_s) && !days.isEmpty())
        c.insert(u"practice_days"_s, QString::fromUtf8(QJsonDocument(days).toJson(QJsonDocument::Compact)));
    return c;
}

bool DataService::isCoupled(const QString &studentId) const
{
    return !activeCouplings(studentId).isEmpty();
}

bool DataService::allowInBooklet(const QString &studentId, const QString &what, bool allowed)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantList all = couplingsTogether(studentId);
    if (all.isEmpty() || !kAllowed.contains(what))
        return false;
    bool ok = true;
    for (const QVariant &v : all)
        ok = m_store->update(u"coupling"_s, v.toMap().value(u"id"_s).toString(), { { what, allowed ? 1 : 0 } }) && ok;
    return write.end(ok);
}

QString DataService::startCoupling(const QString &studentId, QVariantMap fields)
{
    Qupil::Store::Transaction write(m_store);
    // The network was asked before this: a student deleted meanwhile gets no coupling
    const QVariantMap student = m_store->get(u"student"_s, studentId);
    if (student.isEmpty() || student.value(u"deleted"_s).toInt() != 0)
        return {};
    // Which couplings of the student had ended, as far as this device knows: after those it is a new
    // start. One it does not know of, or not the end of, counts together with it (couplingsTogether)
    QJsonObject after;
    for (const QVariant &v : rows(u"SELECT * FROM coupling WHERE deleted = 0 AND student_id = ? AND ended <> '' ORDER BY id"_s, { studentId }))
        after.insert(v.toMap().value(u"id"_s).toString(), noteOf(v.toMap()));
    fields.insert(u"written"_s, QString::fromUtf8(QJsonDocument(QJsonObject { { u"after"_s, after } }).toJson(QJsonDocument::Compact)));
    fields.insert(u"student_id"_s, studentId);
    const QString made = create(u"coupling"_s, fields);
    return write.end(!made.isEmpty()) ? made : QString();
}

bool DataService::endCouplings(const QString &studentId, const QStringList &ids, bool confirmed)
{
    Qupil::Store::Transaction write(m_store);
    // Nothing is handed on: what stays asks for it (couplingsTogether)
    bool ok = true;
    for (const QString &id : ids) {
        const QVariantMap c = m_store->get(u"coupling"_s, id);
        if (c.value(u"student_id"_s).toString() != studentId)
            continue;
        QVariantMap fields;
        if (c.value(u"ended"_s).toString().isEmpty())
            fields.insert(u"ended"_s, Qupil::Clock::today().toString(Qt::ISODate));
        if (confirmed)
            fields.insert(u"share_id"_s, QString());
        if (!fields.isEmpty())
            ok = m_store->update(u"coupling"_s, id, fields) && ok;
    }
    return write.end(ok);
}

QVariantList DataService::openLinks(const QString &studentId) const
{
    // The share id is cleared only once the share is confirmed gone (BookletService::endCoupling)
    return rows(u"SELECT * FROM coupling WHERE deleted = 0 AND student_id = ? AND (ended = '' OR share_id <> '') "
                u"ORDER BY created DESC, id DESC"_s, { studentId });
}

bool DataService::linkMayRemain(const QString &studentId) const
{
    return !openLinks(studentId).isEmpty();
}

QVariantList DataService::couplings() const
{
    return rows(u"SELECT * FROM coupling WHERE deleted = 0 AND ended = '' ORDER BY created, id"_s);
}

QVariantList DataService::studentTasks(const QString &studentId) const
{
    QVariantList out;
    QSet<QString> seen;
    for (const QVariant &m : rows(u"SELECT id FROM membership WHERE deleted = 0 AND student_id = ?"_s, { studentId }))
        for (const QVariant &v : tasks(m.toMap().value(u"id"_s).toString()))
            if (!seen.contains(v.toMap().value(u"id"_s).toString())) {
                seen.insert(v.toMap().value(u"id"_s).toString());
                out << v;
            }
    return out;
}

QVariantList DataService::tasks(const QString &membershipId) const
{
    const QStringList all = together(membershipId);
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT * FROM task WHERE deleted = 0 AND membership_id IN (%1) "
                                  u"ORDER BY date DESC, position, id"_s.arg(placeholders(all.size())),
                                  QVariantList(all.cbegin(), all.cend()))) {
        QVariantMap t = v.toMap();
        t.insert(u"hints"_s, hintList(t.value(u"hints"_s)));
        t.insert(u"feedback"_s, feedbackMap(t.value(u"feedback"_s).toString()));
        if (t.value(u"since"_s).toString().isEmpty())
            t.insert(u"since"_s, t.value(u"date"_s));
        t.insert(u"shared"_s, int(groupCopies(u"task"_s, t.value(u"id"_s).toString()).size()));
        out << t;
    }
    return out;
}

QVariantList DataService::tasksOn(const QString &membershipId, const QString &date) const
{
    QVariantList out;
    for (const QVariant &v : tasks(membershipId))
        if (v.toMap().value(u"date"_s).toString() == date)
            out << v;
    return out;
}

QVariantList DataService::openTasksBefore(const QString &membershipId, const QString &date) const
{
    QVariantList out;
    for (const QVariant &v : tasks(membershipId)) {
        const QVariantMap t = v.toMap();
        if (t.value(u"date"_s).toString() < date && t.value(u"closed"_s).toString().isEmpty())
            out << v;
    }
    // Oldest first, those of one lesson in their order
    std::stable_sort(out.begin(), out.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(u"date"_s).toString() < b.toMap().value(u"date"_s).toString();
    });
    return out;
}

bool DataService::saveTasks(const QString &membershipId, const QString &date, const QVariantList &list, bool forAll,
                            const QVariantList &loaded)
{
    Qupil::Store::Transaction write(m_store);
    const QString own = forAll ? membershipId : membershipOn(membershipId, date);
    const QStringList targets = forAll ? activeMembershipsOfSameLesson(membershipId) : QStringList { own };
    const QString today = Qupil::Clock::today().toString(Qt::ISODate);

    // As the editor showed them: only what its user changed is written, and only what it showed is
    // deleted – a task that came from another device meanwhile stays (OP-110)
    QHash<QString, QVariantMap> shown;
    for (const QVariant &v : loaded)
        shown.insert(v.toMap().value(u"id"_s).toString(), v.toMap());
    const auto written = [](const QString &title, const QStringList &hints, int kind) {
        return QVariantMap { { u"title"_s, title.isEmpty() ? hints.value(0) : title },
                             { u"hints"_s, (title.isEmpty() ? hints.mid(1) : hints).join(u'\n') }, { u"kind"_s, kind == 1 ? 1 : 0 } };
    };

    // The order is a change only when it was changed: a task moved, or a new one put before others.
    // Else the numbers stay, another device may have ordered them anew; a new one comes last
    QStringList before, after;
    bool ordered = loaded.isEmpty();
    bool newOne = false;
    for (const QVariant &v : list) {
        const QVariantMap in = v.toMap();
        if (in.value(u"stays"_s).toBool() || (in.value(u"title"_s).toString().simplified().isEmpty() && hintList(in.value(u"hints"_s)).isEmpty()))
            continue;
        const QString id = in.value(u"id"_s).toString();
        if (!shown.contains(id))
            newOne = true;
        else if (newOne || shown.value(id).value(u"date"_s).toString() < date)
            ordered = true;   // one of an earlier lesson moves on to this one
        else
            after << id;
    }
    for (const QVariant &v : loaded)
        if (const QString id = v.toMap().value(u"id"_s).toString(); after.contains(id))
            before << id;
    ordered = ordered || before != after;

    bool ok = true;
    QSet<QString> kept;
    int position = ordered ? 0 : 1 + scalar(u"SELECT MAX(position) FROM task WHERE deleted = 0 AND date = ? AND membership_id IN (%1)"_s
                                                .arg(placeholders(targets.size())),
                                            QVariantList { date } + QVariantList(targets.cbegin(), targets.cend())).toInt();
    for (const QVariant &v : list) {
        const QVariantMap in = v.toMap();
        const QString title = in.value(u"title"_s).toString().simplified();
        const QStringList hints = hintList(in.value(u"hints"_s));
        // Of an earlier lesson and done: closed where it was, with what was changed in it, it does not come along
        const bool stays = in.value(u"stays"_s).toBool();
        if (title.isEmpty() && hints.isEmpty()) {
            ok = ok && (!stays || closeTask(in.value(u"id"_s).toString(), true));
            continue;
        }
        QVariantMap fields = written(title, hints, in.value(u"kind"_s).toInt());
        if (!stays && (ordered || !shown.contains(in.value(u"id"_s).toString())))
            fields.insert(u"position"_s, position++);
        if (in.contains(u"closed"_s))
            fields.insert(u"closed"_s, in.value(u"closed"_s).toBool() ? today : QString());
        const QString id = in.value(u"id"_s).toString();
        bool typed = true;   // new, or its text or kind was changed in the editor
        QVariantMap changed = fields;
        if (shown.contains(id)) {
            const QVariantMap was = shown.value(id);
            QVariantMap before = written(was.value(u"title"_s).toString().simplified(), hintList(was.value(u"hints"_s)), was.value(u"kind"_s).toInt());
            typed = !changedFields(before, { { u"title"_s, fields.value(u"title"_s) }, { u"hints"_s, fields.value(u"hints"_s) }, { u"kind"_s, fields.value(u"kind"_s) } }).isEmpty();
            changed = changedFields(before, fields);
            if (in.contains(u"closed"_s) && in.value(u"closed"_s).toBool() == !was.value(u"closed"_s).toString().isEmpty())
                changed.remove(u"closed"_s);
        }
        const QVariantMap existing = id.isEmpty() ? QVariantMap() : m_store->get(u"task"_s, id);
        const bool there = !existing.isEmpty() && existing.value(u"deleted"_s).toInt() == 0;
        QStringList copies = existing.isEmpty() ? QStringList() : forAll ? groupCopies(u"task"_s, id) : QStringList { id };
        if (!there)
            copies.removeAll(id);
        // Deleted elsewhere meanwhile, for this one of the group alone: the window still has the task, so the
        // others keep theirs. What was typed is not lost: they get it, and here it becomes a new task
        const bool anew = !there && (id.isEmpty() || (typed && shown.contains(id)));
        if (!there && !anew) {
            for (const QString &copy : std::as_const(copies))
                kept.insert(copy);
            continue;
        }
        if (!copies.isEmpty()) {
            for (const QString &copy : std::as_const(copies)) {
                QVariantMap f = changed;
                const QVariantMap c = m_store->get(u"task"_s, copy);
                // An open task of an earlier lesson moves on to this one
                if (stays && copy != id)
                    f.remove(u"closed"_s);   // the others are still at it
                // (also closed by another of the group, or this one on another device while the window was open: it
                // stays in the lesson it was closed in)
                const bool closedThere = !c.value(u"closed"_s).toString().isEmpty()
                                         && (copy != id || (shown.contains(id) && shown.value(id).value(u"closed"_s).toString().isEmpty()));
                const bool moves = !stays && !closedThere && c.value(u"date"_s).toString() < date;
                if (!moves && c.value(u"date"_s).toString() != date)
                    f.remove(u"position"_s);   // its place is that of its own lesson
                if (moves) {
                    f.insert(u"date"_s, date);
                    if (c.value(u"since"_s).toString().isEmpty())
                        f.insert(u"since"_s, c.value(u"date"_s));
                    const QString m = membershipOn(c.value(u"membership_id"_s).toString(), date);
                    if (m != c.value(u"membership_id"_s).toString())
                        f.insert(u"membership_id"_s, m);
                }
                // Closed in an earlier lesson's copy: keep the day it was closed
                if (f.value(u"closed"_s).toString() == today && !c.value(u"closed"_s).toString().isEmpty())
                    f.insert(u"closed"_s, c.value(u"closed"_s));
                ok = ok && m_store->update(u"task"_s, copy, f);
                kept.insert(copy);
            }
        }
        if (!anew)
            continue;
        // Others of the group have it: only here it is missing, and it belongs to theirs
        const QStringList without = copies.isEmpty() ? targets : QStringList { own };
        const QString key = !copies.isEmpty() ? existing.value(u"group_key"_s).toString() : targets.size() > 1 ? Qupil::newId() : QString();
        if (!fields.contains(u"position"_s))
            fields.insert(u"position"_s, position++);
        for (const QString &m : without) {
            QVariantMap f = fields;
            f.insert(u"membership_id"_s, m);
            f.insert(u"group_key"_s, key);
            f.insert(u"date"_s, date);
            const QString created = m_store->create(u"task"_s, f);
            ok = ok && !created.isEmpty();
            kept.insert(created);
        }
    }
    // Tasks of this lesson that the editor showed as its own and no longer has. (One of an earlier lesson that
    // is missing was done, or not taken along: that never means "delete", also when it is here by now)
    for (auto it = shown.cbegin(); it != shown.cend(); ++it) {
        if (it->value(u"date"_s).toString() != date)
            continue;
        for (const QString &copy : forAll ? groupCopies(u"task"_s, it.key()) : QStringList { it.key() }) {
            const QVariantMap t = m_store->get(u"task"_s, copy);
            if (!kept.contains(copy) && !t.isEmpty() && t.value(u"deleted"_s).toInt() == 0 && t.value(u"date"_s).toString() == date)
                ok = ok && m_store->remove(u"task"_s, copy);
        }
    }
    return write.end(ok);
}

bool DataService::closeTask(const QString &id, bool closed)
{
    return m_store->update(u"task"_s, id, { { u"closed"_s, closed ? Qupil::Clock::today().toString(Qt::ISODate) : QString() } });
}

bool DataService::deleteTask(const QString &id, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    for (const QString &copy : forAll ? groupCopies(u"task"_s, id) : QStringList { id })
        ok = ok && m_store->remove(u"task"_s, copy);
    return write.end(ok);
}

QJsonArray DataService::storedQuestions(const QString &studentId, bool ofEndedToo) const
{
    QList<QJsonObject> all;
    const auto take = [&all](const QVariantList &couplings, bool more) {
        for (const QVariant &v : couplings)
            for (const QJsonValue &q : arrayOf(v.toMap(), u"questions"_s)) {
                const QJsonObject one = q.toObject();
                const auto known = std::find_if(all.begin(), all.end(), [&one](const QJsonObject &o) { return o.value(u"id"_s) == one.value(u"id"_s); });
                if (known != all.end()) {
                    if (one.value(u"read"_s).toBool())
                        known->insert(u"read"_s, true);
                } else if (more) {
                    all << one;
                }
            }
    };
    take(couplingsTogether(studentId), true);
    // All of them say what was read; the questions from before the student was coupled anew only when
    // asked for
    take(rows(u"SELECT * FROM coupling WHERE deleted = 0 AND student_id = ? ORDER BY ended = '' DESC, created DESC, id DESC"_s, { studentId }), ofEndedToo);
    std::stable_sort(all.begin(), all.end(), [](const QJsonObject &a, const QJsonObject &b) { return a.value(u"at"_s).toDouble() < b.value(u"at"_s).toDouble(); });
    QJsonArray out;
    for (const QJsonObject &o : std::as_const(all))
        out.append(o);
    return out;
}

QVariantList DataService::questions(const QString &studentId) const
{
    QVariantList out;
    const QJsonArray stored = storedQuestions(studentId);
    for (const QJsonValue &v : stored) {
        const QJsonObject o = v.toObject();
        if (o.value(u"text"_s).toString().trimmed().isEmpty())
            continue;
        const double at = o.value(u"at"_s).toDouble();
        QVariantMap q { { u"id"_s, o.value(u"id"_s).toString() }, { u"text"_s, o.value(u"text"_s).toString() },
                        { u"at"_s, at }, { u"read"_s, o.value(u"read"_s).toBool() } };
        if (at > 0)
            q.insert(u"date"_s, QDateTime::fromMSecsSinceEpoch(qint64(at)).date().toString(Qt::ISODate));
        out.prepend(q);   // stored oldest first
    }
    return out;
}

QVariantList DataService::openQuestions(const QString &studentId) const
{
    QVariantList out;
    for (const QVariant &v : questions(studentId))
        if (!v.toMap().value(u"read"_s).toBool())
            out.prepend(v);
    return out;
}

bool DataService::markQuestionsRead(const QString &studentId, const QString &questionId)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap c = coupling(studentId);
    if (c.isEmpty())
        return false;
    QJsonArray stored = storedQuestions(studentId);
    bool changed = false;
    for (qsizetype i = 0; i < stored.size(); ++i) {
        QJsonObject o = stored.at(i).toObject();
        if (o.value(u"read"_s).toBool())
            continue;
        if (!questionId.isEmpty() && o.value(u"id"_s).toString() != questionId)
            continue;
        o.insert(u"read"_s, true);
        stored.replace(i, o);
        changed = true;
    }
    if (!changed)
        return true;
    return write.end(m_store->update(u"coupling"_s, c.value(u"id"_s).toString(),
                                     { { u"questions"_s, QString::fromUtf8(QJsonDocument(stored).toJson(QJsonDocument::Compact)) } }));
}

namespace {
QString devicesKey(const QVariantMap &coupling)
{
    return u"booklet_devices_"_s + coupling.value(u"id"_s).toString();
}
QString isoDay(double ms)
{
    return ms > 0 ? QDateTime::fromMSecsSinceEpoch(qint64(ms)).date().toString(Qt::ISODate) : QString();
}
} // namespace

QVariantMap DataService::couplingDevices(const QString &studentId) const
{
    const QVariantMap c = coupling(studentId);
    if (c.isEmpty())
        return {};
    int connected = 0, left = 0;
    double since = 0, leftAt = 0;
    // Coupled on two devices of the teacher before they knew of each other, a student has two
    // couplings, and uses one of them or both: a device that has either booklet is here
    QHash<QString, QJsonObject> devices;
    for (const QVariant &cv : rows(u"SELECT id FROM coupling WHERE deleted = 0 AND student_id = ? AND ended = '' ORDER BY created, id"_s, { studentId }))
        for (const QJsonValue &v : QJsonDocument::fromJson(m_store->database()->meta(devicesKey(cv.toMap())).toUtf8()).array()) {
            const QJsonObject d = v.toObject();
            const QString name = d.value(u"device"_s).toString();
            const auto known = devices.constFind(name);
            const auto gone = [](const QJsonObject &o) { return o.value(u"left"_s).toDouble(); };   // 0: here
            if (known == devices.constEnd() || (gone(*known) > 0 && (gone(d) <= 0 || gone(d) > gone(*known))))
                devices.insert(name, d);
        }
    for (const QJsonObject &d : std::as_const(devices)) {
        if (d.value(u"left"_s).toDouble() > 0) {
            ++left;
            leftAt = std::max(leftAt, d.value(u"left"_s).toDouble());
        } else {
            ++connected;
            const double s = d.value(u"since"_s).toDouble();
            if (s > 0 && (since == 0 || s < since))
                since = s;
        }
    }
    // The last answer: what is here anyway (feedback on tasks, questions)
    double answer = 0;
    for (const QVariant &v : studentTasks(studentId))
        answer = std::max(answer, v.toMap().value(u"feedback"_s).toMap().value(u"at"_s).toDouble());
    for (const QVariant &v : questions(studentId))
        answer = std::max(answer, v.toMap().value(u"at"_s).toDouble());
    if (m_practice->available())   // the task model's answers
        for (const QVariant &v : rows(u"SELECT MAX(at) AS last FROM task_feedback WHERE deleted = 0 AND student_id = ?"_s, { studentId }))
            answer = std::max(answer, v.toMap().value(u"last"_s).toDouble());
    return { { u"connected"_s, connected }, { u"left"_s, left }, { u"since"_s, isoDay(since) },
             { u"leftDate"_s, isoDay(leftAt) }, { u"lastAnswer"_s, isoDay(answer) } };
}

bool DataService::setCouplingDevices(const QString &studentId, const QVariantList &devices, const QStringList &unread,
                                     const QString &couplingId)
{
    const QVariantMap c = couplingId.isEmpty() ? coupling(studentId) : m_store->get(u"coupling"_s, couplingId);
    if (c.isEmpty())
        return false;
    QJsonArray list = QJsonArray::fromVariantList(devices);
    if (!unread.isEmpty())
        for (const QJsonValue &v : QJsonDocument::fromJson(m_store->database()->meta(devicesKey(c)).toUtf8()).array())
            if (unread.contains(v.toObject().value(u"device"_s).toString()))
                list.append(v);
    const QString json = QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact));
    if (m_store->database()->meta(devicesKey(c)) == json)
        return true;
    if (!m_store->database()->setMeta(devicesKey(c), json))
        return false;
    bump();
    return true;
}

bool DataService::applyFeedback(const QString &studentId, const QVariantMap &feedback, const QVariantList &questions,
                                bool *kept)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap c = coupling(studentId);
    if (kept)
        *kept = !c.isEmpty();
    if (c.isEmpty())
        return false;
    bool stored = false;
    // The task model: under the names an old student app got (practiceBookletForOldApps())
    QVariantList named;
    for (auto it = feedback.constBegin(); it != feedback.constEnd(); ++it) {
        if (!it.key().contains(u'~'))
            continue;
        QVariantMap a = Qupil::Booklet::fromOldApp(QJsonObject::fromVariantMap(it.value().toMap())).toVariantMap();
        a.insert(u"name"_s, it.key());
        named << a;
    }
    bool answersKept = true;
    if (!named.isEmpty())
        stored = applyAnswers(studentId, named, {}, &answersKept);
    // Only tasks of this student
    QSet<QString> own;
    for (const QVariant &v : rows(u"SELECT t.id FROM task t JOIN membership m ON m.id = t.membership_id "
                                  u"WHERE t.deleted = 0 AND m.student_id = ?"_s, { studentId }))
        own.insert(v.toMap().value(u"id"_s).toString());
    // Not (or not all) here yet: the task, or the lesson that says whose it is (review round 9)
    const auto notHereYet = [this](const QString &id) {
        const QVariantMap task = m_store->get(u"task"_s, id);
        return task.value(u"deleted"_s).toInt() == 0
               && m_store->get(u"membership"_s, task.value(u"membership_id"_s).toString()).value(u"student_id"_s).toString().isEmpty();
    };
    bool ok = true;
    for (auto it = feedback.constBegin(); it != feedback.constEnd(); ++it) {
        if (!own.contains(it.key())) {
            // Made on another device of the teacher and not here yet: its file has to wait
            if (!it.key().contains(u'~') && notHereYet(it.key()) && mayStillCome(it.value().toMap().value(u"at"_s).toDouble()))
                answersKept = false;
            continue;
        }
        const QVariantMap theirs = it.value().toMap();
        const QVariantMap mine = feedbackMap(m_store->get(u"task"_s, it.key()).value(u"feedback"_s).toString());
        // Never an older one; as new as the stored one it can say more (a part of another device
        // that was read later)
        if (!mine.isEmpty() && (theirs.value(u"at"_s).toDouble() < mine.value(u"at"_s).toDouble()
                                || QJsonObject::fromVariantMap(theirs) == QJsonObject::fromVariantMap(mine)))
            continue;
        ok = ok && m_store->update(u"task"_s, it.key(),
                                   { { u"feedback"_s, QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(theirs))
                                                                             .toJson(QJsonDocument::Compact)) } });
        // How old each part is, noted for the first time, is no news for the teacher
        for (const QString &field : { u"practiced"_s, u"works"_s, u"done"_s, u"at"_s })
            stored = stored || theirs.value(field) != mine.value(field);
    }
    const QJsonArray here = QJsonDocument::fromJson(c.value(u"questions"_s).toString().toUtf8()).array();
    const QJsonArray known = storedQuestions(studentId);
    // Read meanwhile (while the answers were being fetched): stays read
    QSet<QString> read;
    for (const QJsonValue &v : known)
        if (v.toObject().value(u"read"_s).toBool())
            read.insert(v.toObject().value(u"id"_s).toString());
    QJsonArray merged = QJsonArray::fromVariantList(questions);
    for (qsizetype i = 0; i < merged.size(); ++i) {
        QJsonObject o = merged.at(i).toObject();
        if (read.contains(o.value(u"id"_s).toString()) && !o.value(u"read"_s).toBool()) {
            o.insert(u"read"_s, true);
            merged.replace(i, o);
        }
    }
    // The folder was read before what came in meanwhile: nothing goes (Schema::isJoined)
    const auto text = [](const QJsonArray &list) { return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact)); };
    merged = QJsonDocument::fromJson(Qupil::Schema::joined(u"questions"_s, text(here), text(merged)).toUtf8()).array();
    if (merged != here) {
        ok = ok && m_store->update(u"coupling"_s, c.value(u"id"_s).toString(),
                                   { { u"questions"_s, text(merged) } });
        // Moved here from the student's other coupling: no news
        stored = stored || std::any_of(merged.begin(), merged.end(), [&](const QJsonValue &q) {
            return std::none_of(known.begin(), known.end(), [&](const QJsonValue &k) { return k.toObject().value(u"id"_s) == q.toObject().value(u"id"_s); });
        });
    }
    ok = write.end(ok);
    if (kept)
        *kept = ok && answersKept;
    return ok && stored;
}

QVariantMap DataService::couplingOfBooklet(const QString &studentId, const QString &couplingId) const
{
    // What the teacher allows is one thing per student (coupling()). Whether a folder takes uploads at all is the folder's own (round 6)
    QVariantMap c = coupling(studentId);
    if (!c.isEmpty() && !couplingId.isEmpty())
        c.insert(u"receives"_s, m_store->get(u"coupling"_s, couplingId).value(u"receives"_s, 1));
    return c;
}

QJsonObject DataService::bookletContent(const QString &studentId, const QString &couplingId) const
{
    const QVariantMap c = couplingOfBooklet(studentId, couplingId);
    if (c.isEmpty())
        return {};
    if (m_practice->available())
        return practiceBookletForOldApps(studentId, couplingId);
    const QStringList memberships = bookletMemberships(studentId);
    QJsonObject booklet = bookletFrame(c, memberships);

    // Open tasks with the answers so far (closed by the teacher: gone from the booklet)
    QJsonArray taskArray;
    QJsonObject feedback;
    QJsonObject feedbackTimes;
    QSet<QString> seen;
    for (const QString &m : memberships) {
        for (const QVariant &v : tasks(m)) {
            const QVariantMap t = v.toMap();
            const QString id = t.value(u"id"_s).toString();
            const QString closed = t.value(u"closed"_s).toString();
            if (seen.contains(id) || !closed.isEmpty())
                continue;
            seen.insert(id);
            taskArray.append(QJsonObject { { u"id"_s, id }, { u"date"_s, t.value(u"date"_s).toString() },
                                           { u"since"_s, t.value(u"since"_s).toString() },
                                           { u"title"_s, t.value(u"title"_s).toString() },
                                           { u"hints"_s, QJsonArray::fromStringList(t.value(u"hints"_s).toStringList()) },
                                           { u"kind"_s, t.value(u"kind"_s).toInt() == 1 ? u"todo"_s : u"practice"_s } });
            QVariantMap fb = t.value(u"feedback"_s).toMap();
            // How old each part is goes beside the answer: an app of before copies all that is in the
            // answer into its next one, with the times of then (review round 5)
            if (const QVariantMap ages = fb.take(u"partTimes"_s).toMap(); !ages.isEmpty())
                feedbackTimes.insert(id, QJsonObject::fromVariantMap(ages));
            if (!fb.isEmpty())
                feedback.insert(id, QJsonObject::fromVariantMap(fb));
        }
    }
    booklet.insert(u"tasks"_s, taskArray);
    booklet.insert(u"feedback"_s, feedback);
    if (!feedbackTimes.isEmpty())
        booklet.insert(u"feedbackTimes"_s, feedbackTimes);
    return booklet;
}

QStringList DataService::bookletMemberships(const QString &studentId) const
{
    QStringList out;
    for (const QVariant &v : rows(u"SELECT id FROM membership WHERE deleted = 0 AND student_id = ? "
                                  u"AND (end_date = '' OR end_date > ?)"_s,
                                  { studentId, Qupil::Clock::today().toString(Qt::ISODate) }))
        out << v.toMap().value(u"id"_s).toString();
    return out;
}

QJsonObject DataService::bookletFrame(const QVariantMap &c, const QStringList &memberships) const
{
    const QVariantMap student = m_store->get(u"student"_s, c.value(u"student_id"_s).toString());
    const QString todayIso = Qupil::Clock::today().toString(Qt::ISODate);
    QJsonObject booklet;
    booklet.insert(u"format"_s, 1);
    booklet.insert(u"written"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    booklet.insert(u"teacher"_s, setting(u"booklet_teacher_name"_s, QString()).toString());
    booklet.insert(u"student"_s, student.value(u"forename"_s).toString());
    booklet.insert(u"instrument"_s, student.value(u"instrument"_s).toString());
    const bool receives = c.value(u"receives"_s, 1).toInt() != 0;
    // Whether the folder takes uploads by link at all: the app says "this device has the
    // booklet" and "removed here" also when the two switches below are off
    booklet.insert(u"uploads"_s, receives);
    booklet.insert(u"allow"_s, QJsonObject { { u"feedback"_s, receives && c.value(u"allow_feedback"_s, 1).toInt() != 0 },
                                             { u"questions"_s, receives && c.value(u"allow_questions"_s, 1).toInt() != 0 } });

    // The next three lessons (weekly ones; irregular lessons have no date to tell)
    struct Next { QString date, start, end, place; };
    QList<Next> next;
    for (const QString &m : memberships) {
        const QVariantMap lesson = m_store->get(u"lesson"_s, m_store->get(u"membership"_s, m).value(u"lesson_id"_s).toString());
        if (lesson.isEmpty() || lesson.value(u"irregular"_s).toInt() != 0 || lesson.value(u"active"_s, 1).toInt() == 0)
            continue;
        QString after;
        for (int i = 0; i < 3; ++i) {
            const QString date = nextDateOf(m, after);
            if (date.isEmpty() || date == after)
                break;
            next.append({ date, lesson.value(u"start_time"_s).toString(), lesson.value(u"end_time"_s).toString(),
                          lesson.value(u"location"_s).toString() });
            after = date;
        }
    }
    std::sort(next.begin(), next.end(), [](const Next &a, const Next &b) { return a.date + a.start < b.date + b.start; });
    QJsonArray nextArray;
    for (const Next &n : next.mid(0, 3))
        nextArray.append(QJsonObject { { u"date"_s, n.date }, { u"start"_s, n.start }, { u"end"_s, n.end },
                                       { u"place"_s, n.place }, { u"cancelled"_s, false } });
    booklet.insert(u"next"_s, nextArray);

    // Pieces in progress or ready for a recital
    QJsonArray pieces;
    for (const QString &m : memberships) {
        for (const QVariant &v : rows(u"SELECT title, composer, start_date, state FROM piece WHERE deleted = 0 "
                                      u"AND membership_id = ? AND state IN (1, 3) ORDER BY start_date, title"_s, { m })) {
            const QVariantMap p = v.toMap();
            pieces.append(QJsonObject { { u"title"_s, p.value(u"title"_s).toString() },
                                        { u"composer"_s, p.value(u"composer"_s).toString() },
                                        { u"since"_s, p.value(u"start_date"_s).toString() },
                                        { u"ready"_s, p.value(u"state"_s).toInt() == 3 } });
        }
    }
    booklet.insert(u"pieces"_s, pieces);

    // Coming events the student plays in (with the piece)
    QJsonArray events;
    if (!memberships.isEmpty()) {
        // The item names one copy of a group's piece. Each reads what their own says: another's may have
        // been written for them alone (S4). The copy the item names may be gone: who has one still plays (programmeRow)
        QString last;
        for (const QVariant &v : rows(u"SELECT i.id AS item, e.date, e.time, e.title, e.location, own.title AS piece FROM event e "
                                      u"JOIN event_item i ON i.event_id = e.id AND i.deleted = 0 JOIN piece p ON p.id = i.piece_id "
                                      u"JOIN piece own ON own.deleted = 0 AND own.membership_id IN (%1) "
                                      u"AND (own.id = p.id OR (own.group_key <> '' AND own.group_key = p.group_key)) "
                                      u"WHERE e.deleted = 0 AND e.state = 0 AND e.date >= ? "
                                      u"ORDER BY e.date, e.time, i.position, i.id, (own.id = p.id) DESC, own.id"_s.arg(placeholders(memberships.size())),
                                      QVariantList(memberships.cbegin(), memberships.cend()) << todayIso)) {
            const QVariantMap e = v.toMap();
            if (e.value(u"item"_s).toString() == std::exchange(last, e.value(u"item"_s).toString()))
                continue;   // a copy in each of two lessons
            events.append(QJsonObject { { u"date"_s, e.value(u"date"_s).toString() }, { u"time"_s, e.value(u"time"_s).toString() },
                                        { u"name"_s, e.value(u"title"_s).toString() },
                                        { u"place"_s, e.value(u"location"_s).toString() },
                                        { u"contribution"_s, e.value(u"piece"_s).toString() } });
        }
    }
    booklet.insert(u"events"_s, events);
    return booklet;
}

QString DataService::bookletSummary(const QString &studentId) const
{
    const QVariantMap c = coupling(studentId);
    if (c.isEmpty())
        return {};
    const auto label = [](const char *prefix, int value) {
        return qtTrId(QByteArray(prefix + QByteArray::number(value)).constData());
    };
    QStringList lines;
    const auto add = [&](const QString &title, bool todo, int practised, int works, bool done) {
        QStringList parts;
        if (todo) {
            if (done)
                parts << qtTrId("task.feedback.done");
        } else {
            if (practised > 0)
                parts << qtTrId("task.feedback.practiced").arg(label("task.practiced.", std::min(practised, 4)));
            if (works > 0)
                parts << qtTrId("task.feedback.works").arg(label("task.works.", std::min(works, 3)));
        }
        if (!parts.isEmpty())
            lines << title + u": "_s + parts.join(u" · "_s);
    };
    for (const QVariant &v : studentTasks(studentId)) {
        const QVariantMap t = v.toMap();
        const QVariantMap fb = t.value(u"feedback"_s).toMap();
        if (t.value(u"closed"_s).toString().isEmpty() && !fb.isEmpty())
            add(t.value(u"title"_s).toString(), t.value(u"kind"_s).toInt() == 1, fb.value(u"practiced"_s).toInt(),
                fb.value(u"works"_s).toInt(), fb.value(u"done"_s).toBool());
    }
    // The task model: the answers of the running round, as the student's book has them
    const QJsonObject book = practiceBooklet(studentId);
    for (const QJsonValue &cv : book.value(u"cards"_s).toArray())
        for (const QJsonValue &tv : cv.toObject().value(u"tasks"_s).toArray())
            for (const QJsonValue &av : book.value(u"answers"_s).toArray()) {
                const QJsonObject t = tv.toObject();
                const QJsonObject a = av.toObject();
                if (a.value(u"task"_s) == t.value(u"id"_s))
                    add(t.value(u"title"_s).toString(), t.value(u"kind"_s).toString() == u"todo", a.value(u"practised"_s).toInt(),
                        a.value(u"works"_s).toInt(), a.value(u"done"_s).toBool());
            }
    const double since = double(Qupil::Clock::now().addDays(-14).toMSecsSinceEpoch());
    for (const QJsonValue &q : storedQuestions(studentId)) {
        const QJsonObject o = q.toObject();
        if (o.value(u"at"_s).toDouble() >= since && !o.value(u"read"_s).toBool())
            lines << qtTrId("booklet.question_line").arg(o.value(u"text"_s).toString());
    }
    return lines.join(u'\n');
}

QVariantList DataService::blocksAsTasks(const QString &content) const
{
    // Nothing "Nur für mich" ever becomes a task's title or hint (S4, review round 4): it is
    // left out here; planToTasks puts such blocks into the private note
    QList<NoteFormat::Block> shown;
    for (const NoteFormat::Block &whole : NoteFormat::blocks(NoteFormat::normalized(content))) {
        if (!NoteFormat::hasPrivate(whole.text()))
            shown << whole;
        else if (const QString rest = NoteFormat::withoutPrivate(whole.text()); !rest.trimmed().isEmpty())
            shown << NoteFormat::blocks(rest);
    }
    QVariantList out;
    for (const NoteFormat::Block &b : std::as_const(shown)) {
        QString title = NoteFormat::toPlainText(b.title).simplified();
        if (title.endsWith(u':'))
            title.chop(1);
        QStringList hints;
        for (const QString &line : b.lines) {
            const QString hint = NoteFormat::toPlainText(line).simplified();
            if (!hint.isEmpty())
                hints << hint;
        }
        if (!title.isEmpty() || !hints.isEmpty())
            out << QVariantMap { { u"title"_s, title }, { u"hints"_s, hints } };
    }
    return out;
}

QString DataService::tasksAsBlocks(const QVariantList &list) const
{
    QStringList blocks;
    for (const QVariant &v : list) {
        const QVariantMap t = v.toMap();
        const QString title = t.value(u"title"_s).toString().simplified().remove(u"**"_s);
        QStringList hints = hintList(t.value(u"hints"_s));
        if (title.isEmpty() && hints.isEmpty())
            continue;
        for (QString &hint : hints)
            if (hint.startsWith(u'<'))
                hint.prepend(u'\\');   // as in a note: no line starts with "<", that is HTML
        QStringList lines;
        // The heading bold as a whole: a block even without lines (NoteFormat::blocks)
        lines << (title.isEmpty() ? hints.first() : u"**"_s + title + u"**"_s);
        lines << (title.isEmpty() ? hints.mid(1) : hints);
        blocks << lines.join(u'\n');
    }
    return blocks.join(u"\n\n"_s);
}

bool DataService::finishPlan(const QString &planId, const QString &rest, bool forAll, const QString &loaded)
{
    Qupil::Store::Transaction write(m_store);   // the gate and the write in one
    if (!gateAllows(u"plan"_s, planId, forAll, loaded, false))
        return false;
    const QString left = NoteFormat::normalized(rest), key = Qupil::newId();
    const QVariantMap plan = m_store->get(u"plan"_s, planId);
    const QString next = nextLessonDate(plan.value(u"membership_id"_s).toString(), plan.value(u"date"_s).toString());
    bool ok = true;
    for (const QString &copy : forAll ? groupCopies(u"plan"_s, planId) : QStringList { planId }) {
        // Changed since the window loaded it: a point nobody saw there would be gone (S1). It stays
        // as it is, at worst with a point that is in the note or a task by now
        if (NoteFormat::normalized(m_store->get(u"plan"_s, copy).value(u"content"_s).toString()) != NoteFormat::normalized(loaded))
            continue;
        // What is left is a plan of its own: written over the old one it would take away what another
        // device has added there and is not known here yet
        ok = ok && (left.trimmed().isEmpty() || !planInto(m_store->get(u"plan"_s, copy).value(u"membership_id"_s).toString(), next, copy, left, key).isEmpty()) && m_store->remove(u"plan"_s, copy) && m_store->rememberTakenOver(copy);
    }
    return write.end(ok);
}

bool DataService::appendToNote(const QString &membershipId, const QString &date, const QString &text, bool forAll)
{
    if (text.trimmed().isEmpty())
        return true;
    Qupil::Store::Transaction write(m_store);   // added to the note as it is when it is written
    // For each of them: in their own note of that day, or a new one. Asked by the day, not in notes():
    // that list may be limited to the newest
    const QString key = Qupil::newId();
    bool ok = true;
    for (const QString &m : forAll ? activeMembershipsOfSameLesson(membershipId) : QStringList { membershipId }) {
        const QStringList all = together(m);
        const QString id = rows(u"SELECT id FROM note WHERE deleted = 0 AND membership_id IN (%1) AND date = ? ORDER BY id DESC LIMIT 1"_s.arg(placeholders(all.size())),
                                QVariantList(all.cbegin(), all.cend()) << date).value(0).toMap().value(u"id"_s).toString();
        const QVariantMap n = m_store->get(u"note"_s, id);
        if (n.isEmpty())
            ok = ok && !m_store->create(u"note"_s, { { u"membership_id"_s, membershipOn(m, date) }, { u"group_key"_s, key }, { u"date"_s, date },
                                                     { u"content"_s, NoteFormat::normalized(text.trimmed()) } }).isEmpty();
        else
            ok = ok && updateNote(id, date, n.value(u"content"_s).toString().trimmed() + u"\n\n"_s + text.trimmed(), false,
                                  n.value(u"content"_s).toString(), n.value(u"visibility"_s).toInt() == 1);
    }
    return write.end(ok);
}

bool DataService::planToTasks(const QString &planId, const QString &covered, const QString &rest, bool forAll,
                              const QString &privateNote, const QString &loaded)
{
    Qupil::Store::Transaction write(m_store);   // the gate and the write in one
    const QVariantMap plan = m_store->get(u"plan"_s, planId);
    // Deleted, or a range "Nur für mich" since the sheet loaded it: the old text must not become
    // tasks – the gate (S1/S4, review rounds 5, 6); real data: only a deleted plan
    if (!gateAllows(u"plan"_s, planId, forAll, loaded, false))
        return false;
    const QString membership = plan.value(u"membership_id"_s).toString();
    const QString date = plan.value(u"date"_s).toString();
    const bool all = forAll && groupCopies(u"plan"_s, planId).size() > 1;
    // The tasks the lesson has already, then the new ones
    QVariantList list;
    for (const QVariant &v : tasksOn(membership, date)) {
        const QVariantMap t = v.toMap();
        list << QVariantMap { { u"id"_s, t.value(u"id"_s) }, { u"title"_s, t.value(u"title"_s) },
                              { u"hints"_s, t.value(u"hints"_s) }, { u"kind"_s, t.value(u"kind"_s) } };
    }
    // A block with anything "Nur für mich" (a plan from a private note, a range): its public
    // part may become a task, the whole block goes into the private note (S4, review round 4)
    QString hidden = NoteFormat::normalized(privateNote);
    for (const NoteFormat::Block &b : NoteFormat::blocks(NoteFormat::normalized(covered)))
        if (NoteFormat::hasPrivate(b.text()))
            hidden = NoteFormat::joined(hidden, b.text());
    list << blocksAsTasks(covered);
    bool ok = saveTasks(membership, date, list, all);
    // Marked private: into the note of the lesson, never to the student; in test mode as a range
    // "Nur für mich", so homework, PDF and day overview leave it out (S4, review round 2)
    const QString kept = hidden;
    ok = ok && appendToNote(membership, date, NoteFormat::privateRanges() ? NoteFormat::markedPrivate(kept) : kept, all);
    ok = ok && finishPlan(planId, rest, forAll, loaded);
    return write.end(ok);
}
