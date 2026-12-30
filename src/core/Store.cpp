// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "Store.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>

#include <algorithm>

#include "Clock.h"
#include "Database.h"
#include "Ids.h"
#include "Schema.h"

using namespace Qt::StringLiterals;

namespace Qupil {

Store::Store(Database *db, QObject *parent)
    : QObject(parent)
    , m_db(db)
{
}

bool Store::fail(const QString &message)
{
    m_lastError = message;
    qWarning("Store: %s", qPrintable(message));
    return false;
}

QString Store::encodeFields(const QVariantMap &fields)
{
    return QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(fields)).toJson(QJsonDocument::Compact));
}

QVariantMap Store::decodeFields(const QString &json)
{
    return QJsonDocument::fromJson(json.toUtf8()).object().toVariantMap();
}

QString Store::encodeValue(const QVariant &value)
{
    QJsonArray a;
    a.append(QJsonValue::fromVariant(value));
    return QString::fromUtf8(QJsonDocument(a).toJson(QJsonDocument::Compact));
}

QVariant Store::decodeValue(const QString &json)
{
    const QJsonArray a = QJsonDocument::fromJson(json.toUtf8()).array();
    return a.isEmpty() ? QVariant() : a.first().toVariant();
}

// ------------------------------------------------------------------ batches

void Store::beginBatch()
{
    if (m_batchDepth++ == 0)
        m_batchOk = m_db->transaction();
}

bool Store::endBatch(bool commit)
{
    if (m_batchDepth == 0)
        return false;
    if (!commit)
        m_batchOk = false;
    if (--m_batchDepth > 0)
        return m_batchOk;
    bool ok = m_batchOk;
    if (ok)
        ok = m_db->commit() || fail(u"the changes could not be written"_s);
    if (!ok) {
        m_db->rollback();
        m_pending.clear();
    } else {
        m_db->persistClock();
        flushNotifications();
    }
    return ok;
}

void Store::touched(const QString &entity)
{
    ++m_writes;
    m_pending.insert(entity);
}

void Store::flushNotifications()
{
    if (m_pending.isEmpty())
        return;
    QStringList list(m_pending.cbegin(), m_pending.cend());
    std::sort(list.begin(), list.end());
    m_pending.clear();
    emit dataChanged(list);
}

void Store::notifyReset()
{
    QStringList all;
    for (const EntityDef &e : Schema::entities())
        all << e.name;
    emit dataChanged(all);
}

// ------------------------------------------------------------------ writes

namespace {

bool isInteger(const EntityDef *def, const QString &field)
{
    return field == u"deleted"_s || std::any_of(def->fields.cbegin(), def->fields.cend(), [&](const FieldDef &f) {
               return f.name == field && f.type == u"INTEGER"_s;
           });
}

//! A write with every field of the record (a new record): its clock becomes the record's
bool isComplete(const EntityDef *def, const QVariantMap &fields, int version)
{
    if (!fields.contains(u"deleted"_s))
        return false;
    return std::all_of(def->fields.cbegin(), def->fields.cend(), [&](const FieldDef &f) {
        return f.version > version || fields.contains(f.name);
    });
}

} // namespace

bool Store::isNewer(const Clock &a, const Clock &b) const
{
    if (b.isNull())
        return true;
    if (a.time != b.time)
        return a.time > b.time;
    return a.origin != b.origin && m_db->originId(a.origin) > m_db->originId(b.origin);
}

QHash<QString, Store::Clock> Store::clocks(const QString &entity, const QString &id) const
{
    QHash<QString, Clock> out;
    QSqlQuery q(m_db->connection());
    q.prepare(u"SELECT field, time, origin FROM field_clock WHERE entity = ? AND row_id = ?"_s);
    q.addBindValue(entity);
    q.addBindValue(id);
    if (q.exec()) {
        while (q.next())
            out.insert(q.value(0).toString(), { q.value(1).toLongLong(), q.value(2).toInt() });
    }
    return out;
}

qint64 Store::writtenAt(const QString &entity, const QString &id, const QString &field) const
{
    const QHash<QString, Clock> known = clocks(entity, id);
    return known.value(field, known.value(QString())).time;
}

/*!
    The clocks after the fields were written: a complete write (a new record)
    that is newer than the record's clock becomes the record's clock, and the
    fields it wrote no longer need their own. Otherwise each field written
    gets its own clock.
*/
bool Store::setClocks(const EntityDef *def, const QString &id, const QStringList &written, bool complete,
                      const QHash<QString, Clock> &before, const Clock &clock)
{
    QSqlQuery q(m_db->connection());
    if (complete && isNewer(clock, before.value(QString()))) {
        q.prepare(u"INSERT INTO field_clock (entity, row_id, field, time, origin) VALUES (?, ?, '', ?, ?) "
                  u"ON CONFLICT(entity, row_id, field) DO UPDATE SET time = excluded.time, origin = excluded.origin"_s);
        q.addBindValue(def->name);
        q.addBindValue(id);
        q.addBindValue(clock.time);
        q.addBindValue(clock.origin);
        if (!q.exec())
            return fail(q.lastError().text());
        q.prepare(u"DELETE FROM field_clock WHERE entity = ? AND row_id = ? AND field = ?"_s);
        for (const QString &field : written) {
            if (!before.contains(field))
                continue;
            q.addBindValue(def->name);
            q.addBindValue(id);
            q.addBindValue(field);
            if (!q.exec())
                return fail(q.lastError().text());
        }
        return true;
    }
    q.prepare(u"INSERT INTO field_clock (entity, row_id, field, time, origin) VALUES (?, ?, ?, ?, ?) "
              u"ON CONFLICT(entity, row_id, field) DO UPDATE SET time = excluded.time, origin = excluded.origin"_s);
    for (const QString &field : written) {
        q.addBindValue(def->name);
        q.addBindValue(id);
        q.addBindValue(field);
        q.addBindValue(clock.time);
        q.addBindValue(clock.origin);
        if (!q.exec())
            return fail(q.lastError().text());
    }
    return true;
}

bool Store::writeFields(const EntityDef *def, const QString &id, const QVariantMap &fields)
{
    QSqlQuery q(m_db->connection());
    q.prepare(u"INSERT OR IGNORE INTO %1 (id) VALUES (?)"_s.arg(def->name));
    q.addBindValue(id);
    if (!q.exec())
        return fail(q.lastError().text());
    if (fields.isEmpty())
        return true;
    // NULL never reaches a column: text fields fall back to '', numbers to 0
    QStringList set;
    for (auto it = fields.cbegin(); it != fields.cend(); ++it)
        set << u"%1 = COALESCE(?, %2)"_s.arg(it.key(), isInteger(def, it.key()) ? u"0"_s : u"''"_s);
    q.prepare(u"UPDATE %1 SET %2 WHERE id = ?"_s.arg(def->name, set.join(u", "_s)));
    for (auto it = fields.cbegin(); it != fields.cend(); ++it)
        q.addBindValue(it.value());
    q.addBindValue(id);
    if (!q.exec())
        return fail(q.lastError().text());
    return true;
}

bool Store::logChange(int origin, const Change &c, bool own)
{
    QSqlQuery q(m_db->connection());
    // One that comes back from another device is known already; one written here never is: then an error
    q.prepare((own ? u"INSERT"_s : u"INSERT OR IGNORE"_s) + u" INTO change_log (origin, seq, time, entity, row_id, data) VALUES (?, ?, ?, ?, ?, ?)"_s);
    q.addBindValue(origin);
    q.addBindValue(c.seq);
    q.addBindValue(c.time);
    q.addBindValue(c.entity);
    q.addBindValue(c.rowId);
    q.addBindValue(encodeFields(c.fields));
    if (!q.exec())
        return fail(q.lastError().text());
    return true;
}

//! A write on this device: always the newest
bool Store::writeLocal(const EntityDef *def, const QString &id, const QVariantMap &fields)
{
    if (m_batchDepth > 0 && !m_batchOk)
        return fail(u"transaction was not started"_s);
    ++m_writes;
    const QHash<QString, Clock> before = clocks(def->name, id);
    // The newest also when the sync, on its own connection, has just brought a change from a device
    // whose clock is ahead: this connection's clock has not heard of it
    for (const Clock &known : before)
        m_db->clock().observe(known.time);
    const Change c { m_db->deviceId(), m_db->nextLocalSeq(), m_db->clock().now(), def->name, id, fields };
    return writeFields(def, id, fields)
           && setClocks(def, id, fields.keys(), isComplete(def, fields, m_db->schemaVersion()), before,
                        { c.time, m_db->localOrigin() })
           && logChange(m_db->localOrigin(), c, true);
}

bool Store::retire(const QString &entity, const QString &id)
{
    if (!Schema::isImmutable(entity))
        return fail(u"%1 is changed the normal way"_s.arg(entity));
    const EntityDef *def = Schema::entity(entity, m_db->schemaVersion());
    const QVariantMap current = get(entity, id);
    if (!def || current.isEmpty())
        return fail(u"%1 %2 does not exist"_s.arg(entity, id));
    if (current.value(u"deleted"_s).toInt() != 0)
        return true;
    beginBatch();
    const bool ok = writeLocal(def, id, { { u"deleted"_s, 1 } });
    touched(entity);
    return endBatch(ok) && ok;
}

bool Store::exists(const QString &entity, const QString &id) const
{
    QSqlQuery q(m_db->connection());
    q.prepare(u"SELECT 1 FROM %1 WHERE id = ?"_s.arg(entity));
    q.addBindValue(id);
    return q.exec() && q.next();
}

QString Store::create(const QString &entity, const QVariantMap &fields)
{
    const int version = m_db->schemaVersion();
    const EntityDef *def = Schema::entity(entity, version);
    if (!def) {
        fail(u"unknown entity "_s + entity);
        return {};
    }
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        if (it.key() != u"id"_s && !def->hasField(it.key(), version)) {
            fail(u"unknown field %1.%2"_s.arg(entity, it.key()));
            return {};
        }
    }
    const QString id = fields.value(u"id"_s).toString().isEmpty() ? newId() : fields.value(u"id"_s).toString();
    if (Schema::isImmutable(entity) && exists(entity, id)) {
        fail(u"%1 %2 exists and is never changed"_s.arg(entity, id));
        return {};
    }

    // Every field, also defaults, so the record is complete on other devices
    QVariantMap values;
    for (const FieldDef &f : def->fields) {
        if (f.version > version)
            continue;
        values.insert(f.name, fields.contains(f.name) ? fields.value(f.name)
                                                      : (f.type == u"INTEGER"_s ? QVariant(f.defaultValue.toLongLong())
                                                                                : QVariant(QString())));
    }
    values.insert(u"deleted"_s, 0);

    beginBatch();
    const bool ok = writeLocal(def, id, values);
    touched(entity);
    if (!ok) {
        endBatch(false);
        return {};
    }
    return endBatch() ? id : QString();
}

bool Store::update(const QString &entity, const QString &id, const QVariantMap &fields)
{
    const int version = m_db->schemaVersion();
    const EntityDef *def = Schema::entity(entity, version);
    if (!def)
        return fail(u"unknown entity "_s + entity);
    const QVariantMap current = get(entity, id);
    if (current.isEmpty())
        return fail(u"%1 %2 does not exist"_s.arg(entity, id));
    if (Schema::isImmutable(entity))
        return fail(u"%1 %2 is never changed"_s.arg(entity, id));

    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        if (!def->hasField(it.key(), version))
            return fail(u"unknown field %1.%2"_s.arg(entity, it.key()));
    }
    // Only what the caller changes: a form sends all its fields, one left as it was is no change, also
    // when another value for it comes in before the transaction begins
    QVariantMap wanted = changes(entity, current, fields);
    if (wanted.isEmpty())
        return true;
    for (auto it = wanted.begin(); it != wanted.end(); ++it)
        it.value() = fields.value(it.key());

    // Once more in the transaction: the sync may have written from its own connection since, and
    // putting together with what was there before would take out again what it brought
    beginBatch();
    const QVariantMap changed = changes(entity, get(entity, id), wanted);
    const bool ok = m_batchOk ? changed.isEmpty() || writeLocal(def, id, changed) : fail(u"transaction was not started"_s);
    touched(entity);
    return endBatch(ok) && ok;
}

//! What of \a fields is different from the record \a current, as it is to be written
QVariantMap Store::changes(const QString &entity, const QVariantMap &current, const QVariantMap &fields)
{
    QVariantMap changed;
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        const QVariant old = current.value(it.key());
        // Also here nothing is taken out: the writer may know less than what came in meanwhile
        const QVariant v = Schema::isJoined(entity, it.key()) ? QVariant(Schema::joined(it.key(), old.toString(), it.value().toString())) : it.value();
        const bool same = (old.typeId() == QMetaType::LongLong || old.typeId() == QMetaType::Int)
                              ? old.toLongLong() == v.toLongLong()
                              : old.toString() == v.toString();
        if (!same)
            changed.insert(it.key(), v);
    }
    return changed;
}

bool Store::remove(const QString &entity, const QString &id)
{
    return update(entity, id, { { u"deleted"_s, 1 } });
}

bool Store::rewrite(const QString &entity, const QString &id, const QString &field, const QString &from,
                    const QString &to)
{
    const int version = m_db->schemaVersion();
    const EntityDef *def = Schema::entity(entity, version);
    if (!def || !def->hasField(field, version) || field == u"deleted"_s || Schema::isImmutable(entity))
        return fail(u"cannot rewrite %1.%2"_s.arg(entity, field));
    beginBatch();
    if (!m_batchOk) {
        endBatch(false);
        return false;
    }
    QSqlQuery q(m_db->connection());
    q.prepare(u"UPDATE %1 SET %2 = ? WHERE id = ? AND %2 = ?"_s.arg(entity, field));
    q.addBindValue(to);
    q.addBindValue(id);
    q.addBindValue(from);
    bool ok = q.exec() || fail(q.lastError().text());
    const bool changed = ok && q.numRowsAffected() > 0;
    // The log entries of this record that still carry the old form
    QList<QPair<int, qint64>> entries;
    q.prepare(u"SELECT origin, seq, data FROM change_log WHERE entity = ? AND row_id = ?"_s);
    q.addBindValue(entity);
    q.addBindValue(id);
    if (ok && q.exec()) {
        while (q.next()) {
            if (decodeFields(q.value(2).toString()).value(field).toString() == from)
                entries.append({ q.value(0).toInt(), q.value(1).toLongLong() });
        }
    }
    for (const auto &[origin, seq] : std::as_const(entries)) {
        q.prepare(u"SELECT data FROM change_log WHERE origin = ? AND seq = ?"_s);
        q.addBindValue(origin);
        q.addBindValue(seq);
        if (!ok || !q.exec() || !q.next())
            continue;
        QVariantMap fields = decodeFields(q.value(0).toString());
        fields.insert(field, to);
        q.prepare(u"UPDATE change_log SET data = ? WHERE origin = ? AND seq = ?"_s);
        q.addBindValue(encodeFields(fields));
        q.addBindValue(origin);
        q.addBindValue(seq);
        ok = q.exec() || fail(q.lastError().text());
    }
    if (changed)
        touched(entity);
    return endBatch(ok) && ok;
}

// ------------------------------------------------------------------ reads

static QVariantMap recordToMap(const QSqlQuery &q)
{
    QVariantMap m;
    const QSqlRecord r = q.record();
    for (int i = 0; i < r.count(); ++i)
        m.insert(r.fieldName(i), q.value(i));
    return m;
}

QVariantMap Store::get(const QString &entity, const QString &id) const
{
    if (!Schema::entity(entity, m_db->schemaVersion()))
        return {};
    QSqlQuery q(m_db->connection());
    q.prepare(u"SELECT * FROM %1 WHERE id = ?"_s.arg(entity));
    q.addBindValue(id);
    if (q.exec() && q.next())
        return recordToMap(q);
    if (q.lastError().isValid())
        ++m_failedReads;
    return {};
}

QList<QVariantMap> Store::select(const QString &entity, const QString &where, const QVariantList &binds,
                                 const QString &orderBy) const
{
    QList<QVariantMap> rows;
    if (!Schema::entity(entity, m_db->schemaVersion()))
        return rows;
    QString sql = u"SELECT * FROM %1 WHERE deleted = 0"_s.arg(entity);
    if (!where.isEmpty())
        sql += u" AND ("_s + where + u")"_s;
    if (!orderBy.isEmpty())
        sql += u" ORDER BY "_s + orderBy;
    QSqlQuery q(m_db->connection());
    q.prepare(sql);
    for (const QVariant &b : binds)
        q.addBindValue(b);
    if (!q.exec()) {
        ++m_failedReads;
        qWarning("Store::select: %s", qPrintable(q.lastError().text()));
        return rows;
    }
    while (q.next())
        rows << recordToMap(q);
    return rows;
}

// ------------------------------------------------------------------ sync

VersionVector Store::versionVector() const
{
    VersionVector v;
    QSqlQuery q(m_db->connection());
    q.exec(u"SELECT id, (SELECT MAX(seq) FROM change_log WHERE change_log.origin = origin.num) FROM origin"_s);
    while (q.next()) {
        if (!q.value(1).isNull())
            v.insert(q.value(0).toString(), q.value(1).toLongLong());
    }
    return v;
}

QList<Change> Store::changesSince(const VersionVector &known, int limit) const
{
    QList<Change> out;
    const VersionVector mine = versionVector();
    for (auto it = mine.cbegin(); it != mine.cend(); ++it) {
        if (it.value() > known.value(it.key(), 0))
            out += changesOf(it.key(), known.value(it.key(), 0), limit);
    }
    std::sort(out.begin(), out.end(), [](const Change &a, const Change &b) { return b.isNewerThan(a.time, a.origin); });
    if (out.size() > limit)
        out.resize(limit);
    return out;
}

QList<Change> Store::changesOf(const QString &origin, qint64 afterSeq, int limit) const
{
    QList<Change> out;
    const int number = m_db->originNumber(origin, false);
    if (number == 0)
        return out;
    QSqlQuery q(m_db->connection());
    q.prepare(u"SELECT seq, time, entity, row_id, data FROM change_log WHERE origin = ? AND seq > ? ORDER BY seq LIMIT ?"_s);
    q.addBindValue(number);
    q.addBindValue(afterSeq);
    q.addBindValue(limit);
    q.exec();
    while (q.next()) {
        out.append({ origin, q.value(0).toLongLong(), q.value(1).toLongLong(), q.value(2).toString(),
                     q.value(3).toString(), decodeFields(q.value(4).toString()) });
    }
    return out;
}

int Store::merge(const EntityDef *def, const Change &c, int origin, const QString &onlyField)
{
    // A record that is never changed: only its first arrival counts, and later only a deletion
    // (Store::retire, one way); the change stays logged for relaying either way
    if (Schema::isImmutable(c.entity) && exists(c.entity, c.rowId)) {
        if (c.fields.value(u"deleted"_s).toInt() != 1 || get(c.entity, c.rowId).value(u"deleted"_s).toInt() != 0)
            return 0;
        const Clock clock { c.time, origin };
        const QHash<QString, Clock> before = clocks(c.entity, c.rowId);
        if (!writeFields(def, c.rowId, { { u"deleted"_s, 1 } })
            || !setClocks(def, c.rowId, { u"deleted"_s }, false, before, clock))
            return -1;
        touched(c.entity);
        return 1;
    }
    // Field by field: only what is newer than our value
    const Clock clock { c.time, origin };
    const QHash<QString, Clock> before = clocks(c.entity, c.rowId);
    const Clock record = before.value(QString());
    QVariantMap newer;
    for (auto it = c.fields.cbegin(); it != c.fields.cend(); ++it) {
        if (!onlyField.isEmpty()) {
            // A field this device did not know: the record's clock says nothing about it
            if (it.key() == onlyField && isNewer(clock, before.value(it.key())))
                newer.insert(it.key(), it.value());
            continue;
        }
        if (def->hasField(it.key(), m_db->schemaVersion()) && isNewer(clock, before.value(it.key(), record)))
            newer.insert(it.key(), it.value());
    }
    // What several devices heard is put together, whoever was the last
    QVariantMap values = newer;
    QVariantMap ours;
    for (auto it = c.fields.cbegin(); it != c.fields.cend(); ++it) {
        if (!Schema::isJoined(c.entity, it.key()) || (!onlyField.isEmpty() && it.key() != onlyField)
            || !def->hasField(it.key(), m_db->schemaVersion()))
            continue;
        if (ours.isEmpty())
            ours = get(c.entity, c.rowId);
        const QString here = ours.value(it.key()).toString();
        const QString both = Schema::joined(it.key(), here, it.value().toString());
        if (newer.contains(it.key()) || both != Schema::joined(it.key(), here, here))
            values.insert(it.key(), both);
    }
    if (values.isEmpty())
        return 0;
    if (!writeFields(def, c.rowId, values)
        || (!newer.isEmpty()   // put together from an older change: ours stays the newest
            && !setClocks(def, c.rowId, newer.keys(),
                          onlyField.isEmpty() && isComplete(def, c.fields, m_db->schemaVersion()), before, clock)))
        return -1;
    touched(c.entity);
    return 1;
}

int Store::catchUp()
{
    const QStringList entities = m_db->meta(u"catch_up"_s).split(u',', Qt::SkipEmptyParts);
    if (entities.isEmpty())
        return 0;
    int applied = 0;
    bool ok = true;
    beginBatch();
    if (!m_batchOk) {
        endBatch(false);
        return -1;
    }
    for (const QString &entry : entities) {
        // "plan": a whole entity; "membership.shared_key": one field of it
        const QString entity = entry.section(u'.', 0, 0);
        const QString field = entry.section(u'.', 1);
        const EntityDef *def = Schema::entity(entity, m_db->schemaVersion());
        if (!def || (!field.isEmpty() && !def->hasField(field, m_db->schemaVersion())))
            continue;
        QSqlQuery q(m_db->connection());
        q.prepare(u"SELECT origin, seq, time, row_id, data FROM change_log WHERE entity = ? ORDER BY time"_s);
        q.addBindValue(entity);
        if (!(ok = q.exec()))
            break;
        while (ok && q.next()) {
            const int origin = q.value(0).toInt();
            const Change c { m_db->originId(origin), q.value(1).toLongLong(), q.value(2).toLongLong(), entity,
                             q.value(3).toString(), Schema::currentFields(entity, decodeFields(q.value(4).toString())) };
            if (c.rowId.isEmpty())
                continue;
            if (!field.isEmpty() && !c.fields.contains(field))
                continue;
            const int result = merge(def, c, origin, field);
            ok = result >= 0;
            applied += std::max(result, 0);
        }
    }
    ok = ok && m_db->setMeta(u"catch_up"_s, QString());
    const bool committed = endBatch(ok);
    return ok && committed ? applied : -1;
}

// "7:12": schema version of the count, number of changes
static const QString kHeldBack = QStringLiteral("held_back");

int Store::heldBack() const
{
    const QString value = m_db->meta(kHeldBack);
    if (value.section(u':', 0, 0).toInt() != Schema::Version)
        return 0;
    return value.section(u':', 1, 1).toInt();
}

void Store::recountHeldBack()
{
    if (m_db->meta(kHeldBack).section(u':', 0, 0).toInt() == Schema::Version)
        return;
    int count = 0;
    QSqlQuery q(m_db->connection());
    if (q.exec(u"SELECT entity, COUNT(*) FROM change_log GROUP BY entity"_s)) {
        while (q.next())
            if (!Schema::entity(q.value(0).toString(), m_db->schemaVersion()))
                count += q.value(1).toInt();
    }
    m_db->setMeta(kHeldBack, u"%1:%2"_s.arg(Schema::Version).arg(count));
}

namespace {
const QString kFirstSync = u"first_sync"_s;    // begun on a device without students, not finished yet
const QString kMayBeHidden = u"may_be_hidden"_s;   // "membership/id,note/id": looked at when the sync is done
const QString kBroughtBack = u"brought_back"_s;    // names, one per line, until they were told
const QString kGoneWith = u"gone_with/"_s;         // + student: "after-until,…", the times of each deletion here
//! What a teacher wrote, and the fields with the text: at a lesson membership …
const QHash<QString, QStringList> kWritten {
    { u"note"_s, { u"content"_s } }, { u"piece"_s, { u"title"_s, u"composer"_s } },
    { u"task"_s, { u"title"_s, u"hints"_s } }, { u"plan"_s, { u"content"_s } } };
//! … at the student, or in the student form
const QHash<QString, QStringList> kOwnWriting {
    { u"activity"_s, { u"description"_s } }, { u"reminder"_s, { u"text"_s } }, { u"coupling"_s, {} } };
const QStringList kStudentTexts { u"notes"_s, u"mother_note"_s, u"father_note"_s, u"rental_desc"_s };
}

bool Store::isHidden(const QVariantMap &membership) const
{
    return !membership.isEmpty()
        && (membership.value(u"deleted"_s).toInt() != 0
            || get(u"student"_s, membership.value(u"student_id"_s).toString()).value(u"deleted"_s).toInt() != 0);
}

//! What the student said from the booklet, as far as this change speaks of it: the ids of the questions
//! of all couplings, the answer to the task. Read or sent again is not said anew (as in the archive)
QStringList Store::answers(const Change &c) const
{
    QStringList all;
    if (c.entity == u"task"_s && c.fields.contains(u"feedback"_s)) {
        const QJsonObject o = QJsonDocument::fromJson(get(c.entity, c.rowId).value(u"feedback"_s).toString().toUtf8()).object();
        all << u"%1 %2 %3"_s.arg(o.value(u"practiced"_s).toInt()).arg(o.value(u"works"_s).toInt()).arg(int(o.value(u"done"_s).toBool()));
    } else if (c.entity == u"coupling"_s && c.fields.contains(u"questions"_s)) {
        const QString student = c.fields.value(u"student_id"_s, get(c.entity, c.rowId).value(u"student_id"_s)).toString();
        for (const QVariantMap &one : select(c.entity, u"student_id = ?"_s, { student }))
            for (const QJsonValue &q : QJsonDocument::fromJson(one.value(u"questions"_s).toString().toUtf8()).array())
                if (const QString id = q.toObject().value(u"id"_s).toString(); !all.contains(id))
                    all << id;
    }
    return all;
}

//! In applyRemote: c was merged; what of it could be seen nowhere now
QStringList Store::mayBeHidden(const Change &c, bool applied, const QStringList &answersBefore) const
{
    const bool ofLesson = kWritten.contains(c.entity), ofStudent = kOwnWriting.contains(c.entity);
    if (!ofLesson && !ofStudent && c.entity != u"student"_s && c.entity != u"membership"_s)
        return {};
    const auto has = [&c](const QStringList &texts) {
        return std::any_of(texts.cbegin(), texts.cend(), [&c](const QString &f) { return c.fields.contains(f); });
    };
    // Nearly always nobody is deleted: one look, before anything is read (60,000 changes at once)
    if (ofLesson || ofStudent) {
        QSqlQuery q(m_db->connection());
        q.prepare(ofLesson ? u"SELECT 1 FROM %1 c JOIN membership m ON m.id = c.membership_id LEFT JOIN student s ON s.id = m.student_id "
                             u"WHERE c.id = ? AND (c.deleted <> 0 OR m.deleted <> 0 OR s.deleted <> 0)"_s.arg(c.entity)
                           : u"SELECT 1 FROM %1 c JOIN student s ON s.id = c.student_id WHERE c.id = ? AND (c.deleted <> 0 OR s.deleted <> 0)"_s.arg(c.entity));
        q.addBindValue(c.rowId);
        if (!q.exec() || !q.next())
            return {};
    }
    const QVariantMap row = get(c.entity, c.rowId);
    if (c.entity == u"student"_s) {
        if (row.value(u"deleted"_s).toInt() == 0)
            return {};
        // Deleted here, and now a text comes that was not known here then
        QStringList all { (applied && has(kStudentTexts) && deletedHere(c.entity, c.rowId) ? u"text/"_s : u"student/"_s) + c.rowId };
        for (const QVariantMap &m : select(u"membership"_s, u"student_id = ?"_s, { c.rowId }))   // the deleted ones come themselves
            all << u"membership/"_s + m.value(u"id"_s).toString();
        return all;
    }
    if (c.entity == u"membership"_s)
        return isHidden(row) ? QStringList { u"membership/"_s + c.rowId } : QStringList();
    const QVariantMap membership = ofLesson ? get(u"membership"_s, row.value(u"membership_id"_s).toString()) : QVariantMap();
    const QString student = (ofLesson ? membership : row).value(u"student_id"_s).toString();
    const bool hidden = ofLesson ? isHidden(membership) : get(u"student"_s, student).value(u"deleted"_s).toInt() != 0;
    const QStringList said = applied ? answers(c) : answersBefore;
    const bool answered = std::any_of(said.cbegin(), said.cend(), [&](const QString &one) { return !answersBefore.contains(one); });
    // A coupling is ended, not deleted: a question in it that was not known here when the student was
    if (c.entity == u"coupling"_s && answered && hidden && deletedHere(u"student"_s, student))
        return { u"text/"_s + student };
    if (row.value(u"deleted"_s).toInt() == 0)
        return !hidden ? QStringList() : QStringList { ofLesson ? u"membership/"_s + membership.value(u"id"_s).toString() : u"student/"_s + student };
    // Deleted here, and now a text comes that was not known here then: it is in no archive either.
    // Also when the student is back already: what is seen of them says nothing of this one
    const bool written = applied && (answered || has((ofLesson ? kWritten : kOwnWriting).value(c.entity))) && deletedHere(c.entity, c.rowId);
    return written && (hidden || goneWith(student, c.entity, c.rowId)) ? QStringList { c.entity + u'/' + c.rowId } : QStringList();
}

QDateTime Store::deletedAt(const QString &entity, const QString &id) const
{
    const Clock clock = clocks(entity, id).value(u"deleted"_s);
    return clock.isNull() ? QDateTime() : QDateTime::fromMSecsSinceEpoch(HybridClock::msOf(clock.time));
}

qint64 Store::lastTime() const
{
    return m_db->clock().last();
}

bool Store::rememberGoneWith(const QString &student, qint64 after)
{
    const QString key = kGoneWith + student, before = m_db->meta(key);
    return m_db->setMeta(key, (before.isEmpty() ? QString() : before + u',') + u"%1-%2"_s.arg(after).arg(lastTime()));
}

bool Store::goneWith(const QString &student, const QString &entity, const QString &id) const
{
    const qint64 time = clocks(entity, id).value(u"deleted"_s).time;
    for (const QString &span : m_db->meta(kGoneWith + student).split(u',', Qt::SkipEmptyParts))
        if (time > span.section(u'-', 0, 0).toLongLong() && time <= span.section(u'-', 1).toLongLong())
            return true;
    return false;
}

bool Store::deletedHere(const QString &entity, const QString &id) const
{
    return clocks(entity, id).value(u"deleted"_s).origin == m_db->originNumber(m_db->deviceId());
}

//! At the student, not at a lesson: an activity, a reminder, a coupling whose link still works (D-33)
bool Store::hasOwnWriting(const QString &student) const
{
    return !select(u"activity"_s, u"student_id = ?"_s, { student }, u"id LIMIT 1"_s).isEmpty()
        || !select(u"reminder"_s, u"student_id = ? AND mode = 2"_s, { student }, u"id LIMIT 1"_s).isEmpty()
        || !select(u"coupling"_s, u"student_id = ? AND (ended = '' OR share_id <> '')"_s, { student }, u"id LIMIT 1"_s).isEmpty();
}

int Store::applyRemote(const QList<Change> &changes)
{
    QList<Change> sorted = changes;
    // Older builds still write renamed fields under their old name
    for (Change &c : sorted)
        c.fields = Schema::currentFields(c.entity, c.fields);
    std::sort(sorted.begin(), sorted.end(), [](const Change &a, const Change &b) { return b.isNewerThan(a.time, a.origin); });

    int applied = 0;
    int held = 0;   // changes from a newer version this one cannot show
    QSet<QString> hidden;
    const bool history = !m_db->meta(kFirstSync).isEmpty();   // nothing of it comes back
    recountHeldBack();   // the count belongs to this version (before the new ones are logged)
    beginBatch();
    if (!m_batchOk) {
        endBatch(false);
        return -1;
    }
    bool ok = true;
    QSqlQuery seen(m_db->connection());
    seen.prepare(u"SELECT 1 FROM change_log WHERE origin = ? AND seq = ?"_s);
    for (const Change &c : std::as_const(sorted)) {
        if (c.origin.isEmpty() || c.seq <= 0)
            continue;
        const int origin = m_db->originNumber(c.origin);
        // Already known? Then nothing to do.
        seen.addBindValue(origin);
        seen.addBindValue(c.seq);
        if (seen.exec() && seen.next())
            continue;

        m_db->clock().observe(c.time);
        if (!(ok = logChange(origin, c)))
            break;
        const EntityDef *def = Schema::entity(c.entity, m_db->schemaVersion());
        if (!def || c.rowId.isEmpty()) {
            if (!def)
                ++held;
            continue;   // from a newer version: kept in the log for relaying, catchUp() after an update
        }
        for (auto it = c.fields.cbegin(); it != c.fields.cend(); ++it) {
            if (!def->hasField(it.key(), m_db->schemaVersion())) {
                ++held;   // a field of a newer version: merge() leaves it out
                break;
            }
        }
        const QStringList before = history ? QStringList() : answers(c);
        const int result = merge(def, c, origin);
        if (!(ok = result >= 0))
            break;
        applied += result;
        if (!history)
            for (const QString &one : mayBeHidden(c, result > 0, before))
                hidden.insert(one);
    }
    if (ok && !hidden.isEmpty()) {
        // Kept until the sync is done, also over one that breaks off
        for (const QString &one : m_db->meta(kMayBeHidden).split(u',', Qt::SkipEmptyParts))
            hidden.insert(one);
        ok = m_db->setMeta(kMayBeHidden, QStringList(hidden.cbegin(), hidden.cend()).join(u','));
    }
    if (ok && held > 0)
        ok = m_db->setMeta(kHeldBack, u"%1:%2"_s.arg(Schema::Version).arg(heldBack() + held));
    const bool committed = endBatch(ok);
    return ok && committed ? applied : -1;
}

void Store::beginSync()
{
    // Everything a new device gets is history, sorted out on the others long ago
    QSqlQuery q(m_db->connection());
    if (q.exec(u"SELECT 1 FROM student LIMIT 1"_s) && !q.next())
        m_db->setMeta(kFirstSync, u"1"_s);
}

QStringList Store::bringBackHidden()
{
    Transaction write(this);
    const QStringList found = m_db->meta(kMayBeHidden).split(u',', Qt::SkipEmptyParts);
    const bool history = !m_db->meta(kFirstSync).isEmpty();
    if (found.isEmpty() && !history)
        return {};
    bool ok = m_db->setMeta(kMayBeHidden, QString()) && m_db->setMeta(kFirstSync, QString());
    QStringList names, memberships;
    const QString today = Qupil::Clock::today().toString(Qt::ISODate);
    const auto asFormer = [&](const QVariantMap &m) {   // the time of the lesson may be somebody else's by now
        const QString end = m.value(u"end_date"_s).toString();
        QVariantMap fields { { u"deleted"_s, 0 } };
        if (end.isEmpty() || end > today) {
            fields.insert(u"end_date"_s, today);
            fields.insert(u"previous_name"_s, get(u"lesson"_s, m.value(u"lesson_id"_s).toString()).value(u"name"_s).toString());
        }
        ok = ok && update(u"membership"_s, m.value(u"id"_s).toString(), fields);
    };
    const auto tell = [&](const QVariantMap &s) {
        if (const QString name = (s.value(u"forename"_s).toString() + u' ' + s.value(u"surname"_s).toString()).trimmed(); !names.contains(name))
            names << name;
    };
    const auto bringBack = [&](const QString &student) {
        const QVariantMap s = get(u"student"_s, student);
        if (s.isEmpty() || s.value(u"deleted"_s).toInt() == 0)
            return;
        ok = ok && update(u"student"_s, student, { { u"deleted"_s, 0 } });
        // Also a lesson only the other device knew: a former student has no time in the timetable
        for (const QVariantMap &m : select(u"membership"_s, u"student_id = ? AND (end_date = '' OR end_date > ?)"_s, { student, today }))
            asFormer(m);
        tell(s);
    };
    // Who was deleted when this began: brought back for one reason, the others count as before
    QSet<QString> deleted;
    const auto wasDeleted = [&](const QString &student) {
        if (get(u"student"_s, student).value(u"deleted"_s).toInt() != 0)
            deleted.insert(student);
        return deleted.contains(student);
    };
    const QStringList reasons = history ? QStringList() : found;
    const auto studentOf = [&](const QString &entity, const QString &id) {
        if (entity == u"text"_s || entity == u"student"_s)
            return id;
        const QVariantMap row = get(entity, id);
        return (kWritten.contains(entity) ? get(u"membership"_s, row.value(u"membership_id"_s).toString()) : row).value(u"student_id"_s).toString();
    };
    for (const QString &one : reasons)
        wasDeleted(studentOf(one.section(u'/', 0, 0), one.section(u'/', 1)));
    for (const QString &one : reasons) {
        const QString entity = one.section(u'/', 0, 0), id = one.section(u'/', 1);
        if (entity == u"membership"_s) {
            memberships << id;
            continue;
        }
        if (entity == u"text"_s || entity == u"student"_s) {
            if (entity == u"text"_s || hasOwnWriting(id))
                bringBack(id);
            continue;
        }
        // One record of theirs with a new text: it is there again, whether the student is back or not
        const QString student = studentOf(entity, id);
        const QVariantMap row = get(entity, id);
        const bool withStudent = wasDeleted(student) || goneWith(student, entity, id);
        if (row.value(u"deleted"_s).toInt() == 0 || (!withStudent && !isHidden(get(u"membership"_s, row.value(u"membership_id"_s).toString()))))
            continue;
        ok = ok && update(entity, id, { { u"deleted"_s, 0 } });
        if (withStudent) {
            deleted.insert(student);
            bringBack(student);
            tell(get(u"student"_s, student));
        }
        if (kWritten.contains(entity))
            memberships << row.value(u"membership_id"_s).toString();
    }
    memberships.removeDuplicates();
    for (const QString &id : std::as_const(memberships)) {
        const QVariantMap m = get(u"membership"_s, id);
        const QString student = m.value(u"student_id"_s).toString();
        const bool gone = wasDeleted(student);
        if (!isHidden(m))
            continue;
        bool written = false;
        for (auto it = kWritten.cbegin(); it != kWritten.cend(); ++it)   // plans go with a lesson that ends, as always
            written = written || ((gone || it.key() != u"plan"_s)
                                  && !select(it.key(), u"deleted = 0 AND membership_id = ?"_s, { id }, u"id LIMIT 1"_s).isEmpty());
        if (!written)
            continue;
        asFormer(m);
        bringBack(student);
    }
    if (!names.isEmpty()) {   // until they were told: the sync may still fail, or Qupil be closed
        const QString before = m_db->meta(kBroughtBack);
        ok = ok && m_db->setMeta(kBroughtBack, (before.isEmpty() ? QString() : before + u'\n') + names.join(u'\n'));
    }
    return write.end(ok) ? names : QStringList();
}

QStringList Store::takeBroughtBack()
{
    Transaction write(this);
    QStringList names = m_db->meta(kBroughtBack).split(u'\n', Qt::SkipEmptyParts);
    names.removeDuplicates();
    return names.isEmpty() || !write.end(m_db->setMeta(kBroughtBack, QString())) ? QStringList() : names;
}

} // namespace Qupil
