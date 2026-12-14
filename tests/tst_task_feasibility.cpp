// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Feasibility test for the additive way ("Weg B") of "Aufgaben, Stunde,
// Verlauf": schema 8 and a newer schema side by side, import of the beta tasks
// with their old clocks, a device 35 days offline, lesson closes and the two
// student booklet files. Synthetic data only; no Nextcloud, no real data.
//
// The old build is simulated: a schema 8 database in this process uses the real
// Store/Database code with the version-aware lookups, not an old binary.

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>
#include <QTimeZone>
#include <QUuid>

#include <algorithm>

#include "Database.h"
#include "Ids.h"
#include "Schema.h"
#include "Store.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace Qupil {
//! Test-only access to Database::openInternal(); no product path can reach it.
class DatabaseTestAccess
{
public:
    static bool openTarget(Database &db, const QString &path, int target, bool approved, QString *error)
    {
        return db.openInternal(path, target, approved, error);
    }
};
} // namespace Qupil

namespace {

constexpr int kV8 = 8;
constexpr int kV9 = 9;

QString dbPath(const QTemporaryDir &dir, const QString &name)
{
    return dir.filePath(name);
}

bool openV8(Database &db, const QString &path, QString *error = nullptr)
{
    return db.open(path, error);
}

bool openV9(Database &db, const QString &path, QString *error = nullptr)
{
    return DatabaseTestAccess::openTarget(db, path, kV9, true, error);
}

//! Sync both ways until neither side has something new (Nextcloud/WLAN deliver here).
void syncBoth(Store &a, Store &b)
{
    for (int round = 0; round < 3; ++round) {
        const QList<Change> fromA = a.changesSince(b.versionVector());
        const QList<Change> fromB = b.changesSince(a.versionVector());
        if (fromA.isEmpty() && fromB.isEmpty())
            break;
        b.applyRemote(fromA);
        a.applyRemote(fromB);
    }
}

void syncThree(Store &a, Store &b, Store &c)
{
    syncBoth(a, b);
    syncBoth(b, c);
    syncBoth(a, b);
    syncBoth(b, c);
}

//! A student, one lesson and the membership (the old task hangs on the membership).
QString seedStudent(Store &store, QString *membershipId, QString *lessonId = nullptr)
{
    const QString student = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s },
                                                        { u"forename"_s, u"Lena"_s } });
    const QString lesson = store.create(u"lesson"_s, { { u"name"_s, u"Einzelunterricht"_s },
                                                       { u"kind"_s, 1 } });
    const QString membership = store.create(u"membership"_s, { { u"lesson_id"_s, lesson },
                                                                { u"student_id"_s, student },
                                                                { u"start_date"_s, u"2026-09-01"_s } });
    if (membershipId)
        *membershipId = membership;
    if (lessonId)
        *lessonId = lesson;
    return student;
}

QString seedTask(Store &store, const QString &membershipId, const QString &title, const QString &hints)
{
    return store.create(u"task"_s, { { u"membership_id"_s, membershipId },
                                     { u"title"_s, title },
                                     { u"hints"_s, hints },
                                     { u"date"_s, u"2026-12-14"_s },
                                     { u"since"_s, u"2026-12-07"_s },
                                     { u"kind"_s, 0 },
                                     { u"position"_s, 0 } });
}

//! Move the hybrid clock ahead, so test writes have a clear order.
void tick(Database &db, qint64 ms)
{
    db.clock().observe(db.clock().now() + ms);
}

//! Deterministic ids of the derived records (UUIDv5, same on every device).
QUuid derivationNamespace()
{
    static const QUuid ns = QUuid::fromString(u"2f0c9a52-6f1e-5a4b-9d0e-7c3b5a1f8e21"_s);
    return ns;
}

QString derivedTaskId(const QString &oldTaskId)
{
    return QUuid::createUuidV5(derivationNamespace(), u"task:"_s + oldTaskId).toString(QUuid::WithoutBraces);
}

QString derivedPointId(const QString &oldTaskId, int line)
{
    return QUuid::createUuidV5(derivationNamespace(), u"point:"_s + oldTaskId + u":"_s + QString::number(line))
        .toString(QUuid::WithoutBraces);
}

// ------------------------------------------------------------------ import of beta tasks

struct ImportOutcome
{
    bool ok = true;
    int created = 0;
    int updated = 0;
    int skipped = 0;
    int conflicts = 0;
    QString error;
};

/*!
    The prototype of Regel C: a beta task becomes a practice_task and one
    task_point per hint line, with the clocks of the fields they come from.
    Re-import is allowed while the new task/point was not edited; a newer local
    edit wins and the old change becomes a hint (counted as a conflict).
*/
class BetaImporter
{
public:
    explicit BetaImporter(Store &store)
        : m_store(store)
    {
    }

    ImportOutcome import(const QString &oldTaskId)
    {
        ImportOutcome out;
        const QVariantMap old = m_store.get(u"task"_s, oldTaskId);
        if (old.isEmpty() || old.value(u"deleted"_s).toInt() != 0) {
            out.ok = false;
            out.error = u"the old task %1 does not exist"_s.arg(oldTaskId);
            return out;
        }
        const QString membershipId = old.value(u"membership_id"_s).toString();
        const QVariantMap membership = m_store.get(u"membership"_s, membershipId);
        const QString studentId = membership.value(u"student_id"_s).toString();

        const QHash<QString, Store::Stamp> oldStamps = m_store.fieldStamps(u"task"_s, oldTaskId);
        const Store::Stamp record = oldStamps.value(QString());
        const auto stamp = [&](const QString &field) { return oldStamps.value(field, record); };
        QHash<QString, Store::Stamp> membershipStamps = m_store.fieldStamps(u"membership"_s, membershipId);
        const Store::Stamp membershipStamp = membershipStamps.value(QString(), record);

        struct Mapping
        {
            const char *from;
            const char *to;
        };
        static const Mapping mapping[] = { { "membership_id", "membership_id" }, { "title", "title" },
                                           { "hints", "hints" },           { "date", "date" },
                                           { "since", "since" },           { "closed", "closed" },
                                           { "kind", "kind" },             { "position", "position" } };
        QVariantMap values;
        QHash<QString, Store::Stamp> stamps;
        values.insert(u"source_task_id"_s, oldTaskId);
        stamps.insert(u"source_task_id"_s, record);
        values.insert(u"student_id"_s, studentId);
        stamps.insert(u"student_id"_s, membershipStamp);
        for (const Mapping &m : mapping) {
            const QString from = QString::fromLatin1(m.from);
            const QString to = QString::fromLatin1(m.to);
            values.insert(to, old.value(from));
            stamps.insert(to, stamp(from));
        }
        stamps.insert(QString(), record);   // the old record clock

        QStringList lines = old.value(u"hints"_s).toString().split(u'\n');
        lines.removeAll(QString());
        const QString taskId = derivedTaskId(oldTaskId);
        const QVariantMap current = m_store.get(u"practice_task"_s, taskId);
        const QJsonObject baseline = loadBaseline(taskId);
        const bool recordEdited = !current.isEmpty()
                                  && (current.value(u"edited"_s).toInt() != 0
                                      || baselineEdited(current, baseline)
                                      || (!baseline.contains(u"values"_s)
                                          && editedSince(m_store, u"practice_task"_s, taskId, stamps)));

        if (current.isEmpty()) {
            if (!m_store.writeDerived(u"practice_task"_s, taskId, values, stamps, &out.error)) {
                out.ok = false;
                return out;
            }
            ++out.created;
        } else {
            bool same = true;
            for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
                if (current.value(it.key()) != it.value()) {
                    same = false;
                    break;
                }
            }
            if (same) {
                ++out.skipped;
            } else if (recordEdited) {
                ++out.conflicts;
                ++out.skipped;
            } else {
                const QVariantMap changed = changedValues(current, values);
                if (!m_store.writeDerived(u"practice_task"_s, taskId, changed, stamps, &out.error)) {
                    out.ok = false;
                    return out;
                }
                ++out.updated;
            }
        }

        // Hint lines become points: stable id per line, removal is a tombstone.
        QSet<int> used;
        for (int line = 0; line < lines.size(); ++line) {
            used.insert(line);
            const QString pointId = derivedPointId(oldTaskId, line);
            const QVariantMap pointValues { { u"task_id"_s, taskId }, { u"text"_s, lines.at(line) },
                                            { u"position"_s, line }, { u"done"_s, 0 } };
            QHash<QString, Store::Stamp> pointStamps = stamps;
            pointStamps.insert(u"task_id"_s, record);
            const QVariantMap point = m_store.get(u"task_point"_s, pointId);
            if (point.isEmpty()) {
                if (!m_store.writeDerived(u"task_point"_s, pointId, pointValues, pointStamps, &out.error)) {
                    out.ok = false;
                    return out;
                }
            } else if (point.value(u"text"_s).toString() != lines.at(line)
                       || point.value(u"position"_s).toInt() != line) {
                if (pointEdited(point, baseline, line, m_store, pointId, stamps)) {
                    ++out.conflicts;
                    continue;
                }
                QVariantMap changed { { u"text"_s, lines.at(line) }, { u"position"_s, line } };
                if (!m_store.writeDerived(u"task_point"_s, pointId, changed, pointStamps, &out.error)) {
                    out.ok = false;
                    return out;
                }
            }
        }
        // Lines that are gone: tombstone with the clock of the hints field.
        for (int line = 0; line < 100; ++line) {
            if (used.contains(line))
                continue;
            const QString pointId = derivedPointId(oldTaskId, line);
            const QVariantMap point = m_store.get(u"task_point"_s, pointId);
            if (point.isEmpty())
                continue;
            if (point.value(u"deleted"_s).toInt() != 0)
                continue;
            if (pointEdited(point, baseline, line, m_store, pointId, stamps)) {
                ++out.conflicts;
                continue;
            }
            QHash<QString, Store::Stamp> pointStamps = stamps;
            pointStamps.insert(u"task_id"_s, record);
            if (!m_store.writeDerived(u"task_point"_s, pointId, { { u"deleted"_s, 1 } }, pointStamps,
                                      &out.error)) {
                out.ok = false;
                return out;
            }
        }
        // Remember what this device imported: the next import can tell a local
        // edit from an old-task change without trusting the clocks alone.
        if (out.conflicts == 0)
            saveBaseline(taskId, values, lines);
        return out;
    }

private:
    static QString baselineKey(const QString &taskId)
    {
        return u"feasibility_import:"_s + taskId;
    }

    QJsonObject loadBaseline(const QString &taskId) const
    {
        return QJsonDocument::fromJson(
                   m_store.database()->meta(baselineKey(taskId)).toUtf8())
            .object();
    }

    void saveBaseline(const QString &taskId, const QVariantMap &values, const QStringList &lines)
    {
        QJsonObject points;
        for (int line = 0; line < lines.size(); ++line)
            points.insert(QString::number(line), lines.at(line));
        const QJsonObject baseline { { u"values"_s, QJsonObject::fromVariantMap(values) },
                                     { u"points"_s, points } };
        m_store.database()->setMeta(baselineKey(taskId),
                                    QString::fromUtf8(QJsonDocument(baseline).toJson(QJsonDocument::Compact)));
    }

    static bool baselineEdited(const QVariantMap &current, const QJsonObject &baseline)
    {
        const QJsonObject values = baseline.value(u"values"_s).toObject();
        if (values.isEmpty())
            return false;
        for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
            if (current.value(it.key()) != it.value().toVariant())
                return true;
        }
        return false;
    }

    static bool pointEdited(const QVariantMap &point, const QJsonObject &baseline, int line, Store &store,
                            const QString &pointId, const QHash<QString, Store::Stamp> &stamps)
    {
        const QJsonObject points = baseline.value(u"points"_s).toObject();
        if (points.contains(QString::number(line)))
            return point.value(u"text"_s).toString() != points.value(QString::number(line)).toString();
        return editedPoint(store, pointId, stamps);
    }

    static QVariantMap changedValues(const QVariantMap &current, const QVariantMap &wanted)
    {
        QVariantMap changed;
        for (auto it = wanted.cbegin(); it != wanted.cend(); ++it) {
            if (current.value(it.key()) != it.value())
                changed.insert(it.key(), it.value());
        }
        return changed;
    }

    //! Without a baseline: a local edit after the import is newer than the old clock.
    static bool editedSince(Store &store, const QString &entity, const QString &id,
                            const QHash<QString, Store::Stamp> &source)
    {
        const QHash<QString, Store::Stamp> now = store.fieldStamps(entity, id);
        for (auto it = now.cbegin(); it != now.cend(); ++it) {
            if (it.key().isEmpty())
                continue;
            const Store::Stamp from = source.value(it.key(), source.value(QString()));
            if (it.value().time > from.time)
                return true;
        }
        return false;
    }

    static bool editedPoint(Store &store, const QString &pointId, const QHash<QString, Store::Stamp> &source)
    {
        const QHash<QString, Store::Stamp> now = store.fieldStamps(u"task_point"_s, pointId);
        const Store::Stamp from = source.value(QString());
        for (auto it = now.cbegin(); it != now.cend(); ++it) {
            if (!it.key().isEmpty() && it.value().time > from.time)
                return true;
        }
        return false;
    }

    Store &m_store;
};

// ------------------------------------------------------------------ lesson entries and closes

enum CloseKind
{
    Close = 0,        // normal close of the lesson
    Correction = 1,   // corrects an earlier close, same round
    Selection = 2,    // the teacher resolved two concurrent closes
    Assignment = 3,   // a new explicit assignment (new round, text may be unchanged)
};

QString isoOf(qint64 ms)
{
    return QDateTime::fromMSecsSinceEpoch(ms, QTimeZone::UTC).toString(Qt::ISODate);
}

QString createEntry(Store &store, const QString &studentId, const QString &membershipId, const QString &date)
{
    return store.create(u"lesson_entry"_s, { { u"student_id"_s, studentId },
                                             { u"membership_id"_s, membershipId },
                                             { u"date"_s, date },
                                             { u"title"_s, u"Einzelunterricht"_s } });
}

QString closeEntry(Store &store, const QString &entryId, const QStringList &predecessors, int kind,
                   const QString &publicState, const QString &internalState, qint64 ms)
{
    QJsonArray preds;
    for (const QString &p : predecessors)
        preds.append(p);
    return store.create(u"lesson_close"_s,
                        { { u"entry_id"_s, entryId },
                          { u"predecessors"_s,
                            QString::fromUtf8(QJsonDocument(preds).toJson(QJsonDocument::Compact)) },
                          { u"kind"_s, kind },
                          { u"public_state"_s, publicState },
                          { u"internal_state"_s, internalState },
                          { u"closed_at"_s, isoOf(ms) },
                          { u"closed_ms"_s, ms },
                          { u"device"_s, store.database()->deviceId() } });
}

QStringList predecessorsOf(const QVariantMap &close)
{
    QStringList out;
    for (const QJsonValue &v : QJsonDocument::fromJson(close.value(u"predecessors"_s).toString().toUtf8()).array())
        out << v.toString();
    return out;
}

QList<QVariantMap> closesOf(Store &store, const QString &entryId)
{
    return store.select(u"lesson_close"_s, u"entry_id = ?"_s, { entryId }, u"closed_ms, id"_s);
}

//! Closes nothing else names as its predecessor: the end of each chain.
QStringList headsOf(Store &store, const QString &entryId)
{
    const QList<QVariantMap> closes = closesOf(store, entryId);
    QSet<QString> named;
    for (const QVariantMap &c : closes)
        for (const QString &p : predecessorsOf(c))
            named.insert(p);
    QStringList heads;
    for (const QVariantMap &c : closes) {
        if (c.value(u"deleted"_s).toInt() == 0 && !named.contains(c.value(u"id"_s).toString()))
            heads << c.value(u"id"_s).toString();
    }
    return heads;
}

QSet<QString> ancestorsOf(const QHash<QString, QVariantMap> &byId, const QString &id)
{
    QSet<QString> out;
    QStringList todo { id };
    while (!todo.isEmpty()) {
        const QString current = todo.takeFirst();
        if (out.contains(current) || !byId.contains(current))
            continue;
        out.insert(current);
        todo += predecessorsOf(byId.value(current));
    }
    return out;
}

/*!
    The last undisputed published state: with one chain end it is that close;
    with two concurrent closes it is their last common ancestor (never one of
    the two silently). Empty if there is none.
*/
QString publishedCloseId(Store &store, const QString &entryId)
{
    const QStringList heads = headsOf(store, entryId);
    if (heads.isEmpty())
        return {};
    if (heads.size() == 1)
        return heads.first();
    QHash<QString, QVariantMap> byId;
    for (const QVariantMap &c : closesOf(store, entryId))
        byId.insert(c.value(u"id"_s).toString(), c);
    QSet<QString> common = ancestorsOf(byId, heads.first());
    for (int i = 1; i < heads.size(); ++i)
        common.intersect(ancestorsOf(byId, heads.at(i)));
    common.remove(QString());
    QString best;
    qint64 bestMs = -1;
    for (const QString &id : common) {
        const qint64 ms = byId.value(id).value(u"closed_ms"_s).toLongLong();
        if (ms > bestMs) {
            bestMs = ms;
            best = id;
        }
    }
    return best;
}

//! The round of the published student state: a correction keeps the round.
QString roundCloseId(Store &store, const QString &entryId)
{
    QString current = publishedCloseId(store, entryId);
    QHash<QString, QVariantMap> byId;
    for (const QVariantMap &c : closesOf(store, entryId))
        byId.insert(c.value(u"id"_s).toString(), c);
    while (!current.isEmpty()) {
        const QVariantMap close = byId.value(current);
        if (close.value(u"kind"_s).toInt() != Correction)
            return current;
        const QStringList preds = predecessorsOf(close);
        current = preds.isEmpty() ? QString() : preds.first();
    }
    return {};
}

// ------------------------------------------------------------------ student booklet

QJsonObject bookletFormat1(Store &store, const QString &studentId)
{
    QJsonArray tasks;
    for (const QVariantMap &t : store.select(u"practice_task"_s, u"student_id = ? AND private = 0"_s, { studentId },
                                             u"position, title"_s)) {
        tasks.append(QJsonObject { { u"id"_s, t.value(u"id"_s).toString() },
                                   { u"title"_s, t.value(u"title"_s).toString() },
                                   { u"hints"_s,
                                     QJsonArray::fromStringList(t.value(u"hints"_s).toString().split(u'\n')) },
                                   { u"kind"_s, t.value(u"kind"_s).toInt() == 1 ? u"todo"_s : u"practice"_s },
                                   { u"date"_s, t.value(u"date"_s).toString() },
                                   { u"since"_s, t.value(u"since"_s).toString() } });
    }
    return QJsonObject { { u"format"_s, 1 }, { u"tasks"_s, tasks } };
}

QJsonObject bookletFormat2(Store &store, const QString &studentId)
{
    QJsonArray tasks;
    for (const QVariantMap &t : store.select(u"practice_task"_s, u"student_id = ? AND private = 0"_s, { studentId },
                                             u"position, title"_s)) {
        QJsonArray points;
        for (const QVariantMap &p : store.select(u"task_point"_s, u"task_id = ? AND private = 0"_s,
                                                 { t.value(u"id"_s).toString() }, u"position, id"_s)) {
            points.append(QJsonObject { { u"text"_s, p.value(u"text"_s).toString() },
                                        { u"done"_s, p.value(u"done"_s).toInt() != 0 } });
        }
        tasks.append(QJsonObject { { u"id"_s, t.value(u"id"_s).toString() },
                                   { u"title"_s, t.value(u"title"_s).toString() },
                                   { u"points"_s, points },
                                   { u"kind"_s, t.value(u"kind"_s).toInt() == 1 ? u"todo"_s : u"practice"_s },
                                   { u"date"_s, t.value(u"date"_s).toString() },
                                   { u"since"_s, t.value(u"since"_s).toString() } });
    }
    return QJsonObject { { u"format"_s, 2 }, { u"tasks"_s, tasks } };
}

// ------------------------------------------------------------------ feedback rounds

struct Feedback
{
    QString device;
    qint64 at = 0;        // ms, when the student app wrote it
    QString roundId;      // empty: an old app that knows no rounds
    bool done = false;
};

enum class FeedbackTarget
{
    CurrentRound,
    Unattributed,   // kept raw, must not change the current round
};

FeedbackTarget targetOf(const Feedback &feedback, const QString &currentRound, qint64 roundClosedMs)
{
    if (!feedback.roundId.isEmpty())
        return feedback.roundId == currentRound ? FeedbackTarget::CurrentRound : FeedbackTarget::Unattributed;
    // Old app: only a feedback written after the current close can belong to it.
    return feedback.at >= roundClosedMs ? FeedbackTarget::CurrentRound : FeedbackTarget::Unattributed;
}

// ------------------------------------------------------------------ release gate (Regel B)

struct DeviceInfo
{
    QString id;
    int schema = 0;
    bool removed = false;
    int lastSeenDays = 0;
};

//! New tasks only when every known, not removed device understands the new schema.
bool tasksV2Ready(const QList<DeviceInfo> &devices, int required = kV9)
{
    for (const DeviceInfo &d : devices)
        if (!d.removed && d.schema < required)
            return false;
    return true;
}

//! Writes a field clock directly, to build a defined old state for the tests.
bool setStamp(Database &db, const QString &entity, const QString &id, const QString &field, qint64 time,
              const QString &origin)
{
    QSqlQuery q(db.connection());
    q.prepare(u"INSERT INTO field_clock (entity, row_id, field, time, origin) VALUES (?, ?, ?, ?, ?) "
              u"ON CONFLICT(entity, row_id, field) DO UPDATE SET time = excluded.time, origin = excluded.origin"_s);
    q.addBindValue(entity);
    q.addBindValue(id);
    q.addBindValue(field);
    q.addBindValue(time);
    q.addBindValue(db.originNumber(origin));
    return q.exec();
}

//! Gives a database a fixed device id (the tie-break in the tests needs a known order).
bool pinDeviceId(const QString &path, const QString &id)
{
    Database db;
    QString error;
    if (!openV9(db, path, &error))
        return false;
    const bool ok = db.setMeta(u"device_id"_s, id);
    db.close();
    return ok;
}

} // namespace

class TestTaskFeasibility : public QObject
{
    Q_OBJECT

private slots:
    // A – schema 8 and a newer schema side by side
    void aOldDeviceHoldsRelaysAndCatchesUpNewEntities();
    void aOldDeviceHoldsUnknownFieldThenCatchesUp();
    void aV9ArchiveFieldsStayOutsideNormalCatchUp();
    void aOutOfOrderReceptionConverges();

    // B – import of the beta tasks
    void bImportUsesDeterministicIdsAndOldClocks();
    void bIndependentImportConverges();
    void bThreeDevicesConverge();
    void bHintLinesInsertRemoveReorderDuplicates();
    void bLaterOldChangeAfterNewEditIsNotOverwritten();
    void bLaterOldChangeAfterImportIsCaughtUp();
    void bEqualClockDifferentOriginCanDiverge();
    void bHistoricalClockDoesNotRewindLocalClock();

    // C – weeks offline
    void cThirtyFiveDaysOfflineKeepsNotesPlansAndLog();
    void cNoAutomaticReleaseAfterThirtyDays();
    void cRemovedDeviceReturningDoesNotOverwrite();

    // D – lessons and the close chain
    void dTwoLessonsSameStudentSameDay();
    void dIndependentEntriesForSameAppointment();
    void dConcurrentClosesKeepBothAndPublishedStaysUndisputed();
    void dCorrectionKeepsOriginalAndRound();
    void dExplicitSelectionResolves();

    // E – student booklet and rounds
    void eBothBookletFormatsWithoutPrivateData();
    void eRoundsAndLateFeedback();
};

// ================================================================== A

void TestTaskFeasibility::aOldDeviceHoldsRelaysAndCatchesUpNewEntities()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dbPath(dir, u"a1.db"_s);
    const QString newTask = derivedTaskId(u"0190a0b0-1111-7000-8000-000000000001"_s);
    QString membership;
    {
        Database db;
        QString error;
        QVERIFY2(openV8(db, path, &error), qPrintable(error));
        Store store(&db);
        QVERIFY(!seedStudent(store, &membership).isEmpty());

        // The new device wrote a record this schema does not know.
        const Change change { u"device-new"_s, 1, db.clock().now() + 1000, u"practice_task"_s, newTask,
                              { { u"student_id"_s, u"s1"_s },
                                { u"membership_id"_s, membership },
                                { u"source_task_id"_s, u"old-1"_s },
                                { u"title"_s, u"Tonleiter"_s },
                                { u"hints"_s, u"a\nb"_s },
                                { u"deleted"_s, 0 } } };
        QCOMPARE(store.applyRemote({ change }), 0);   // held, not applied
        store.recountHeldBack();
        QCOMPARE(store.heldBack(), 1);
        const QList<Change> relayed = store.changesSince({});
        QVERIFY(std::any_of(relayed.cbegin(), relayed.cend(), [&](const Change &c) {
            return c.entity == u"practice_task"_s && c.rowId == newTask;
        }));
    }

    Database db;
    QString error;
    QVERIFY2(openV9(db, path, &error), qPrintable(error));
    Store store(&db);
    QCOMPARE(store.catchUp(), 1);
    const QVariantMap task = store.get(u"practice_task"_s, newTask);
    QCOMPARE(task.value(u"title"_s).toString(), u"Tonleiter"_s);
    QCOMPARE(task.value(u"hints"_s).toString(), u"a\nb"_s);
    QCOMPARE(store.catchUp(), 0);   // once
    QVERIFY(!store.get(u"student"_s, store.select(u"student"_s).value(0).value(u"id"_s).toString()).isEmpty());
}

void TestTaskFeasibility::aOldDeviceHoldsUnknownFieldThenCatchesUp()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dbPath(dir, u"a2.db"_s);
    QString lesson;
    {
        Database db;
        QString error;
        QVERIFY2(openV8(db, path, &error), qPrintable(error));
        Store store(&db);
        QString membership;
        QVERIFY(!seedStudent(store, &membership, &lesson).isEmpty());
        const Change change { u"device-new"_s, 1, db.clock().now() + 1000, u"lesson"_s, lesson,
                              { { u"name"_s, u"Neuer Name"_s }, { u"tasks_enabled"_s, 1 } } };
        QCOMPARE(store.applyRemote({ change }), 1);   // the known field is applied
        QCOMPARE(store.get(u"lesson"_s, lesson).value(u"name"_s).toString(), u"Neuer Name"_s);
        QVERIFY(!store.get(u"lesson"_s, lesson).contains(u"tasks_enabled"_s));
    }

    Database db;
    QString error;
    QVERIFY2(openV9(db, path, &error), qPrintable(error));
    Store store(&db);
    QCOMPARE(store.catchUp(), 1);
    QCOMPARE(store.get(u"lesson"_s, lesson).value(u"tasks_enabled"_s).toInt(), 1);
}

void TestTaskFeasibility::aV9ArchiveFieldsStayOutsideNormalCatchUp()
{
    // Finding: the V9 archive fields are not part of the entity definitions, so
    // the normal Store::catchUp() does not apply them even after the update.
    // V9 has its own path for them; Weg B must not build new fields this way.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dbPath(dir, u"a3.db"_s);
    const QString archiveId = u"0190a0b0-2222-7000-8000-000000000001"_s;
    {
        Database db;
        QString error;
        QVERIFY2(openV8(db, path, &error), qPrintable(error));
        Store store(&db);
        QVERIFY(!store.create(u"student_archive"_s, { { u"id"_s, archiveId },
                                                      { u"surname"_s, u"Alt"_s },
                                                      { u"forename"_s, u"Anna"_s } })
                     .isEmpty());
        const Change change { u"device-new"_s, 1, db.clock().now() + 1000, u"student_archive"_s, archiveId,
                              { { u"internal_content"_s, u"<p>intern</p>"_s }, { u"format_version"_s, 2 } } };
        QCOMPARE(store.applyRemote({ change }), 0);
    }

    Database db;
    QString error;
    QVERIFY2(openV9(db, path, &error), qPrintable(error));
    Store store(&db);
    QCOMPARE(store.catchUp(), 0);
    QCOMPARE(store.get(u"student_archive"_s, archiveId).value(u"internal_content"_s).toString(), QString());
    const QList<Change> stillThere = store.changesSince({});
    QVERIFY(std::any_of(stillThere.cbegin(), stillThere.cend(),
                        [](const Change &c) { return c.fields.contains(u"internal_content"_s); }));
}

void TestTaskFeasibility::aOutOfOrderReceptionConverges()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"a4a.db"_s);
    const QString pathB = dbPath(dir, u"a4b.db"_s);
    const QString pathC = dbPath(dir, u"a4c.db"_s);
    QString membership;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        QVERIFY(!seedStudent(sa, &membership).isEmpty());
        QVERIFY(!seedTask(sa, membership, u"Ordnung"_s, u"a"_s).isEmpty());
    }
    Database a;
    Database b;
    Database c;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    QVERIFY2(openV9(c, pathC, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    Store sc(&c);
    const QList<Change> changes = sa.changesSince({});
    QVERIFY(changes.size() >= 4);
    QList<Change> reversed = changes;
    std::reverse(reversed.begin(), reversed.end());
    QVERIFY(sb.applyRemote(reversed) >= 0);   // newest first
    QVERIFY(sc.applyRemote(changes) >= 0);    // oldest first
    QCOMPARE(sb.select(u"student"_s).size(), sc.select(u"student"_s).size());
    QCOMPARE(sb.select(u"task"_s).size(), sc.select(u"task"_s).size());
    QCOMPARE(sb.versionVector(), sc.versionVector());
}

// ================================================================== B

void TestTaskFeasibility::bImportUsesDeterministicIdsAndOldClocks()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"b1.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    QVERIFY(!seedStudent(store, &membership).isEmpty());
    const QString oldTask = seedTask(store, membership, u"Tonleiter"_s, u"a\nb"_s);
    const QHash<QString, Store::Stamp> before = store.fieldStamps(u"task"_s, oldTask);

    BetaImporter importer(store);
    const ImportOutcome first = importer.import(oldTask);
    QVERIFY2(first.ok, qPrintable(first.error));
    QCOMPARE(first.created, 1);
    QCOMPARE(first.conflicts, 0);

    const QString newTask = derivedTaskId(oldTask);
    QCOMPARE(store.get(u"practice_task"_s, newTask).value(u"title"_s).toString(), u"Tonleiter"_s);
    const QHash<QString, Store::Stamp> after = store.fieldStamps(u"practice_task"_s, newTask);
    // Fields of a freshly created record have no own clock: the record clock covers them.
    const Store::Stamp titleBefore = before.value(u"title"_s, before.value(QString()));
    const Store::Stamp hintsBefore = before.value(u"hints"_s, before.value(QString()));
    QCOMPARE(after.value(u"title"_s).time, titleBefore.time);
    QCOMPARE(after.value(u"title"_s).origin, titleBefore.origin);
    QCOMPARE(after.value(u"hints"_s).time, hintsBefore.time);
    QCOMPARE(after.value(u"hints"_s).origin, hintsBefore.origin);

    const QList<QVariantMap> points = store.select(u"task_point"_s, u"task_id = ?"_s, { newTask }, u"position"_s);
    QCOMPARE(points.size(), 2);
    QCOMPARE(points.at(0).value(u"id"_s).toString(), derivedPointId(oldTask, 0));
    QCOMPARE(points.at(1).value(u"id"_s).toString(), derivedPointId(oldTask, 1));

    const ImportOutcome second = importer.import(oldTask);
    QVERIFY2(second.ok, qPrintable(second.error));
    QCOMPARE(second.skipped, 1);
    QCOMPARE(second.created, 0);
    QCOMPARE(store.select(u"practice_task"_s).size(), 1);
    QCOMPARE(store.select(u"task_point"_s).size(), 2);
}

void TestTaskFeasibility::bIndependentImportConverges()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"b2a.db"_s);
    const QString pathB = dbPath(dir, u"b2b.db"_s);
    QString membership;
    QString oldTask;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        QVERIFY(!seedStudent(sa, &membership).isEmpty());
        oldTask = seedTask(sa, membership, u"Tonleiter"_s, u"a\nb"_s);
    }
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);
    QCOMPARE(sb.get(u"task"_s, oldTask).value(u"title"_s).toString(), u"Tonleiter"_s);

    BetaImporter ia(sa);
    BetaImporter ib(sb);
    QVERIFY2(ia.import(oldTask).ok, "import A");
    QVERIFY2(ib.import(oldTask).ok, "import B");
    syncBoth(sa, sb);

    const QString newTask = derivedTaskId(oldTask);
    QCOMPARE(sa.select(u"practice_task"_s).size(), 1);
    QCOMPARE(sb.select(u"practice_task"_s).size(), 1);
    QCOMPARE(sa.get(u"practice_task"_s, newTask).value(u"title"_s).toString(),
             sb.get(u"practice_task"_s, newTask).value(u"title"_s).toString());
    QCOMPARE(sa.select(u"task_point"_s).size(), 2);
    QCOMPARE(sb.select(u"task_point"_s).size(), 2);
}

void TestTaskFeasibility::bThreeDevicesConverge()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"b2c-a.db"_s);
    const QString pathB = dbPath(dir, u"b2c-b.db"_s);
    const QString pathC = dbPath(dir, u"b2c-c.db"_s);
    QString membership;
    QString oldTask;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        QVERIFY(!seedStudent(sa, &membership).isEmpty());
        oldTask = seedTask(sa, membership, u"Tonleiter"_s, u"a\nb"_s);
    }
    Database a;
    Database b;
    Database c;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    QVERIFY2(openV9(c, pathC, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    Store sc(&c);
    syncThree(sa, sb, sc);
    BetaImporter ia(sa);
    BetaImporter ib(sb);
    BetaImporter ic(sc);
    QVERIFY2(ia.import(oldTask).ok, "A import");
    QVERIFY2(ib.import(oldTask).ok, "B import");
    QVERIFY2(ic.import(oldTask).ok, "C import");
    syncThree(sa, sb, sc);

    const QString newTask = derivedTaskId(oldTask);
    for (Store *store : { &sa, &sb, &sc }) {
        QCOMPARE(store->select(u"practice_task"_s).size(), 1);
        QCOMPARE(store->select(u"task_point"_s).size(), 2);
        QCOMPARE(store->get(u"practice_task"_s, newTask).value(u"title"_s).toString(), u"Tonleiter"_s);
    }
    // A repeated import on one device does not create a second copy.
    QCOMPARE(ia.import(oldTask).skipped, 1);
    QCOMPARE(sa.select(u"task_point"_s).size(), 2);
}

void TestTaskFeasibility::bHintLinesInsertRemoveReorderDuplicates()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"b3.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    QVERIFY(!seedStudent(store, &membership).isEmpty());
    const QString oldTask = seedTask(store, membership, u"Tonleiter"_s, u"a\nb"_s);
    BetaImporter importer(store);
    QVERIFY2(importer.import(oldTask).ok, "first import");

    // Insert at the top: all lines keep their clock, the ids follow the line number.
    QVERIFY(store.update(u"task"_s, oldTask, { { u"hints"_s, u"x\na\nb"_s } }));
    ImportOutcome outcome = importer.import(oldTask);
    QVERIFY2(outcome.ok, qPrintable(outcome.error));
    QCOMPARE(outcome.conflicts, 0);
    QCOMPARE(store.select(u"task_point"_s, u"task_id = ?"_s, { derivedTaskId(oldTask) }, u"position"_s).size(), 3);
    QCOMPARE(store.get(u"task_point"_s, derivedPointId(oldTask, 0)).value(u"text"_s).toString(), u"x"_s);

    // Remove the last line: a tombstone, not a hole.
    QVERIFY(store.update(u"task"_s, oldTask, { { u"hints"_s, u"x\na"_s } }));
    QVERIFY2(importer.import(oldTask).ok, "remove");
    QCOMPARE(store.get(u"task_point"_s, derivedPointId(oldTask, 2)).value(u"deleted"_s).toInt(), 1);
    QCOMPARE(store.select(u"task_point"_s, u"task_id = ?"_s, { derivedTaskId(oldTask) }).size(), 2);

    // Reorder: the line number keeps the id, the text follows the line.
    QVERIFY(store.update(u"task"_s, oldTask, { { u"hints"_s, u"a\nx"_s } }));
    QVERIFY2(importer.import(oldTask).ok, "reorder");
    QCOMPARE(store.get(u"task_point"_s, derivedPointId(oldTask, 0)).value(u"text"_s).toString(), u"a"_s);
    QCOMPARE(store.get(u"task_point"_s, derivedPointId(oldTask, 1)).value(u"text"_s).toString(), u"x"_s);

    // Identical texts at two lines are two points with two ids.
    QVERIFY(store.update(u"task"_s, oldTask, { { u"hints"_s, u"a\na"_s } }));
    QVERIFY2(importer.import(oldTask).ok, "duplicates");
    QCOMPARE(store.select(u"task_point"_s, u"task_id = ?"_s, { derivedTaskId(oldTask) }).size(), 2);
    QCOMPARE(store.get(u"task_point"_s, derivedPointId(oldTask, 0)).value(u"text"_s).toString(), u"a"_s);
    QCOMPARE(store.get(u"task_point"_s, derivedPointId(oldTask, 1)).value(u"text"_s).toString(), u"a"_s);
    QVERIFY(derivedPointId(oldTask, 0) != derivedPointId(oldTask, 1));
}

void TestTaskFeasibility::bLaterOldChangeAfterNewEditIsNotOverwritten()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"b4a.db"_s);
    const QString pathB = dbPath(dir, u"b4b.db"_s);
    QString membership;
    QString oldTask;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        QVERIFY(!seedStudent(sa, &membership).isEmpty());
        oldTask = seedTask(sa, membership, u"Tonleiter"_s, u"a"_s);
    }
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);
    BetaImporter ia(sa);
    BetaImporter ib(sb);
    QVERIFY2(ia.import(oldTask).ok, "A import");
    syncBoth(sa, sb);
    const QString newTask = derivedTaskId(oldTask);
    QVERIFY(sb.update(u"practice_task"_s, newTask,
                      { { u"title"_s, u"neu bearbeitet"_s }, { u"edited"_s, 1 } }));

    // The old device changes the task afterwards; the new task was edited.
    QVERIFY(sa.update(u"task"_s, oldTask, { { u"title"_s, u"alte Aenderung"_s } }));
    syncBoth(sa, sb);
    const ImportOutcome outcome = ib.import(oldTask);
    QVERIFY2(outcome.ok, qPrintable(outcome.error));
    QCOMPARE(outcome.conflicts, 1);
    QCOMPARE(sb.get(u"practice_task"_s, newTask).value(u"title"_s).toString(), u"neu bearbeitet"_s);
}

void TestTaskFeasibility::bLaterOldChangeAfterImportIsCaughtUp()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"b5.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    QVERIFY(!seedStudent(store, &membership).isEmpty());
    const QString oldTask = seedTask(store, membership, u"Tonleiter"_s, u"a"_s);
    BetaImporter importer(store);
    QVERIFY2(importer.import(oldTask).ok, "import");
    QVERIFY(store.update(u"task"_s, oldTask, { { u"title"_s, u"nachgezogen"_s } }));
    const ImportOutcome outcome = importer.import(oldTask);
    QVERIFY2(outcome.ok, qPrintable(outcome.error));
    QCOMPARE(outcome.updated, 1);
    QCOMPARE(outcome.conflicts, 0);
    QCOMPARE(store.get(u"practice_task"_s, derivedTaskId(oldTask)).value(u"title"_s).toString(),
             u"nachgezogen"_s);
}

void TestTaskFeasibility::bEqualClockDifferentOriginCanDiverge()
{
    // Counterexample to "the derived result equals what today's sync would do":
    // the old task carries the original device as tie-break; a derived copy can
    // only carry the importing device. At the same clock the winners differ.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"b6a.db"_s);
    const QString pathB = dbPath(dir, u"b6b.db"_s);
    QString membership;
    QString oldTask;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        QVERIFY(!seedStudent(sa, &membership).isEmpty());
        oldTask = seedTask(sa, membership, u"Tonleiter"_s, u"gleich"_s);
    }
    // Fixed device ids: the derived tie-break must have a known order (A < B).
    QVERIFY(pinDeviceId(pathA, u"00000000-0000-7000-8000-00000000000a"_s));
    QVERIFY(pinDeviceId(pathB, u"00000000-0000-7000-8000-00000000000b"_s));
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);   // both know the same student, lesson and old task
    // Two original devices wrote the same field at the same clock, with different
    // values, while the task was not yet derived.
    const qint64 clock = a.clock().now() + 60'000;
    a.clock().observe(clock);
    b.clock().observe(clock);
    QCOMPARE(sa.applyRemote({ { u"device-old-z"_s, 1, clock, u"task"_s, oldTask,
                                { { u"hints"_s, u"Z-Wert"_s } } } }), 1);
    QCOMPARE(sb.applyRemote({ { u"device-old-y"_s, 1, clock, u"task"_s, oldTask,
                                { { u"hints"_s, u"Y-Wert"_s } } } }), 1);

    BetaImporter ia(sa);
    BetaImporter ib(sb);
    QVERIFY2(ia.import(oldTask).ok, "A import");
    QVERIFY2(ib.import(oldTask).ok, "B import");
    syncBoth(sa, sb);

    const QString newTask = derivedTaskId(oldTask);
    QCOMPARE(sa.get(u"task"_s, oldTask).value(u"hints"_s).toString(), u"Z-Wert"_s);
    QCOMPARE(sb.get(u"task"_s, oldTask).value(u"hints"_s).toString(), u"Z-Wert"_s);
    // The derived field keeps the original device as its local clock (z / y), but
    // the change that travels is logged under the importing device (A / B). A
    // receiver compares its local stamp with the change origin, so the two derived
    // copies do not even converge: A keeps Z, B keeps Y, while the old task
    // converges to Z on both. This is the counterexample.
    QCOMPARE(sa.get(u"practice_task"_s, newTask).value(u"hints"_s).toString(), u"Z-Wert"_s);
    QCOMPARE(sb.get(u"practice_task"_s, newTask).value(u"hints"_s).toString(), u"Y-Wert"_s);
}

void TestTaskFeasibility::bHistoricalClockDoesNotRewindLocalClock()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"b7.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    QVERIFY(!seedStudent(store, &membership).isEmpty());
    const QString oldTask = seedTask(store, membership, u"alt"_s, u"a"_s);
    const qint64 before = db.clock().now();
    tick(db, 5'000);
    const qint64 now = db.clock().now();
    // Give the old task a clock far in the past.
    QVERIFY(setStamp(db, u"task"_s, oldTask, u"title"_s, before - 86'400'000, u"device-old"_s));
    BetaImporter importer(store);
    QVERIFY2(importer.import(oldTask).ok, "import");
    QVERIFY(db.clock().now() >= now);
    QVERIFY(db.clock().now() >= now);
    QCOMPARE(store.fieldStamps(u"practice_task"_s, derivedTaskId(oldTask)).value(u"title"_s).time,
             before - 86'400'000);
}

// ================================================================== C

void TestTaskFeasibility::cThirtyFiveDaysOfflineKeepsNotesPlansAndLog()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"c1a.db"_s);
    const QString pathB = dbPath(dir, u"c1b.db"_s);
    QString membership;
    QString student;
    QString oldTask;
    QString note;
    QString plan;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        student = seedStudent(sa, &membership);
        oldTask = seedTask(sa, membership, u"Tonleiter"_s, u"a"_s);
        note = sa.create(u"note"_s, { { u"membership_id"_s, membership }, { u"date"_s, u"2026-12-01"_s },
                                       { u"content"_s, u"alt"_s } });
        plan = sa.create(u"plan"_s, { { u"membership_id"_s, membership }, { u"date"_s, u"2026-12-15"_s },
                                       { u"content"_s, u"alt"_s } });
    }
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);
    BetaImporter ia(sa);
    BetaImporter ib(sb);
    QVERIFY2(ia.import(oldTask).ok, "import A");
    syncBoth(sa, sb);
    const QString newTask = derivedTaskId(oldTask);

    // A is offline for 35 days and keeps working.
    QVERIFY(sa.update(u"note"_s, note, { { u"content"_s, u"offline-Notiz"_s } }));
    QVERIFY(sa.update(u"plan"_s, plan, { { u"content"_s, u"offline-Plan"_s } }));
    QVERIFY(sa.update(u"practice_task"_s, newTask,
                      { { u"title"_s, u"offline-Aufgabe"_s }, { u"edited"_s, 1 } }));

    // B gets the update in between and closes a lesson.
    tick(b, 35LL * 24 * 60 * 60 * 1000);
    QVERIFY(sb.update(u"note"_s, note, { { u"group_key"_s, u"neu"_s } }));
    QVERIFY(sb.update(u"task"_s, oldTask, { { u"title"_s, u"am-Laptop"_s } }));
    const ImportOutcome onB = ib.import(oldTask);
    QVERIFY2(onB.ok, qPrintable(onB.error));
    // B does not know A's offline edit yet (the edited flag arrives with the sync),
    // so the import itself cannot see a conflict.
    QCOMPARE(onB.conflicts, 0);
    const QString deviceA = sa.database()->deviceId();
    const QList<Change> localLogBefore = sa.changesOf(deviceA, 0);

    // A returns 35 days later.
    syncBoth(sa, sb);
    QCOMPARE(sb.get(u"note"_s, note).value(u"content"_s).toString(), u"offline-Notiz"_s);
    QCOMPARE(sa.get(u"note"_s, note).value(u"group_key"_s).toString(), u"neu"_s);
    QCOMPARE(sb.get(u"plan"_s, plan).value(u"content"_s).toString(), u"offline-Plan"_s);
    // Finding: a later import of a changed old task wins by the later clock. The
    // visible task title changes, but A's edit stays in the change log (no silent
    // deletion); the synced edited flag marks the task for a hint/decision.
    QCOMPARE(sa.get(u"practice_task"_s, newTask).value(u"title"_s).toString(), u"am-Laptop"_s);
    QCOMPARE(sb.get(u"practice_task"_s, newTask).value(u"title"_s).toString(), u"am-Laptop"_s);
    QVERIFY(sa.get(u"practice_task"_s, newTask).value(u"edited"_s).toInt() != 0);
    const QList<Change> localLogAfter = sa.changesOf(deviceA, 0);
    QVERIFY(std::any_of(localLogAfter.cbegin(), localLogAfter.cend(), [](const Change &c) {
        return c.entity == u"practice_task"_s && c.fields.value(u"title"_s).toString() == u"offline-Aufgabe"_s;
    }));
    QVERIFY(!localLogBefore.isEmpty());
    QCOMPARE(sa.select(u"practice_task"_s).size(), 1);   // no duplicate
    QCOMPARE(sb.select(u"practice_task"_s).size(), 1);
}

void TestTaskFeasibility::cNoAutomaticReleaseAfterThirtyDays()
{
    const QList<DeviceInfo> waiting { { u"ipad"_s, kV9, false, 0 },
                                      { u"laptop"_s, kV9, false, 2 },
                                      { u"schublade"_s, kV8, false, 35 } };
    QVERIFY(!tasksV2Ready(waiting));   // 35 days are no exception
    QList<DeviceInfo> removed = waiting;
    removed[2].removed = true;
    QVERIFY(tasksV2Ready(removed));
    QList<DeviceInfo> updated = waiting;
    updated[2].schema = kV9;
    QVERIFY(tasksV2Ready(updated));
    QVERIFY(!tasksV2Ready({ { u"allein"_s, kV8, false, 999 } }));
}

void TestTaskFeasibility::cRemovedDeviceReturningDoesNotOverwrite()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"c3a.db"_s);
    const QString pathB = dbPath(dir, u"c3b.db"_s);
    QString membership;
    QString oldTask;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        QVERIFY(!seedStudent(sa, &membership).isEmpty());
        oldTask = seedTask(sa, membership, u"alt"_s, u"a"_s);
    }
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);
    BetaImporter ia(sa);
    BetaImporter ib(sb);
    QVERIFY2(ia.import(oldTask).ok, "import A");
    syncBoth(sa, sb);
    const QString newTask = derivedTaskId(oldTask);
    QVERIFY(sb.update(u"practice_task"_s, newTask, { { u"title"_s, u"neue Fassung"_s } }));

    // The removed device comes back with a change of the old task.
    QVERIFY(sa.update(u"task"_s, oldTask, { { u"title"_s, u"alte Fassung"_s } }));
    const ImportOutcome outcome = ib.import(oldTask);
    QVERIFY2(outcome.ok, qPrintable(outcome.error));
    QCOMPARE(outcome.conflicts, 1);
    QCOMPARE(sb.get(u"practice_task"_s, newTask).value(u"title"_s).toString(), u"neue Fassung"_s);
}

// ================================================================== D

void TestTaskFeasibility::dTwoLessonsSameStudentSameDay()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"d1.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    const QString student = seedStudent(store, &membership);
    const QString first = createEntry(store, student, membership, u"2026-12-14"_s);
    const QString second = createEntry(store, student, membership, u"2026-12-14"_s);
    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());
    QVERIFY(first != second);
    QCOMPARE(store.select(u"lesson_entry"_s, u"student_id = ? AND date = ?"_s,
                          { student, u"2026-12-14"_s }, u"id"_s).size(), 2);
}

void TestTaskFeasibility::dIndependentEntriesForSameAppointment()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"d2a.db"_s);
    const QString pathB = dbPath(dir, u"d2b.db"_s);
    QString membership;
    QString student;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        student = seedStudent(sa, &membership);
    }
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);
    const QString onA = createEntry(sa, student, membership, u"2026-12-14"_s);
    const QString onB = createEntry(sb, student, membership, u"2026-12-14"_s);
    syncBoth(sa, sb);
    QCOMPARE(sa.select(u"lesson_entry"_s, u"student_id = ? AND date = ?"_s,
                       { student, u"2026-12-14"_s }).size(), 2);
    QCOMPARE(sb.select(u"lesson_entry"_s, u"student_id = ? AND date = ?"_s,
                       { student, u"2026-12-14"_s }).size(), 2);
    QVERIFY(onA != onB);
}

void TestTaskFeasibility::dConcurrentClosesKeepBothAndPublishedStaysUndisputed()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString pathA = dbPath(dir, u"d3a.db"_s);
    const QString pathB = dbPath(dir, u"d3b.db"_s);
    QString membership;
    QString student;
    {
        Database a;
        QString error;
        QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
        Store sa(&a);
        student = seedStudent(sa, &membership);
    }
    Database a;
    Database b;
    QString error;
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    QVERIFY2(openV9(b, pathB, &error), qPrintable(error));
    Store sa(&a);
    Store sb(&b);
    syncBoth(sa, sb);
    const QString entry = createEntry(sa, student, membership, u"2026-12-14"_s);
    syncBoth(sa, sb);
    const QString base = closeEntry(sa, entry, {}, Close, u"{\"state\":\"ok\"}"_s, u"{}"_s,
                                    a.clock().now());
    syncBoth(sa, sb);

    tick(a, 60'000);
    tick(b, 60'000);
    const QString closeA = closeEntry(sa, entry, { base }, Close, u"{\"state\":\"A\"}"_s, u"{}"_s,
                                      a.clock().now());
    tick(b, 1'000);
    const QString closeB = closeEntry(sb, entry, { base }, Close, u"{\"state\":\"B\"}"_s, u"{}"_s,
                                      b.clock().now());
    syncBoth(sa, sb);

    for (Store *store : { &sa, &sb }) {
        QCOMPARE(closesOf(*store, entry).size(), 3);
        QCOMPARE(headsOf(*store, entry).size(), 2);
        QCOMPARE(publishedCloseId(*store, entry), base);   // last undisputed, no silent winner
        QVERIFY(closeA != closeB);
    }

    // Also after a restart both closes are there.
    a.close();
    b.close();
    QVERIFY2(openV9(a, pathA, &error), qPrintable(error));
    Store reopened(&a);
    QCOMPARE(closesOf(reopened, entry).size(), 3);
    QCOMPARE(headsOf(reopened, entry).size(), 2);
    QCOMPARE(publishedCloseId(reopened, entry), base);
}

void TestTaskFeasibility::dCorrectionKeepsOriginalAndRound()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"d4.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    const QString student = seedStudent(store, &membership);
    const QString entry = createEntry(store, student, membership, u"2026-12-14"_s);
    const QString first = closeEntry(store, entry, {}, Close, u"{\"text\":\"alt\"}"_s, u"{}"_s,
                                     db.clock().now());
    QCOMPARE(roundCloseId(store, entry), first);
    tick(db, 60'000);
    const QString corrected = closeEntry(store, entry, { first }, Correction, u"{\"text\":\"neu\"}"_s,
                                         u"{}"_s, db.clock().now());
    QCOMPARE(closesOf(store, entry).size(), 2);
    const QStringList oneHead { corrected };
    QCOMPARE(headsOf(store, entry), oneHead);
    QCOMPARE(store.get(u"lesson_close"_s, first).value(u"public_state"_s).toString(), u"{\"text\":\"alt\"}"_s);
    QCOMPARE(roundCloseId(store, entry), first);   // a correction starts no new round
    tick(db, 60'000);
    const QString next = closeEntry(store, entry, { corrected }, Close, u"{\"text\":\"neu\"}"_s, u"{}"_s,
                                    db.clock().now());
    QCOMPARE(roundCloseId(store, entry), next);
}

void TestTaskFeasibility::dExplicitSelectionResolves()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"d5.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    const QString student = seedStudent(store, &membership);
    const QString entry = createEntry(store, student, membership, u"2026-12-14"_s);
    const QString base = closeEntry(store, entry, {}, Close, u"{}"_s, u"{}"_s, db.clock().now());
    tick(db, 1'000);
    const QString a = closeEntry(store, entry, { base }, Close, u"{\"v\":\"A\"}"_s, u"{}"_s, db.clock().now());
    tick(db, 1'000);
    const QString b = closeEntry(store, entry, { base }, Close, u"{\"v\":\"B\"}"_s, u"{}"_s, db.clock().now());
    QCOMPARE(headsOf(store, entry).size(), 2);
    tick(db, 1'000);
    const QString selection = closeEntry(store, entry, { a, b }, Selection, u"{\"v\":\"A\"}"_s,
                                         u"{}"_s, db.clock().now());
    const QStringList selectedHead { selection };
    QCOMPARE(headsOf(store, entry), selectedHead);
    QCOMPARE(publishedCloseId(store, entry), selection);
    const QStringList bothPredecessors { a, b };
    QCOMPARE(predecessorsOf(store.get(u"lesson_close"_s, selection)), bothPredecessors);
    QCOMPARE(store.get(u"lesson_close"_s, a).value(u"public_state"_s).toString(), u"{\"v\":\"A\"}"_s);
    QCOMPARE(store.get(u"lesson_close"_s, b).value(u"public_state"_s).toString(), u"{\"v\":\"B\"}"_s);
}

// ================================================================== E

void TestTaskFeasibility::eBothBookletFormatsWithoutPrivateData()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"e1.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    const QString student = seedStudent(store, &membership);
    const QString oldTask = seedTask(store, membership, u"Tonleiter"_s, u"a\nb"_s);
    BetaImporter importer(store);
    QVERIFY2(importer.import(oldTask).ok, "import");
    const QString entry = createEntry(store, student, membership, u"2026-12-14"_s);
    const QString close = closeEntry(store, entry, {}, Close, u"{\"published\":true}"_s,
                                     u"{\"private\":\"PRIVATE-MARKER\"}"_s, db.clock().now());
    // Private tasks and points of the teacher must never reach either booklet.
    QVERIFY(!store.create(u"practice_task"_s,
                          { { u"student_id"_s, student }, { u"membership_id"_s, membership },
                            { u"title"_s, u"PRIVATE-TASK"_s }, { u"hints"_s, u"x"_s },
                            { u"private"_s, 1 } })
                 .isEmpty());
    QVERIFY(!store.create(u"task_point"_s,
                          { { u"task_id"_s, derivedTaskId(oldTask) }, { u"text"_s, u"PRIVATE-POINT"_s },
                            { u"position"_s, 99 }, { u"private"_s, 1 } })
                 .isEmpty());
    const QString round = roundCloseId(store, entry);
    QCOMPARE(round, close);

    const QJsonObject oldFormat = bookletFormat1(store, student);
    const QJsonObject newFormat = bookletFormat2(store, student);
    QCOMPARE(oldFormat.value(u"format"_s).toInt(), 1);
    QCOMPARE(newFormat.value(u"format"_s).toInt(), 2);
    QCOMPARE(oldFormat.value(u"tasks"_s).toArray().size(), 1);
    QCOMPARE(newFormat.value(u"tasks"_s).toArray().size(), 1);
    QCOMPARE(newFormat.value(u"tasks"_s).toArray().first().toObject().value(u"points"_s).toArray().size(), 2);

    const QByteArray oldBytes = QJsonDocument(oldFormat).toJson(QJsonDocument::Compact);
    const QByteArray newBytes = QJsonDocument(newFormat).toJson(QJsonDocument::Compact);
    QVERIFY(!oldBytes.contains("PRIVATE-MARKER"));
    QVERIFY(!newBytes.contains("PRIVATE-MARKER"));
    QVERIFY(!oldBytes.contains("PRIVATE-TASK"));
    QVERIFY(!newBytes.contains("PRIVATE-TASK"));
    QVERIFY(!oldBytes.contains("PRIVATE-POINT"));
    QVERIFY(!newBytes.contains("PRIVATE-POINT"));
    QVERIFY(!oldBytes.contains("internal_state"));
    QVERIFY(!newBytes.contains("internal_state"));
}

void TestTaskFeasibility::eRoundsAndLateFeedback()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Database db;
    QString error;
    QVERIFY2(openV9(db, dbPath(dir, u"e2.db"_s), &error), qPrintable(error));
    Store store(&db);
    QString membership;
    const QString student = seedStudent(store, &membership);
    const QString entry = createEntry(store, student, membership, u"2026-12-14"_s);
    const qint64 closeMs = db.clock().now();
    const QString round = closeEntry(store, entry, {}, Close, u"{\"text\":\"gleich\"}"_s, u"{}"_s, closeMs);
    QCOMPARE(roundCloseId(store, entry), round);

    const Feedback current { u"student-new"_s, closeMs + 1'000, round, true };
    const Feedback lateOldApp { u"student-old"_s, closeMs - 1'000, QString(), true };
    const Feedback lateOtherRound { u"student-new"_s, closeMs + 2'000, u"old-round"_s, true };
    QCOMPARE(targetOf(current, round, closeMs), FeedbackTarget::CurrentRound);
    QCOMPARE(targetOf(lateOldApp, round, closeMs), FeedbackTarget::Unattributed);
    QCOMPARE(targetOf(lateOtherRound, round, closeMs), FeedbackTarget::Unattributed);

    // A correction keeps the text and the round; an explicit assignment with the
    // same text is a new close and a new round.
    tick(db, 60'000);
    const QString correction = closeEntry(store, entry, { round }, Correction, u"{\"text\":\"gleich\"}"_s,
                                          u"{}"_s, db.clock().now());
    QCOMPARE(roundCloseId(store, entry), round);
    tick(db, 60'000);
    const QString assignment = closeEntry(store, entry, { correction }, Assignment,
                                          u"{\"text\":\"gleich\"}"_s, u"{}"_s, db.clock().now());
    QCOMPARE(roundCloseId(store, entry), assignment);
    QVERIFY(assignment != correction);
}

QTEST_GUILESS_MAIN(TestTaskFeasibility)
#include "tst_task_feasibility.moc"
