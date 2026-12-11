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

    QStringList fieldNames() const;
    bool hasField(const QString &field) const;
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

const QList<EntityDef> &entities();
const EntityDef *entity(const QString &name);

/*!
    Entity definitions including the V9-only columns when \a version is 9 or
    newer. The productive V8 view stays exactly as entities()/entity().
*/
const QList<EntityDef> &entitiesForVersion(int version);
const EntityDef *entityForVersion(const QString &name, int version);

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
