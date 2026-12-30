// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "Schema.h"

#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>

#include <algorithm>

#include "AnswerMerge.h"

namespace Qupil {

QStringList EntityDef::fieldNames() const
{
    QStringList names;
    for (const FieldDef &f : fields)
        names << f.name;
    return names;
}

QStringList EntityDef::fieldNames(int version) const
{
    QStringList names;
    for (const FieldDef &f : fields)
        if (f.version <= version)
            names << f.name;
    return names;
}

bool EntityDef::hasField(const QString &field) const
{
    if (field == QLatin1String("deleted"))
        return true;
    for (const FieldDef &f : fields)
        if (f.name == field)
            return true;
    return false;
}

bool EntityDef::hasField(const QString &field, int version) const
{
    if (field == QLatin1String("deleted"))
        return true;
    for (const FieldDef &f : fields)
        if (f.name == field && f.version <= version)
            return true;
    return false;
}

namespace Schema {

namespace {

FieldDef text(const char *name, const char *def = "''")
{
    return { QString::fromLatin1(name), QStringLiteral("TEXT"), QString::fromLatin1(def) };
}

FieldDef integer(const char *name, int def = 0)
{
    return { QString::fromLatin1(name), QStringLiteral("INTEGER"), QString::number(def) };
}

//! A field added to an existing entity in \a version (Schema::addedFields lists it too)
FieldDef since(FieldDef field, int version)
{
    field.version = version;
    return field;
}

QList<EntityDef> buildEntities()
{
    QList<EntityDef> list;

    // Students (1.x: pupil). Dates ISO yyyy-MM-dd or empty.
    list << EntityDef{ QStringLiteral("student"), {
        text("surname"), text("forename"), text("address"), text("email"), text("phone"), text("mobile"),
        text("birthday"), text("notes"),
        // Parents: name, phone and a free note (until schema 3 the occupation, see renamedFields())
        text("father_name"), text("father_phone"), text("father_note"),
        text("mother_name"), text("mother_phone"), text("mother_note"),
        text("first_lesson"), text("instrument"), text("instrument_size"), integer("next_size"),
        integer("rental"), text("rental_desc"), text("rental_since"),
        integer("recital_interval", 5), integer("ensemble_expected", 1),
    }, {} };

    // Archived students: a read-only record of everything that was known (HTML)
    // schema 9 (test mode only): internal_content, the complete internal archive next to the
    // standard version in content (D-29, D-34); format_version, the layout of both
    list << EntityDef{ QStringLiteral("student_archive"), {
        text("surname"), text("forename"), text("content"), text("archived_on"),
        since(text("internal_content"), 9), since(integer("format_version"), 9),
    }, {} };

    // Lessons. kind: 1 single, 2 group, 3 ensemble. weekday: 0 Monday … 6 Sunday.
    list << EntityDef{ QStringLiteral("lesson"), {
        integer("active", 1), integer("kind", 1), integer("auto_name", 1), text("name"),
        integer("irregular"), integer("weekday"), text("start_time"), text("end_time"), text("location"),
    }, {} };

    // Student in a lesson for a period (1.x: pupilatlesson). Empty end_date = ongoing.
    list << EntityDef{ QStringLiteral("membership"), {
        text("lesson_id"), text("student_id"), text("start_date"), text("end_date"), text("previous_name"),
        text("shared_key"),
        // schema 9 (test mode only): the lesson card (docs/tasks-model.md)
        since(text("card_id"), 9),
    }, { QStringLiteral("lesson_id"), QStringLiteral("student_id") } };

    // Pieces. state: 0 planned, 1 in progress, 2 paused, 3 ready for recital, 4 finished.
    // group_key links the copies of one piece in a group lesson.
    list << EntityDef{ QStringLiteral("piece"), {
        text("membership_id"), text("group_key"), text("composer"), text("title"), text("genre"),
        integer("duration"), text("start_date"), text("end_date"), integer("state"),
    }, { QStringLiteral("membership_id"), QStringLiteral("group_key") } };

    // Lesson notes (rich text HTML). group_key links the copies of a group note.
    list << EntityDef{ QStringLiteral("note"), {
        text("membership_id"), text("group_key"), text("date"), text("content"),
        // schema 9 (test mode only): 0 normal, 1 "Nur für mich" (D-35)
        since(integer("visibility"), 9),
    }, { QStringLiteral("membership_id"), QStringLiteral("group_key") } };

    // Lesson plans: written before a lesson, for its date, one point per line. After the lesson
    // they become a note (DataService::planToNote); what was not covered stays a plan.
    // group_key links the copies of a plan for all students of a group lesson.
    list << EntityDef{ QStringLiteral("plan"), {
        text("membership_id"), text("group_key"), text("date"), text("content"),
    }, { QStringLiteral("membership_id"), QStringLiteral("group_key") } };

    // Tasks of the practice book (only for students coupled with the practice book app): one
    // record per task, so the student's feedback and "done" belong to it. date: the lesson it
    // is listed for (open tasks move on to the next lesson), since: the lesson it was first
    // given in (empty: date). hints: one per line. kind: 0 practise, 1 to-do (get the music:
    // only a tick). closed: the day it was finished (empty: open). feedback: the student's
    // answer as JSON ({practiced, works, done, at}). group_key links the copies of a group.
    list << EntityDef{ QStringLiteral("task"), {
        text("membership_id"), text("group_key"), text("date"), text("since"), text("title"), text("hints"),
        integer("kind"), integer("position"), text("closed"), text("feedback"),
    }, { QStringLiteral("membership_id"), QStringLiteral("group_key") } };

    // A student coupled with the practice book app: the folder in the teacher's Nextcloud,
    // its link (share id, token, password) and the key the booklet is sealed with (base64).
    // ended: the day the coupling ended (empty: active). questions: the student's questions
    // as JSON. written: what the device knew when it was written, as JSON {"after": {id of a coupling
    // that had ended: what was switched off, asked and marked there}}; older versions leave it empty
    // and never read it.
    list << EntityDef{ QStringLiteral("coupling"), {
        text("student_id"), text("server"), text("folder"), text("share_id"), text("token"), text("password"),
        text("key"), text("created"), text("ended"), integer("allow_feedback", 1), integer("allow_questions", 1),
        integer("receives", 1), text("questions"), text("written"),
        // Schema 9: the student may mark the days he practised (JSON {ISO day: {on, at}})
        since(integer("allow_days", 1), 9), since(text("practice_days"), 9),
    }, { QStringLiteral("student_id") } };

    // Activities outside lessons: continuous (weekly, e.g. orchestra) or single (e.g. a recital)
    list << EntityDef{ QStringLiteral("activity"), {
        text("student_id"), integer("continuous"), text("description"), integer("weekday"), text("time"),
        text("date"), text("end_date"), integer("single_kind"), integer("continuous_kind"),
    }, { QStringLiteral("student_id") } };

    // Sheet music library. number: the index written on the music (1.x: smlid, shown as 0007), 0 = none
    list << EntityDef{ QStringLiteral("library_item"), {
        text("author"), text("title"), text("publisher"), text("lent_to"), text("lent_since"), integer("number"),
    }, {} };

    // Events (1.x: recital). state: 0 planned, 1 finished.
    list << EntityDef{ QStringLiteral("event"), {
        text("title"), text("date"), text("time"), text("location"), text("organizer"),
        text("accompanist"), integer("state"),
    }, {} };

    list << EntityDef{ QStringLiteral("event_archive"), {
        text("title"), text("content"),
    }, {} };

    // Programme of an event: either a student's piece or an external contribution
    list << EntityDef{ QStringLiteral("event_item"), {
        text("event_id"), text("piece_id"), text("external_id"), integer("position"),
    }, { QStringLiteral("event_id") } };

    list << EntityDef{ QStringLiteral("external_piece"), {
        text("composer"), text("title"), text("genre"), integer("duration"), text("performer"),
    }, {} };

    // Reminders. mode: 0 at next start, 1 at the student's next lesson.
    list << EntityDef{ QStringLiteral("reminder"), {
        // mode: 0 when Qupil starts, 1 every lesson, 2 a student (in all their lessons),
        // 3 one lesson (lesson_id: only there)
        text("text"), integer("mode"), text("student_id"), integer("sound"), text("lesson_id"),
    }, {} };

    // Instruments that can be chosen for students
    list << EntityDef{ QStringLiteral("instrument"), {
        text("name"), text("sizes"), integer("position"),
    }, {} };

    // Settings shared by all devices (device-only settings live in QSettings). id = key.
    list << EntityDef{ QStringLiteral("setting"), {
        text("value"),
    }, {} };

    // ---------------------------------------------------------------- schema 9 (test mode only)
    // The task model (docs/tasks-model.md). Productive databases stay at schema 8 and do not
    // know these tables; the isolated test-mode database opens at schema 9.

    // A lesson card: one or several deliberately linked lessons; "Aufgaben verwenden" (D-30, D-36)
    // merged_into: linked into another card; its closings stay as they are and count there
    list << EntityDef{ QStringLiteral("lesson_card"), {
        integer("tasks_enabled", 1), text("created"), text("merged_into"),
    }, {}, 9 };

    // A main task (D-02). state: 0 planned, 1 active, 2 paused, 3 finished. kind: 0 practise,
    // 1 to-do. Group tasks: one copy per member, one group_key; own_fields: changed for one only.
    list << EntityDef{ QStringLiteral("practice_task"), {
        text("card_id"), text("student_id"), text("group_key"), text("own_fields"), text("title"),
        integer("kind"), integer("state", 1), text("paused_until"), integer("position"), integer("private"),
        text("piece_id"), integer("edited"), text("source_task_id"), text("created"), text("finished"),
    }, { QStringLiteral("card_id"), QStringLiteral("student_id"), QStringLiteral("group_key") }, 9 };

    // A point of a main task with its own identity (D-03). done_on: the day it was ticked;
    // published_in: the closing that first published it (empty: a draft, D-05).
    list << EntityDef{ QStringLiteral("task_point"), {
        text("task_id"), text("text"), integer("position"), text("done_on"), integer("private"), text("published_in"),
    }, { QStringLiteral("task_id") }, 9 };

    // A concrete lesson with its own identity (D-06). state: 0 prepared, 1 held, 2 cancelled.
    // preparation: the private draft; dran: what changed about the
    // tasks marked for it (JSON, Practice::lessonMarks).
    list << EntityDef{ QStringLiteral("lesson_entry"), {
        text("card_id"), text("date"), integer("state"), text("preparation"), text("dran"), text("note_id"),
        text("plan_id"),
    }, { QStringLiteral("card_id") }, 9 };

    // The immutable closing of a lesson for one student (D-10). kind: 0 closing, 1 correction,
    // 2 takeover, 3 choice. public_state / internal_state: JSON. new_round: 1 for a new round.
    // resolves: the closings a choice settles (JSON list of ids).
    list << EntityDef{ QStringLiteral("lesson_close"), {
        text("entry_id"), text("card_id"), text("student_id"), text("predecessor"), integer("kind"),
        text("public_state"), text("internal_state"), integer("new_round"), text("closed_at"), text("resolves"),
    }, { QStringLiteral("card_id"), QStringLiteral("student_id"), QStringLiteral("entry_id") }, 9 };

    // One answer of the student for one task in one round (I-12); round: the closing's id. Each
    // answer is a record of its own that never changes (UUIDv5 of its content, so every device that
    // takes it in has the same record). times: when each part was said (JSON); per part the newest
    // word of a round counts (AnswerMerge.h).
    list << EntityDef{ QStringLiteral("task_feedback"), {
        text("task_id"), text("student_id"), text("round"), integer("practised"), integer("works"), integer("done"),
        integer("at"), text("times"),
    }, { QStringLiteral("task_id") }, 9 };

    return list;
}

} // namespace

const QList<EntityDef> &entities()
{
    static const QList<EntityDef> list = buildEntities();
    return list;
}

const EntityDef *entity(const QString &name)
{
    for (const EntityDef &e : entities())
        if (e.name == name)
            return &e;
    return nullptr;
}

const EntityDef *entity(const QString &name, int version)
{
    for (const EntityDef &e : entities())
        if (e.name == name && e.version <= version)
            return &e;
    return nullptr;
}

const QList<RenamedField> &renamedFields()
{
    // The occupation of the parents sounded too much like collecting data: a note
    // about the parent instead, starting with what the occupation field held
    static const QList<RenamedField> list = {
        { QStringLiteral("student"), QStringLiteral("mother_job"), QStringLiteral("mother_note"), 4 },
        { QStringLiteral("student"), QStringLiteral("father_job"), QStringLiteral("father_note"), 4 },
    };
    return list;
}

QVariantMap currentFields(const QString &entity, const QVariantMap &fields)
{
    QVariantMap out = fields;
    for (const RenamedField &r : renamedFields()) {
        if (r.entity != entity || !out.contains(r.from))
            continue;
        const QVariant value = out.take(r.from);
        if (!out.contains(r.to))
            out.insert(r.to, value);
    }
    return out;
}

const QList<AddedEntity> &addedEntities()
{
    static const QList<AddedEntity> list { { QStringLiteral("plan"), 5 }, { QStringLiteral("task"), 8 },
                                           { QStringLiteral("coupling"), 8 },
                                           { QStringLiteral("lesson_card"), 9 },
                                           { QStringLiteral("practice_task"), 9 },
                                           { QStringLiteral("task_point"), 9 },
                                           { QStringLiteral("lesson_entry"), 9 },
                                           { QStringLiteral("lesson_close"), 9 },
                                           { QStringLiteral("task_feedback"), 9 } };
    return list;
}

const QList<AddedField> &addedFields()
{
    static const QList<AddedField> list { { QStringLiteral("membership"), QStringLiteral("shared_key"), 6 },
                                          { QStringLiteral("reminder"), QStringLiteral("lesson_id"), 7 },
                                          { QStringLiteral("membership"), QStringLiteral("card_id"), 9 },
                                          { QStringLiteral("note"), QStringLiteral("visibility"), 9 },
                                          { QStringLiteral("student_archive"), QStringLiteral("internal_content"), 9 },
                                          { QStringLiteral("student_archive"), QStringLiteral("format_version"), 9 },
                                          { QStringLiteral("coupling"), QStringLiteral("allow_days"), 9 },
                                          { QStringLiteral("coupling"), QStringLiteral("practice_days"), 9 } };
    return list;
}

const QList<V9Column> &v9Columns()
{
    // The fields of entities are versioned fields (addedFields); only the change log's column
    // is not an entity field
    static const QList<V9Column> list {
        { QStringLiteral("change_log"), QStringLiteral("schema"), QStringLiteral("INTEGER"),
          QStringLiteral("-1"), true },
    };
    return list;
}

QStringList createStatements(int version)
{
    QStringList sql;
    for (const EntityDef &e : entities()) {
        if (e.version > version)
            continue;
        QStringList cols{ QStringLiteral("id TEXT PRIMARY KEY NOT NULL") };
        for (const FieldDef &f : e.fields)
            if (f.version <= version)
                cols << QStringLiteral("%1 %2 NOT NULL DEFAULT %3").arg(f.name, f.type, f.defaultValue);
        // V9 archive fields stay out of the productive V8 entity definitions.
        if (version >= 9) {
            for (const V9Column &column : v9Columns())
                if (column.table == e.name)
                    cols << QStringLiteral("%1 %2 %3 DEFAULT %4").arg(
                        column.name, column.type, column.notNull ? QStringLiteral("NOT NULL") : QString(),
                        column.defaultValue);
        }
        cols << QStringLiteral("deleted INTEGER NOT NULL DEFAULT 0");
        sql << QStringLiteral("CREATE TABLE %1 (%2)").arg(e.name, cols.join(QStringLiteral(", ")));
        for (const QString &idx : e.indexes)
            sql << QStringLiteral("CREATE INDEX idx_%1_%2 ON %1 (%2)").arg(e.name, idx);
    }

    // Local key/value data of this database (device id, clock, schema version, …)
    sql << QStringLiteral("CREATE TABLE meta (key TEXT PRIMARY KEY NOT NULL, value TEXT)");

    // Which change wins: the time and device of the newest value. Field '' is the
    // whole record (when it was created); a field has its own row only when it was
    // changed after that. Devices are numbered locally (table origin).
    sql << QStringLiteral("CREATE TABLE field_clock (entity TEXT NOT NULL, row_id TEXT NOT NULL, field TEXT NOT NULL, "
                          "time INTEGER NOT NULL, origin INTEGER NOT NULL, "
                          "PRIMARY KEY (entity, row_id, field)) WITHOUT ROWID");

    // Every accepted change, local or received: one row per record and write, data
    // holds the new values ({"field": value, …}). (device id, seq) identifies a
    // change on all devices; a row can stand for several older changes in a row
    // (seq is the last of them). V9 adds the original schema origin; -1 is unknown.
    QString changeLog = QStringLiteral(
        "CREATE TABLE change_log (origin INTEGER NOT NULL, seq INTEGER NOT NULL, time INTEGER NOT NULL, "
        "entity TEXT NOT NULL, row_id TEXT NOT NULL, data TEXT NOT NULL");
    if (version >= 9) {
        for (const V9Column &column : v9Columns())
            if (column.table == QLatin1String("change_log"))
                changeLog += QStringLiteral(", %1 %2 %3 DEFAULT %4").arg(
                    column.name, column.type, column.notNull ? QStringLiteral("NOT NULL") : QString(),
                    column.defaultValue);
    }
    changeLog += QStringLiteral(", PRIMARY KEY (origin, seq)) WITHOUT ROWID");
    sql << changeLog;

    // Local numbers for device ids, so the tables above stay small
    sql << QStringLiteral("CREATE TABLE origin (num INTEGER PRIMARY KEY, id TEXT NOT NULL UNIQUE)");

    // Known devices and sync partners
    sql << QStringLiteral("CREATE TABLE device (id TEXT PRIMARY KEY NOT NULL, name TEXT NOT NULL DEFAULT '', "
                          "platform TEXT NOT NULL DEFAULT '', last_seen TEXT NOT NULL DEFAULT '', "
                          "paired INTEGER NOT NULL DEFAULT 0, secret TEXT NOT NULL DEFAULT '')");
    return sql;
}

bool isImmutable(const QString &entity)
{
    return entity == QLatin1String("lesson_close") || entity == QLatin1String("task_feedback");
}

bool isJoined(const QString &entity, const QString &field)
{
    return entity == QLatin1String("coupling") && (field == QLatin1String("questions") || field == QLatin1String("practice_days"));
}

static QStringList fieldList(std::initializer_list<const char *> names)
{
    QStringList out;
    for (const char *name : names)
        out << QString::fromLatin1(name);
    return out;
}

const QList<QStringList> &together(const QString &entity)
{
    static const QHash<QString, QList<QStringList>> all {
        { QStringLiteral("lesson"), { fieldList({ "irregular", "weekday", "start_time", "end_time" }) } },
        { QStringLiteral("event"), { fieldList({ "date", "time" }) } },
        { QStringLiteral("activity"), { fieldList({ "weekday", "time" }) } },
        { QStringLiteral("reminder"), { fieldList({ "mode", "student_id", "lesson_id" }) } },
        { QStringLiteral("library_item"), { fieldList({ "lent_to", "lent_since" }) } },
    };
    static const QList<QStringList> none;
    const auto it = all.constFind(entity);
    return it == all.constEnd() ? none : *it;
}

const QStringList &saysToo(const QString &entity, const QString &field)
{
    static const QStringList none, rented { QStringLiteral("rental") }, whole { QStringLiteral("state") };
    if (entity == QLatin1String("event") && field == QLatin1String("deleted"))
        return whole;   // tells it from an older Qupil, which removed the programme as well (Store::removedWithEvent)
    return entity == QLatin1String("student") && (field == QLatin1String("rental_desc") || field == QLatin1String("rental_since")) ? rented : none;
}

const QStringList &archived(const QString &entity)
{
    static const QHash<QString, QStringList> all {
        { QStringLiteral("student"),
          fieldList({ "forename", "surname", "address", "email", "phone", "mobile", "birthday", "mother_name", "mother_phone", "mother_note",
                      "father_name", "father_phone", "father_note", "first_lesson", "instrument", "instrument_size", "rental", "rental_desc",
                      "rental_since", "notes" }) },
        { QStringLiteral("membership"), fieldList({ "start_date", "end_date", "previous_name" }) },
        { QStringLiteral("note"), fieldList({ "date", "content" }) },
        { QStringLiteral("piece"), fieldList({ "title", "composer", "genre", "duration", "start_date", "end_date", "state" }) },
        { QStringLiteral("task"), fieldList({ "title", "hints", "kind", "date", "since", "closed", "feedback" }) },
        { QStringLiteral("plan"), fieldList({ "date", "content" }) },
        { QStringLiteral("activity"), fieldList({ "description", "continuous", "weekday", "time", "date", "end_date", "single_kind" }) },
        { QStringLiteral("reminder"), fieldList({ "text" }) },
        { QStringLiteral("coupling"), fieldList({ "questions" }) },
        { QStringLiteral("library_item"), fieldList({ "lent_to" }) },
        // Of an event (DocumentService::programmeHtml)
        { QStringLiteral("event"), fieldList({ "title", "date", "time", "location", "organizer", "accompanist" }) },
        { QStringLiteral("event_item"), fieldList({ "piece_id", "external_id" }) },
        { QStringLiteral("external_piece"), fieldList({ "composer", "title", "genre", "duration", "performer" }) },
    };
    static const QStringList none;
    const auto it = all.constFind(entity);
    return it == all.constEnd() ? none : *it;
}

QString joined(const QString &field, const QString &ours, const QString &theirs)
{
    const QJsonDocument here = QJsonDocument::fromJson(ours.toUtf8()), there = QJsonDocument::fromJson(theirs.toUtf8());
    const auto text = [](const QJsonDocument &doc) { return QString::fromUtf8(doc.toJson(QJsonDocument::Compact)); };
    if (field == QLatin1String("practice_days")) {
        // Per day the word that counts everywhere (Booklet::dayCounts)
        if (!here.isObject() || !there.isObject())
            return here.isObject() || (theirs.isEmpty() && !ours.isEmpty()) ? ours : theirs;
        QJsonObject days = here.object();
        const QJsonObject more = there.object();
        for (auto it = more.constBegin(); it != more.constEnd(); ++it)
            if (Booklet::dayCounts(it.value().toObject(), days.value(it.key()).toObject()))
                days.insert(it.key(), it.value());
        // Not for ever, and counted from the newest of them, not from today: the same on every device
        const QDate newest = days.isEmpty() ? QDate() : QDate::fromString(days.keys().last(), Qt::ISODate);
        for (const QString &day : days.keys())
            if (newest.isValid() && day < newest.addDays(-Booklet::DaysKept).toString(Qt::ISODate))
                days.remove(day);
        return text(QJsonDocument(days));
    }
    // Every question once, and read is read
    if (!here.isArray() || !there.isArray())
        return here.isArray() || (theirs.isEmpty() && !ours.isEmpty()) ? ours : theirs;
    const QString id = QStringLiteral("id"), read = QStringLiteral("read"), at = QStringLiteral("at");
    QMap<QString, QJsonObject> all;
    for (const QJsonArray &list : { here.array(), there.array() }) {
        for (const QJsonValue &v : list) {
            QJsonObject one = v.toObject();
            const QString key = one.value(id).toString();
            const auto known = all.constFind(key);
            if (known != all.constEnd()) {
                const bool wasRead = one.value(read).toBool() || known->value(read).toBool();
                QJsonObject other = *known;
                one.remove(read);
                other.remove(read);
                // One id says one thing; should it not, the same one on every device
                if (text(QJsonDocument(other)) > text(QJsonDocument(one)))
                    one = other;
                if (wasRead)
                    one.insert(read, true);
            }
            all.insert(key, one);
        }
    }
    QList<QJsonObject> sorted = all.values();
    std::stable_sort(sorted.begin(), sorted.end(), [&at](const QJsonObject &a, const QJsonObject &b) { return a.value(at).toDouble() < b.value(at).toDouble(); });
    QJsonArray out;
    for (const QJsonObject &one : std::as_const(sorted))
        out.append(one);
    return text(QJsonDocument(out));
}

} // namespace Schema
} // namespace Qupil
