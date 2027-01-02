// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "Store.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QScopeGuard>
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
        m_cameBack = false;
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
    if (std::exchange(m_cameBack, false))
        emit cameBack();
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
const QString kDeletedHere = u"deleted_here/"_s;   // + entity/id: the time of our deletion that came back under another id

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
    const bool ok = writeLocal(def, id, values) && showWritten(entity, id, values);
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
    const QVariantMap now = get(entity, id);
    QVariantMap changed = changes(entity, now, wanted);
    // Fields that only make sense together are one change with one time: the last one counts as a
    // whole, on every device, instead of a day of one and an hour of the other
    for (const QStringList &group : Schema::together(entity))
        if (std::any_of(group.cbegin(), group.cend(), [&changed](const QString &f) { return changed.contains(f); }))
            for (const QString &f : group)
                if (!changed.contains(f))
                    changed.insert(f, now.value(f));
    for (const QString &field : changed.keys())
        for (const QString &f : Schema::saysToo(entity, field))
            if (!changed.contains(f))
                changed.insert(f, now.value(f));
    bool ok = m_batchOk ? changed.isEmpty() || writeLocal(def, id, changed) : fail(u"transaction was not started"_s);
    // Given to somebody else, there again (undone), or what was written at a lesson: a plan may be left there
    static const QStringList belongs { u"student_id"_s, u"lent_to"_s, u"event_id"_s, u"deleted"_s };
    if (ok && !changed.isEmpty() && (now.contains(u"membership_id"_s) || std::any_of(belongs.cbegin(), belongs.cend(), [&changed](const QString &f) { return changed.contains(f); }))) {
        QVariantMap row = now;
        row.insert(changed);
        ok = row.value(u"deleted"_s).toInt() != 0 || showWritten(entity, id, row);
    }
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
    return markDeleted(entity, id, 1);
}

bool Store::removeWhole(const QString &entity, const QString &id)
{
    return markDeleted(entity, id, Whole);
}

//! Deleted already, it stays as it is: why it was deleted is said once
bool Store::markDeleted(const QString &entity, const QString &id, int how)
{
    return get(entity, id).value(u"deleted"_s).toInt() != 0 || update(entity, id, { { u"deleted"_s, how } });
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
    // The one way out for changes: a number that has left this device is never given out again, also when
    // an older data file is put back (Database::belongTo). What cannot be noted stays here
    // (isSettled: of data whose id was changed meanwhile nothing goes out either)
    if (!out.isEmpty() && (!m_db->isSettled() || (origin == m_db->deviceId() && !m_db->noteSent(out.constLast().seq, out.constLast().time)))) {
        qWarning("The numbers of the changes could not be noted: nothing is sent");
        return {};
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
    // Our own deletion once more, under the id of a device set up from our backup (Database::giveNewDeviceId):
    // the greater id counts as everywhere, but it was still deleted here
    if (const Clock gone = before.value(u"deleted"_s); newer.value(u"deleted"_s).toInt() != 0 && gone.time == c.time && isFromHere(gone)
        && get(c.entity, c.rowId).value(u"deleted"_s).toInt() != 0 && !m_db->setMeta(kDeletedHere + c.entity + u'/' + c.rowId, QString::number(c.time)))
        return -1;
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
const QString kTakenOver = u"taken_over/"_s;       // + plan: the time it was removed at
const QString kViewsOutdated = u"views_outdated"_s;   // something is there again that nobody is told of
const QString kEventsBack = u"events_back"_s;      // the same for events
const QString kGoneWith = u"gone_with/"_s;         // + student: "after-until,…", the times of each deletion here
//! Records at a lesson membership, and at the student
const QStringList kOfLesson { u"note"_s, u"piece"_s, u"task"_s, u"plan"_s };
const QStringList kOfStudent { u"activity"_s, u"reminder"_s, u"coupling"_s };
//! An event with its programme
const QStringList kOfEvent { u"event"_s, u"event_item"_s, u"external_piece"_s };
}

bool Store::isHidden(const QVariantMap &membership) const
{
    return !membership.isEmpty()
        && (membership.value(u"deleted"_s).toInt() != 0
            || get(u"student"_s, membership.value(u"student_id"_s).toString()).value(u"deleted"_s).toInt() != 0);
}

//! The record of this change, or whose it is, is deleted. Nearly always nobody is: one look, before
//! anything is read (60,000 changes at once)
bool Store::ofSomebodyDeleted(const Change &c) const
{
    QString sql;
    QVariant id = c.rowId;
    if (c.entity == u"student"_s)
        sql = u"SELECT 1 FROM student WHERE id = ? AND deleted <> 0"_s;
    else if (c.entity == u"membership"_s)
        sql = u"SELECT 1 FROM membership c LEFT JOIN student s ON s.id = c.student_id WHERE c.id = ? AND (c.deleted <> 0 OR s.deleted <> 0)"_s;
    else if (kOfLesson.contains(c.entity))
        sql = u"SELECT 1 FROM %1 c JOIN membership m ON m.id = c.membership_id LEFT JOIN student s ON s.id = m.student_id "
              u"WHERE c.id = ? AND (c.deleted <> 0 OR m.deleted <> 0 OR s.deleted <> 0)"_s.arg(c.entity);
    else if (kOfStudent.contains(c.entity))
        sql = u"SELECT 1 FROM %1 c LEFT JOIN student s ON s.id = c.student_id WHERE c.id = ? AND (c.deleted <> 0 OR s.deleted <> 0)"_s.arg(c.entity);
    else if (c.entity == u"library_item"_s && !c.fields.value(u"lent_to"_s).toString().isEmpty()) {
        sql = u"SELECT 1 FROM student WHERE id = ? AND deleted <> 0"_s;
        id = c.fields.value(u"lent_to"_s);
    } else if (c.entity == u"event_item"_s) {
        sql = u"SELECT 1 FROM event_item c LEFT JOIN event e ON e.id = c.event_id LEFT JOIN piece p ON p.id = c.piece_id "
              u"WHERE c.id = ? AND (e.deleted <> 0 OR p.deleted <> 0)"_s;
    } else if (kOfEvent.contains(c.entity)) {
        sql = u"SELECT 1 FROM event WHERE id = ? AND deleted <> 0"_s;
        id = eventOf(c.entity, c.rowId);
    } else {
        return false;
    }
    QSqlQuery q(m_db->connection());
    q.prepare(sql);
    q.addBindValue(id);
    return q.exec() && q.next();
}

//! The event of a programme's item or of what a guest plays; empty while the item is not here yet
QString Store::eventOf(const QString &entity, const QString &id) const
{
    if (entity == u"event"_s)
        return id;
    QSqlQuery q(m_db->connection());
    q.prepare(u"SELECT event_id FROM event_item WHERE %1 = ? ORDER BY deleted LIMIT 1"_s.arg(entity == u"event_item"_s ? u"id"_s : u"external_id"_s));
    q.addBindValue(id);
    return q.exec() && q.next() ? q.value(0).toString() : QString();
}

//! What the archive would show of the fields this change speaks of. Of a question its id, wherever it
//! is, of an answer what the archive says: read or sent again they are nothing new
QStringList Store::shownInArchive(const Change &c) const
{
    QStringList out;
    const QStringList fields = Schema::archived(c.entity);
    if (std::none_of(fields.cbegin(), fields.cend(), [&c](const QString &f) { return c.fields.contains(f); }) || !ofSomebodyDeleted(c))
        return out;
    const QVariantMap row = get(c.entity, c.rowId);
    for (const QString &field : fields) {
        const QString value = row.value(field).toString();
        if (c.entity == u"student"_s && field.startsWith(u"rental"_s)) {
            // Shown only of an instrument that is rented; rented once more, what was there is shown again
            const bool said = std::any_of(fields.cbegin(), fields.cend(), [&c](const QString &f) { return f.startsWith(u"rental"_s) && c.fields.contains(f); });
            if (said && field != u"rental"_s && !value.isEmpty() && row.value(u"rental"_s).toInt() == 1)
                out << field + u'=' + value;
            continue;
        }
        if (!c.fields.contains(field) || value.isEmpty())
            continue;
        if (field == u"feedback"_s) {
            const QJsonObject o = QJsonDocument::fromJson(value.toUtf8()).object();
            for (const QString &said : { u"practiced"_s, u"works"_s })
                if (o.value(said).toInt() > 0)
                    out << u"%1=%2"_s.arg(said).arg(o.value(said).toInt());
            if (o.value(u"done"_s).toBool())
                out << u"done"_s;
        } else if (c.entity == u"task"_s && (field == u"date"_s || field == u"since"_s)) {
            // The day it was given: the next lesson moves the task on, and that is no news
            const QString since = row.value(u"since"_s).toString();
            out << u"given="_s + (since.isEmpty() ? row.value(u"date"_s).toString() : since);
        } else if (c.entity == u"event_item"_s && field == u"position"_s) {
            // What is played after what; other numbers for the same order are nothing new
            QStringList order;
            for (const QVariantMap &item : select(c.entity, u"deleted = 0 AND event_id = ?"_s, { row.value(u"event_id"_s) }, u"position, id"_s))
                order << item.value(u"id"_s).toString();
            out << u"order="_s + order.join(u' ');
        } else if (field == u"questions"_s) {
            for (const QVariantMap &one : select(c.entity, u"student_id = ?"_s, { row.value(u"student_id"_s) }))
                for (const QJsonValue &q : QJsonDocument::fromJson(one.value(field).toString().toUtf8()).array())
                    out << q.toObject().value(u"id"_s).toString();
        } else {
            out << field + u'=' + value;
        }
    }
    return out;
}

//! Whose the reminder of this change is: a student, a lesson, or "" (everybody's)
QString Store::reminderOf(const Change &c) const
{
    const QVariantMap row = get(c.entity, c.rowId);
    const int mode = row.value(u"mode"_s).toInt();
    return mode == 2 ? row.value(u"student_id"_s).toString() : mode == 3 ? row.value(u"lesson_id"_s).toString() : QString();
}

//! In applyRemote: c was merged; what of it could be seen nowhere now
QStringList Store::mayBeHidden(const Change &c, bool applied, const QStringList &before, const QString &ownerBefore) const
{
    if (Schema::archived(c.entity).isEmpty() || !ofSomebodyDeleted(c))
        return {};
    const QStringList after = applied ? shownInArchive(c) : before;
    const bool news = std::any_of(after.cbegin(), after.cend(), [&](const QString &one) { return !before.contains(one); });
    const QVariantMap row = get(c.entity, c.rowId);
    const bool deleted = row.value(u"deleted"_s).toInt() != 0;
    // A reminder that went with its student or lesson, and is somebody else's now: it stays, they do
    // not. With a new text also without its lesson, which has no archive
    if (!ownerBefore.isEmpty() && (reminderOf(c) != ownerBefore || (news && row.value(u"mode"_s).toInt() == 3)))
        return { u"moved/"_s + c.rowId };
    if (c.entity == u"student"_s) {
        // Deleted here, and now something comes that was not known here then
        QStringList all { (news && deletedHere(c.entity, c.rowId) ? u"text/"_s : u"student/"_s) + c.rowId };
        for (const QVariantMap &m : select(u"membership"_s, u"student_id = ?"_s, { c.rowId }))   // the deleted ones come themselves
            all << u"membership/"_s + m.value(u"id"_s).toString();
        return all;
    }
    if (kOfEvent.contains(c.entity)) {
        // The programme stays under its deleted event, so what is new there is looked for where the event
        // was deleted. (By an older Qupil, that takes the programme out with it: deleted is deleted, OP-119)
        const QString event = eventOf(c.entity, c.rowId);
        QStringList all;
        if (news && get(u"event"_s, event).value(u"deleted"_s).toInt() == Whole && deletedHere(u"event"_s, event))
            all << u"late/"_s + c.entity + u':' + c.rowId;
        // A piece put in a programme whose student was deleted here: their archive does not say that they
        // play. (Not when an item only names another player's copy now, or has an external_id: that is
        // keepProgrammes, on a device where somebody was deleted)
        if (c.entity == u"event_item"_s && news && c.fields.contains(u"event_id"_s) && row.value(u"external_id"_s).toString().isEmpty() && playedByADeletedStudent(row))
            all << u"plays/"_s + c.rowId;
        return all;
    }
    if (c.entity == u"library_item"_s) {
        return news ? QStringList { u"student/"_s + row.value(u"lent_to"_s).toString() } : QStringList();   // when it is still lent then
    }
    const bool ofLesson = kOfLesson.contains(c.entity);
    const QVariantMap membership = ofLesson ? get(u"membership"_s, row.value(u"membership_id"_s).toString()) : c.entity == u"membership"_s ? row : QVariantMap();
    const QString student = (membership.isEmpty() ? row : membership).value(u"student_id"_s).toString();
    const bool hidden = !membership.isEmpty() ? isHidden(membership) : get(u"student"_s, student).value(u"deleted"_s).toInt() != 0;
    // A coupling is ended, not deleted
    if (c.entity == u"coupling"_s && news && hidden && deletedHere(u"student"_s, student))
        return { u"text/"_s + student };
    // Deleted here, and now something comes that was not known here then: it is in no archive either.
    // Also when the student is back already: what is seen of them says nothing of this one
    const bool lost = news && deleted && deletedHere(c.entity, c.rowId);
    if (c.entity == u"membership"_s) {
        // A lesson that began, unknown here then: also with nothing written in it yet
        if (news && !deleted && hidden && deletedHere(u"student"_s, student))
            return { u"lesson/"_s + c.rowId };
        const bool withStudent = lost && (get(u"student"_s, student).value(u"deleted"_s).toInt() != 0 || goneWith(student, c.entity, c.rowId));
        return withStudent ? QStringList { u"lesson/"_s + c.rowId } : hidden ? QStringList { u"membership/"_s + c.rowId } : QStringList();
    }
    if (!deleted)
        return !hidden ? QStringList() : QStringList { ofLesson ? u"membership/"_s + membership.value(u"id"_s).toString() : u"student/"_s + student };
    // A plan taken over with another day over there: what it says is in the note
    const bool point = std::any_of(after.cbegin(), after.cend(), [&](const QString &one) { return one.startsWith(u"content="_s) && !before.contains(one); });
    return lost && (hidden || goneWith(student, c.entity, c.rowId) || (point && wasTakenOver(c.entity, c.rowId))) ? QStringList { c.entity + u'/' + c.rowId } : QStringList();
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

bool Store::rememberTakenOver(const QString &plan)
{
    return m_db->setMeta(kTakenOver + plan, QString::number(clocks(u"plan"_s, plan).value(u"deleted"_s).time));
}

bool Store::wasTakenOver(const QString &entity, const QString &id) const
{
    return entity == u"plan"_s && m_db->meta(kTakenOver + id) == QString::number(clocks(entity, id).value(u"deleted"_s).time);
}

bool Store::playedByADeletedStudent(const QVariantMap &item) const
{
    const QString piece = item.value(u"piece_id"_s).toString();
    const QVariantMap p = get(u"piece"_s, piece);
    const QString student = get(u"membership"_s, p.value(u"membership_id"_s).toString()).value(u"student_id"_s).toString();
    return p.value(u"deleted"_s).toInt() != 0 && deletedHere(u"piece"_s, piece) && goneWith(student, u"piece"_s, piece);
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
    const Clock gone = clocks(entity, id).value(u"deleted"_s);
    return isFromHere(gone) || (!gone.isNull() && m_db->meta(kDeletedHere + entity + u'/' + id) == QString::number(gone.time));
}

//! At the student, not at a lesson: an activity, a reminder, lent music, a coupling whose link still
//! works (D-33)
bool Store::hasOwnWriting(const QString &student) const
{
    return !select(u"activity"_s, u"student_id = ?"_s, { student }, u"id LIMIT 1"_s).isEmpty()
        || !select(u"reminder"_s, u"student_id = ? AND mode = 2"_s, { student }, u"id LIMIT 1"_s).isEmpty()
        || !select(u"library_item"_s, u"lent_to = ?"_s, { student }, u"id LIMIT 1"_s).isEmpty()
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
    recountHeldBack();   // the count belongs to this version (before the new ones are logged)
    beginBatch();
    if (!m_batchOk) {
        endBatch(false);
        return -1;
    }
    // What a new device gets first is history: of it only comes back who was written about or deleted here
    // meanwhile, after a first sync that broke off. (Asked in the transaction: a save it waited for counts)
    const bool first = !m_db->meta(kFirstSync).isEmpty(), history = first && !hasWritten();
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
        const QStringList before = history ? QStringList() : shownInArchive(c);
        QString owner = history || c.entity != u"reminder"_s ? QString() : reminderOf(c);
        if (!owner.isEmpty() && !goneWith(owner, c.entity, c.rowId))
            owner.clear();
        const int result = merge(def, c, origin);
        if (!(ok = result >= 0))
            break;
        applied += result;
        if (!history)
            for (const QString &one : mayBeHidden(c, result > 0, before, owner))
                if (!first || isAboutWrittenHere(one))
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

//! Of this device, also from before a backup was loaded (Database::resetDeviceId)
bool Store::isFromHere(const Clock &c) const
{
    if (c.isNull() || c.origin == m_db->originNumber(m_db->deviceId()))
        return !c.isNull();
    const QStringList before = m_db->meta(u"device_ids_before"_s).split(u',', Qt::SkipEmptyParts);
    return std::any_of(before.cbegin(), before.cend(), [&](const QString &one) {
        return c.time <= one.section(u':', 1).toLongLong() && m_db->originNumber(one.section(u':', 0, 0)) == c.origin;
    });
}

//! Has anything been written or deleted here? (Settings and instruments are there from the start)
bool Store::hasWritten() const
{
    QSqlQuery q(m_db->connection());
    if (!q.exec(u"SELECT MIN(time), origin FROM field_clock WHERE entity NOT IN ('setting', 'instrument') GROUP BY origin"_s))
        return true;   // in doubt it is looked at
    while (q.next())
        if (isFromHere(Clock { q.value(0).toLongLong(), q.value(1).toInt() }))
            return true;
    return false;
}

bool Store::writtenHere(const QString &entity, const QString &id) const
{
    const QHash<QString, Clock> all = clocks(entity, id);
    return std::any_of(all.cbegin(), all.cend(), [this](const Clock &c) { return isFromHere(c); });
}

//! Changed here after it was deleted elsewhere: who deleted it cannot have known. (Only what the archive
//! would show, as on the device that deleted it. Emptied, or changed and changed back, may count, too: what
//! the other one knew when it deleted them cannot be told here, and rather once too often than something
//! written that nobody sees)
bool Store::wroteAfterDeletion(const QString &entity, const QString &id) const
{
    const QHash<QString, Clock> all = clocks(entity, id);
    const Clock gone = all.value(u"deleted"_s);
    if (deletedHere(entity, id))
        return false;
    Change later { {}, 0, gone.time, entity, id, {} };
    for (auto it = all.cbegin(); it != all.cend(); ++it)
        if (it.value().time > gone.time && isFromHere(it.value()))
            later.fields.insert(it.key(), {});
    return !shownInArchive(later).isEmpty();
}

//! A reason of mayBeHidden: about a student or lesson of whom something was written or deleted here? (The
//! other reasons ask themselves)
bool Store::isAboutWrittenHere(const QString &reason) const
{
    const QString entity = reason.section(u'/', 0, 0), id = reason.section(u'/', 1);
    const bool ofLesson = entity == u"membership"_s;
    if (entity != u"student"_s && !ofLesson)
        return true;
    const auto any = [this](const QString &what, const QString &where, const QString &of) {
        const QList<QVariantMap> all = select(what, where, { of });
        return std::any_of(all.cbegin(), all.cend(), [&](const QVariantMap &row) { return writtenHere(what, row.value(u"id"_s).toString()); });
    };
    if (writtenHere(entity, id))
        return true;
    if (ofLesson)
        return writtenHere(u"student"_s, get(entity, id).value(u"student_id"_s).toString())
            || std::any_of(kOfLesson.cbegin(), kOfLesson.cend(), [&](const QString &what) { return any(what, u"membership_id = ?"_s, id); });
    return any(u"activity"_s, u"student_id = ?"_s, id) || any(u"reminder"_s, u"student_id = ?"_s, id)
        || any(u"library_item"_s, u"lent_to = ?"_s, id) || any(u"coupling"_s, u"student_id = ?"_s, id);
}

void Store::beginSync()
{
    // Everything a new device gets is history, sorted out on the others long ago
    // (settings and instruments are there before anybody has written anything)
    for (const EntityDef &def : Schema::entities()) {
        if (def.name == u"setting"_s || def.name == u"instrument"_s || !Schema::entity(def.name, m_db->schemaVersion()))
            continue;
        QSqlQuery q(m_db->connection());
        if (!q.exec(u"SELECT 1 FROM %1 LIMIT 1"_s.arg(def.name)) || q.next())
            return;
    }
    m_db->setMeta(kFirstSync, u"1"_s);
}

QStringList Store::bringBackHidden()
{
    Transaction write(this);
    const QStringList found = m_db->meta(kMayBeHidden).split(u',', Qt::SkipEmptyParts);
    const bool history = !m_db->meta(kFirstSync).isEmpty();
    if (found.isEmpty() && !history)
        return {};
    const bool ok = m_db->setMeta(kMayBeHidden, QString()) && m_db->setMeta(kFirstSync, QString());
    const std::optional<QStringList> back = ok ? bringBack(found, false) : std::nullopt;
    return write.end(back.has_value()) ? *back : QStringList();
}

/*!
    Nothing that is written here disappears under somebody nobody sees: when the student, their lesson or the
    event was deleted on another device while a window was open, they are there again with it. One place for
    all that is saved, in the transaction of the save (S1, review round 9 of PR #33)
*/
bool Store::showWritten(const QString &entity, const QString &id, const QVariantMap &fields)
{
    static const QStringList ofStudent { u"activity"_s, u"reminder"_s, u"library_item"_s, u"coupling"_s };
    const auto isGone = [this](const QString &what, const QString &of) { return !of.isEmpty() && get(what, of).value(u"deleted"_s).toInt() != 0; };
    if (m_bringingBack)
        return true;
    QString reason;
    if (kOfLesson.contains(entity)) {
        const QString m = fields.value(u"membership_id"_s).toString();
        if (!m.isEmpty() && isHidden(get(u"membership"_s, m)))
            reason = u"membership/"_s + m;
    } else if (entity == u"membership"_s) {
        if (isGone(u"student"_s, fields.value(u"student_id"_s).toString()))
            reason = u"lesson/"_s + id;
    } else if (entity == u"event_item"_s) {
        if (isGone(u"event"_s, fields.value(u"event_id"_s).toString()))
            reason = u"event/"_s + fields.value(u"event_id"_s).toString();
    } else if (ofStudent.contains(entity)) {
        const QString student = fields.value(entity == u"library_item"_s ? u"lent_to"_s : u"student_id"_s).toString();
        if (isGone(u"student"_s, student))
            reason = u"student/"_s + student;
    }
    if (reason.isEmpty())
        return true;
    const std::optional<QStringList> back = bringBack({ reason }, true);
    m_cameBack = m_cameBack || (back && !back->isEmpty());
    return back.has_value();
}

//! Brings back what the \a reasons of mayBeHidden are about, who it is is told once (takeBroughtBack).
//! \a own: written here just now. Names of students and titles of events; nothing: it failed
std::optional<QStringList> Store::bringBack(const QStringList &found, bool own)
{
    Transaction write(this);
    const auto inside = qScopeGuard([this] { m_bringingBack = false; });
    m_bringingBack = true;
    bool ok = true;
    QStringList names, told, memberships;   // told: with the id, two may have one name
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
        const QString name = (s.value(u"forename"_s).toString() + u' ' + s.value(u"surname"_s).toString()).trimmed();
        if (const QString line = s.value(u"id"_s).toString() + u'\t' + name; !told.contains(line)) {
            told << line;
            names << name;
        }
    };
    const auto studentBack = [&](const QString &student) {
        const QVariantMap s = get(u"student"_s, student);
        if (s.isEmpty() || s.value(u"deleted"_s).toInt() == 0)
            return;
        ok = ok && update(u"student"_s, student, { { u"deleted"_s, 0 } });
        // Also a lesson only the other device knew: a former student has no time in the timetable
        for (const QVariantMap &m : select(u"membership"_s, u"student_id = ? AND (end_date = '' OR end_date > ?)"_s, { student, today }))
            asFormer(m);
        tell(s);
    };
    QStringList events, toldEvents;
    bool changed = false;
    const auto eventBack = [&](const QString &id) {
        ok = ok && update(u"event"_s, id, { { u"deleted"_s, 0 } });   // its programme stayed under it (removeWhole)
        events << get(u"event"_s, id).value(u"title"_s).toString();
        toldEvents << id + u'\t' + events.last();
    };
    const auto isThere = [&](const QString &entity, const QString &id) { const QVariantMap r = get(entity, id); return !r.isEmpty() && r.value(u"deleted"_s).toInt() == 0; };
    // Who was deleted when this began: brought back for one reason, the others count as before
    QSet<QString> deleted;
    const auto wasDeleted = [&](const QString &student) {
        if (get(u"student"_s, student).value(u"deleted"_s).toInt() != 0)
            deleted.insert(student);
        return deleted.contains(student);
    };
    // A reason says what was new when it came. The sync may have brought the deletion of just that after it:
    // each one asks once more whether it is still this device that deleted (deletedHere)
    QStringList reasons = found;
    for (QString &one : reasons)   // still in the programme when the sync is done: then it is about the piece
        if (one.startsWith(u"plays/"_s)) {
            const QVariantMap item = get(u"event_item"_s, one.section(u'/', 1));
            const QString event = item.value(u"event_id"_s).toString();   // deleted here it comes back as well, for the same item
            one = item.value(u"deleted"_s).toInt() == 0 && playedByADeletedStudent(item) && (isThere(u"event"_s, event) || deletedHere(u"event"_s, event)) ? u"piece/"_s + item.value(u"piece_id"_s).toString() : QString();
        }
    reasons.removeAll(QString());
    reasons.removeDuplicates();
    const auto studentOf = [&](const QString &entity, const QString &id) {
        if (entity == u"text"_s || entity == u"student"_s)
            return id;
        const QVariantMap row = get(entity == u"lesson"_s ? u"membership"_s : entity == u"moved"_s ? u"reminder"_s : entity, id);
        return (kOfLesson.contains(entity) ? get(u"membership"_s, row.value(u"membership_id"_s).toString()) : row).value(u"student_id"_s).toString();
    };
    for (const QString &one : reasons)
        wasDeleted(studentOf(one.section(u'/', 0, 0), one.section(u'/', 1)));
    for (const QString &one : reasons) {
        const QString entity = one.section(u'/', 0, 0), id = one.section(u'/', 1);
        if (entity == u"membership"_s) {
            memberships << id;
            continue;
        }
        if (entity == u"moved"_s) {   // unless it was deleted over there afterwards, or is theirs again
            const QVariantMap r = get(u"reminder"_s, id);
            const bool ofStudent = r.value(u"mode"_s).toInt() == 2;
            if (r.value(u"deleted"_s).toInt() != 0 && deletedHere(u"reminder"_s, id)
                && !(ofStudent && goneWith(r.value(u"student_id"_s).toString(), u"reminder"_s, id))) {
                ok = ok && update(u"reminder"_s, id, { { u"deleted"_s, 0 } });
                changed = true;
                if (ofStudent)
                    studentBack(r.value(u"student_id"_s).toString());
            }
            continue;
        }
        if (entity == u"text"_s || entity == u"student"_s) {
            if (entity == u"text"_s ? deletedHere(u"student"_s, id) : hasOwnWriting(id) || wroteAfterDeletion(u"student"_s, id))
                studentBack(id);
            continue;
        }
        if (entity == u"event"_s) {   // showWritten
            if (!isThere(entity, id))
                eventBack(id);
            continue;
        }
        if (entity == u"late"_s) {   // unless it was taken out over there afterwards, or the event deleted there
            const QString what = id.section(u':', 0, 0), row = id.section(u':', 1), event = eventOf(what, row);
            const QString external = get(what, row).value(u"external_id"_s).toString();
            const bool shown = what == u"event"_s || (isThere(what, row) && (external.isEmpty() || isThere(u"external_piece"_s, external)));
            if (shown && get(u"event"_s, event).value(u"deleted"_s).toInt() == Whole && deletedHere(u"event"_s, event))
                eventBack(event);
            continue;
        }
        if (entity == u"lesson"_s) {   // its days, name or end
            const QVariantMap m = get(u"membership"_s, id);
            if (!isHidden(m) || (m.value(u"deleted"_s).toInt() != 0 && !deletedHere(u"membership"_s, id)))
                continue;
            asFormer(m);
            studentBack(m.value(u"student_id"_s).toString());
            tell(get(u"student"_s, m.value(u"student_id"_s).toString()));
            continue;
        }
        // One record of theirs with something new: it is there again, whether the student is back or not
        const QString student = studentOf(entity, id);
        const QVariantMap row = get(entity, id);
        const bool withStudent = wasDeleted(student) || goneWith(student, entity, id);
        if (row.value(u"deleted"_s).toInt() == 0 || !deletedHere(entity, id) || (!withStudent && !wasTakenOver(entity, id) && !isHidden(get(u"membership"_s, row.value(u"membership_id"_s).toString()))))
            continue;
        ok = ok && update(entity, id, { { u"deleted"_s, 0 } });
        changed = true;
        if (withStudent) {
            deleted.insert(student);
            studentBack(student);
            tell(get(u"student"_s, student));
        }
        if (kOfLesson.contains(entity))
            memberships << row.value(u"membership_id"_s).toString();
    }
    memberships.removeDuplicates();
    for (const QString &id : std::as_const(memberships)) {
        const QVariantMap m = get(u"membership"_s, id);
        const QString student = m.value(u"student_id"_s).toString();
        const bool gone = wasDeleted(student);
        if (!isHidden(m))
            continue;
        // A lesson begun here, of somebody deleted elsewhere: who deleted them did not know it, it would be gone as well
        bool written = gone && m.value(u"deleted"_s).toInt() == 0 && writtenHere(u"membership"_s, id);
        for (const QString &one : kOfLesson)   // plans go with a lesson that ends, as always
            written = written || ((gone || own || one != u"plan"_s)
                                  && !select(one, u"deleted = 0 AND membership_id = ?"_s, { id }, u"id LIMIT 1"_s).isEmpty());
        if (!written)
            continue;
        asFormer(m);
        changed = true;
        studentBack(student);
    }
    if (!names.isEmpty()) {   // until they were told: the sync may still fail, or Qupil be closed
        const QString before = m_db->meta(kBroughtBack);
        ok = ok && m_db->setMeta(kBroughtBack, (before.isEmpty() ? QString() : before + u'\n') + told.join(u'\n'));
    }
    if (!events.isEmpty()) {
        const QString before = m_db->meta(kEventsBack);
        ok = ok && m_db->setMeta(kEventsBack, (before.isEmpty() ? QString() : before + u'\n') + toldEvents.join(u'\n'));
    }
    if (changed || !names.isEmpty() || !events.isEmpty())
        ok = ok && m_db->setMeta(kViewsOutdated, u"1"_s);
    return write.end(ok) ? std::optional(names + events) : std::nullopt;
}

bool Store::takeViewsOutdated()
{
    return !m_db->meta(kViewsOutdated).isEmpty() && m_db->setMeta(kViewsOutdated, QString());
}

QStringList Store::takeBroughtBack(bool events)
{
    const QString key = events ? kEventsBack : kBroughtBack;
    Transaction write(this);
    QStringList names = m_db->meta(key).split(u'\n', Qt::SkipEmptyParts);
    names.removeDuplicates();   // (with their id)
    for (QString &one : names)
        one = one.section(u'\t', -1);
    return names.isEmpty() || !write.end(m_db->setMeta(key, QString())) ? QStringList() : names;
}

} // namespace Qupil
