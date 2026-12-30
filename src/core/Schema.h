// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace Qupil {

struct FieldDef
{
    QString name;
    QString type;          // TEXT or INTEGER
    QString defaultValue;  // SQL literal
    int version = 1;       // schema version that added the field
};

/*!
    A synchronised entity: one table, primary key "id" (UUIDv7 text), a "deleted"
    tombstone flag and the listed fields. Every write is logged with a
    hybrid-clock time so devices can merge field by field.
*/
struct EntityDef
{
    QString name;
    QList<FieldDef> fields;
    QStringList indexes;   // columns that get an index
    int version = 1;       // schema version that added the entity

    QStringList fieldNames() const;
    //! The fields a database of \a version knows
    QStringList fieldNames(int version) const;
    bool hasField(const QString &field) const;
    //! Whether a database of \a version knows the field
    bool hasField(const QString &field, int version) const;
};

namespace Schema {

//! Current version of the Qupil 2 database layout
//! 2: library_item.number
//! 3: compact sync bookkeeping (device numbers, integer clock, one change per record and write)
//! 4: student.mother_note and father_note instead of mother_job and father_job (renamedFields())
//! 5: plan (lesson plans: notes made before a lesson)
//! 6: membership.shared_key (single lessons of a student kept together: same notes, plans, pieces)
//! 7: reminder.lesson_id (mode 3: a reminder for one lesson)
//! 8: task and coupling (the practice book: tasks for coupled students, their coupling)
//! 9: the task model (lesson_card, practice_task, task_point, lesson_entry, lesson_close,
//!        task_feedback, membership.card_id, note.visibility, coupling.allow_days and
//!        practice_days; docs/tasks-model.md) —
//!        only the isolated test-mode database opens at 9; productive databases stay at 8.
constexpr int Version = 8;

//! Entities added after the first version of the sync: an older device kept their changes
//! in its log without applying them (Store::catchUp() does after the update)
struct AddedEntity
{
    QString entity;
    int version;   // schema version that added it
};
const QList<AddedEntity> &addedEntities();

//! Fields added to an existing entity after the first version of the sync: an older device
//! ignored them in changes it received (they stayed in its log); Store::catchUp() applies
//! them after the update
struct AddedField
{
    QString entity;
    QString field;
    int version;   // schema version that added it
};
const QList<AddedField> &addedFields();

/*!
    Records that are never changed once made (roadmap §5.2): the store creates them, but refuses
    any later change, deletion or second creation, locally and from other devices. Changes that
    arrive for them are still logged for relaying.
*/
bool isImmutable(const QString &entity);
/*!
    A field that holds what several devices of the teacher heard from a student: the questions and
    the practice days of a coupling. Two devices are put together there, the later one does not
    replace the earlier one (Store::merge). Nothing is ever taken out of these fields, so the order
    of the changes does not matter.
*/
bool isJoined(const QString &entity, const QString &field);

//! Fields that only make sense together, as the day and the times of a lesson: changed together
const QList<QStringList> &together(const QString &entity);

//! What a change of this field says as well: a new description of a rented instrument says that one is
//! rented. Written along with the same time; the other fields stay changes of their own. The deletion of
//! an event says its state: the sign that its programme was left under it
const QStringList &saysToo(const QString &entity, const QString &field);

//! The fields the archive of a student or an event shows (DocumentService::studentArchiveHtml and
//! programmeHtml): what is new in one of them and was not known when they were deleted is in no archive
//! (S1). A test compares them
const QStringList &archived(const QString &entity);
//! \a ours and \a theirs in such a field; the same whichever comes first
QString joined(const QString &field, const QString &ours, const QString &theirs);

const QList<EntityDef> &entities();
//! The entity with all fields (UI, current database)
const EntityDef *entity(const QString &name);
//! The entity as a database of \a version knows it (older builds ignore newer parts)
const EntityDef *entity(const QString &name, int version);

//! A field that has a new name since a schema version (its values moved there)
struct RenamedField
{
    QString entity;
    QString from;
    QString to;
    int version;   // schema version that renamed it
};
const QList<RenamedField> &renamedFields();

//! One column of the complete V9 bundle; used by DDL, migration and validation
struct V9Column
{
    QString table;
    QString name;
    QString type;
    QString defaultValue;   // SQL literal, e.g. "''", "0", "-1"
    bool notNull = true;
};
const QList<V9Column> &v9Columns();

/*!
    The fields of a change with today's names: changes written by older builds
    (other devices, old sync files) still use the old ones. A value already
    under the new name stays.
*/
QVariantMap currentFields(const QString &entity, const QVariantMap &fields);

//! All CREATE statements for a new database of \a version (default: the productive version)
QStringList createStatements(int version = Version);

} // namespace Schema
} // namespace Qupil
