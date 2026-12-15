// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The additive task model (practice_task / task_point) for the isolated test-mode
// database (schema 9). Productive databases remain schema 8 and cannot reach these
// records: every method checks the schema version first.

#include "DataService.h"

#include <QSet>
#include <algorithm>
#include <utility>

#include "Database.h"
#include "Schema.h"
#include "Store.h"

using namespace Qt::StringLiterals;

bool DataService::practiceTasksAvailable() const
{
    const int version = m_store->database()->schemaVersion();
    return version >= 9 && Qupil::Schema::entity(u"practice_task"_s, version)
           && Qupil::Schema::entity(u"task_point"_s, version);
}

QVariantList DataService::practiceTasks(const QString &membershipId) const
{
    QVariantList out;
    if (!practiceTasksAvailable() || membershipId.isEmpty())
        return out;
    for (const QVariant &v : m_store->select(u"practice_task"_s, u"membership_id = ?"_s, { membershipId },
                                             u"position, id"_s)) {
        QVariantMap task = v.toMap();
        QVariantList points;
        for (const QVariant &pv : m_store->select(u"task_point"_s, u"task_id = ?"_s,
                                                  { task.value(u"id"_s).toString() }, u"position, id"_s)) {
            const QVariantMap point = pv.toMap();
            points.append(QVariantMap {
                { u"id"_s, point.value(u"id"_s) },
                { u"text"_s, point.value(u"text"_s).toString() },
                { u"done"_s, point.value(u"done"_s).toInt() != 0 },
                { u"priv"_s, point.value(u"private"_s).toInt() != 0 },
                { u"position"_s, point.value(u"position"_s).toInt() },
            });
        }
        task.insert(u"points"_s, points);
        task.insert(u"state"_s, u"run"_s);
        task.insert(u"until"_s, QString());
        out.append(task);
    }
    return out;
}

QString DataService::savePracticeTask(const QString &studentId, const QString &membershipId, const QString &id,
                                       const QString &title, const QVariantList &points)
{
    const QString cleanTitle = title.trimmed();
    if (!practiceTasksAvailable() || studentId.isEmpty() || membershipId.isEmpty() || cleanTitle.isEmpty())
        return {};

    const QString taskId = id;
    QVariantMap existingTask;
    if (!taskId.isEmpty()) {
        existingTask = m_store->get(u"practice_task"_s, taskId);
        if (existingTask.isEmpty() || existingTask.value(u"deleted"_s).toInt() != 0
            || existingTask.value(u"membership_id"_s).toString() != membershipId
            || existingTask.value(u"student_id"_s).toString() != studentId)
            return {};
    }

    QList<QVariantMap> existingPoints;
    QSet<QString> existingPointIds;
    if (!taskId.isEmpty()) {
        for (const QVariant &v : m_store->select(u"task_point"_s, u"task_id = ?"_s, { taskId })) {
            const QVariantMap p = v.toMap();
            existingPoints.append(p);
            existingPointIds.insert(p.value(u"id"_s).toString());
        }
    }

    m_store->beginBatch();
    bool ok = true;
    QString savedId = taskId;
    if (savedId.isEmpty()) {
        int position = 0;
        for (const QVariant &existing : m_store->select(u"practice_task"_s, u"membership_id = ?"_s, { membershipId }))
            position = std::max(position, existing.toMap().value(u"position"_s).toInt() + 1);
        savedId = m_store->create(u"practice_task"_s,
                                  { { u"student_id"_s, studentId }, { u"membership_id"_s, membershipId },
                                    { u"title"_s, cleanTitle }, { u"position"_s, position } });
        ok = !savedId.isEmpty();
    } else {
        ok = m_store->update(u"practice_task"_s, savedId, { { u"title"_s, cleanTitle } });
    }

    QSet<QString> kept;
    int position = 0;
    for (const QVariant &v : points) {
        if (!ok)
            break;
        const QVariantMap in = v.toMap();
        const QString text = in.value(u"text"_s).toString();
        if (text.trimmed().isEmpty())
            continue;
        const QString pointId = in.value(u"id"_s).toString();
        const bool done = in.value(u"done"_s).toBool();
        const bool priv = in.value(u"priv"_s, in.value(u"private"_s)).toBool();
        if (pointId.isEmpty()) {
            const QString created = m_store->create(u"task_point"_s,
                                                    { { u"task_id"_s, savedId }, { u"text"_s, text },
                                                      { u"position"_s, position }, { u"done"_s, done ? 1 : 0 },
                                                      { u"private"_s, priv ? 1 : 0 } });
            if (created.isEmpty()) {
                ok = false;
                break;
            }
            kept.insert(created);
        } else {
            if (!existingPointIds.contains(pointId)) {
                ok = false;
                break;
            }
            if (!m_store->update(u"task_point"_s, pointId,
                                 { { u"text"_s, text }, { u"position"_s, position }, { u"done"_s, done ? 1 : 0 },
                                   { u"private"_s, priv ? 1 : 0 } })) {
                ok = false;
                break;
            }
            kept.insert(pointId);
        }
        ++position;
    }
    if (ok) {
        for (const QVariantMap &p : std::as_const(existingPoints)) {
            const QString pointId = p.value(u"id"_s).toString();
            if (!kept.contains(pointId) && !m_store->remove(u"task_point"_s, pointId)) {
                ok = false;
                break;
            }
        }
    }
    const bool committed = m_store->endBatch(ok);
    return ok && committed ? savedId : QString();
}

bool DataService::movePracticeTask(const QString &membershipId, const QString &id, int delta)
{
    if (!practiceTasksAvailable() || membershipId.isEmpty() || id.isEmpty() || delta == 0)
        return false;
    const QList<QVariantMap> tasks = m_store->select(u"practice_task"_s, u"membership_id = ?"_s,
                                                    { membershipId }, u"position, id"_s);
    int from = -1;
    for (int i = 0; i < tasks.size(); ++i)
        if (tasks.at(i).value(u"id"_s).toString() == id) {
            from = i;
            break;
        }
    const int to = from + delta;
    if (from < 0 || to < 0 || to >= tasks.size())
        return false;

    QStringList ids;
    for (const QVariantMap &task : tasks)
        ids << task.value(u"id"_s).toString();
    ids.move(from, to);

    // One transaction: all positions stay dense and ordered, nothing else changes.
    m_store->beginBatch();
    bool ok = true;
    for (int position = 0; position < ids.size(); ++position) {
        ok = m_store->update(u"practice_task"_s, ids.at(position), { { u"position"_s, position } });
        if (!ok)
            break;
    }
    return m_store->endBatch(ok) && ok;
}

bool DataService::deletePracticeTask(const QString &id)
{
    if (!practiceTasksAvailable() || id.isEmpty())
        return false;
    const QVariantMap task = m_store->get(u"practice_task"_s, id);
    if (task.isEmpty() || task.value(u"deleted"_s).toInt() != 0)
        return false;
    m_store->beginBatch();
    bool ok = true;
    for (const QVariant &v : m_store->select(u"task_point"_s, u"task_id = ?"_s, { id })) {
        const QString pointId = v.toMap().value(u"id"_s).toString();
        ok = ok && m_store->remove(u"task_point"_s, pointId);
    }
    ok = ok && m_store->remove(u"practice_task"_s, id);
    return m_store->endBatch(ok) && ok;
}
