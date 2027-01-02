// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "DataService.h"
#include "Practice.h"

#include <QUuid>
#include <QCollator>
#include <QFile>
#include <QColor>
#include <QHash>
#include <QJSEngine>
#include <QJsonArray>
#include <QJSValue>
#include <QJsonDocument>
#include <QLocale>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTime>

#include <algorithm>
#include <iterator>
#include <limits>

#include "Birthday.h"
#include "Clock.h"
#include "Database.h"
#include "Ids.h"
#include "Performers.h"
#include "Csv.h"
#include "LanguageManager.h"
#include "NoteFormat.h"
#include "Schema.h"
#include "Store.h"

using namespace Qt::StringLiterals;
using Qupil::newId;

namespace {

DataService *s_instance = nullptr;

//! Recital interval index (Qupil 1.x) → days; 0 = never
constexpr int kIntervalDays[] = { 0, 30, 60, 90, 120, 180, 270, 360, 540, 720 };

QString todayIso()
{
    return Qupil::Clock::today().toString(Qt::ISODate);
}

QString initials(const QString &forename, const QString &surname)
{
    QString s;
    if (!forename.isEmpty())
        s += forename.at(0).toUpper();
    if (!surname.isEmpty())
        s += surname.at(0).toUpper();
    return s.isEmpty() ? u"?"_s : s;
}

QString fullName(const QString &forename, const QString &surname)
{
    return (forename + u' ' + surname).trimmed();
}

QString listName(const QString &forename, const QString &surname)
{
    if (forename.isEmpty())
        return surname;
    if (surname.isEmpty())
        return forename;
    return surname + u", "_s + forename;
}

QLocale uiLocale()
{
    if (LanguageManager *lm = LanguageManager::instance())
        return QLocale(lm->effectiveLanguage());
    return QLocale();
}

int minutesBetween(const QString &start, const QString &end)
{
    const QTime a = QTime::fromString(start, u"hh:mm"_s);
    const QTime b = QTime::fromString(end, u"hh:mm"_s);
    return a.isValid() && b.isValid() ? a.secsTo(b) / 60 : 0;
}

} // namespace

DataService::DataService(Qupil::Store *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
{
    Q_ASSERT_X(!s_instance, "DataService", "only one instance allowed");
    s_instance = this;
    m_practice = new Practice(this, this);
    connect(m_store, &Qupil::Store::dataChanged, this, &DataService::bump);
}

DataService::~DataService()
{
    if (s_instance == this)
        s_instance = nullptr;
}

DataService *DataService::instance()
{
    return s_instance;
}

DataService *DataService::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT_X(s_instance, "DataService", "create the instance in main() before loading QML");
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void DataService::bump()
{
    ++m_revision;
    emit changed();
}

// ---------------------------------------------------------------------------- SQL helpers

int DataService::failedReads() const
{
    return m_failedReads + m_store->failedReads();
}

QVariantList DataService::rows(const QString &sql, const QVariantList &binds) const
{
    QVariantList out;
    if (!m_store->database()->isOpen()) {
        ++m_failedReads;
        return out;
    }
    QSqlQuery q(m_store->database()->connection());
    q.prepare(sql);
    for (const QVariant &b : binds)
        q.addBindValue(b);
    if (!q.exec()) {
        // Counted, so a caller that must not mistake "could not read" for "nothing there"
        // (archiving, S1) can tell the two apart
        ++m_failedReads;
        qWarning("Data: %s in %s", qPrintable(q.lastError().text()), qPrintable(sql.left(120)));
        return out;
    }
    const QSqlRecord r = q.record();
    while (q.next()) {
        QVariantMap m;
        for (int i = 0; i < r.count(); ++i)
            m.insert(r.fieldName(i), q.value(i));
        out << m;
    }
    return out;
}

QVariant DataService::scalar(const QString &sql, const QVariantList &binds) const
{
    const QVariantList r = rows(sql, binds);
    return r.isEmpty() ? QVariant() : r.first().toMap().cbegin().value();
}

// ---------------------------------------------------------------------------- text helpers

QString DataService::today() const
{
    return todayIso();
}

QDateTime DataService::now() const
{
    return Qupil::Clock::now();
}

QString DataService::dayHeading(const QDateTime &when) const
{
    const QLocale locale = uiLocale();
    const QDate d = when.date();
    QString pattern;
    switch (locale.language()) {
    case QLocale::German: pattern = u"dddd, d. MMMM"_s; break;
    case QLocale::French: pattern = u"dddd d MMMM"_s; break;
    case QLocale::Spanish: pattern = u"dddd, d 'de' MMMM"_s; break;
    default: pattern = u"dddd, MMMM d"_s; break;
    }
    return locale.toString(d, pattern);
}

int DataService::ageOn(const QString &birthday, const QString &onDate) const
{
    const QDate b = QDate::fromString(birthday, Qt::ISODate);
    const QDate on = onDate.isEmpty() ? Qupil::Clock::today() : QDate::fromString(onDate, Qt::ISODate);
    if (!b.isValid() || !on.isValid() || b > on)
        return -1;
    int age = on.year() - b.year();
    if (on.month() < b.month() || (on.month() == b.month() && on.day() < b.day()))
        --age;
    return age;
}

QString DataService::formatDate(const QString &iso, bool withWeekday) const
{
    const QDate d = QDate::fromString(iso, Qt::ISODate);
    if (!d.isValid())
        return iso;
    const QLocale locale = uiLocale();
    QString pattern = locale.dateFormat(QLocale::ShortFormat);
    // Always a four-digit year: dd.MM.yyyy, MM/dd/yyyy, dd/MM/yyyy
    pattern.replace(QRegularExpression(u"y+"_s), u"yyyy"_s);
    pattern.replace(QRegularExpression(u"(?<!d)d(?!d)"_s), u"dd"_s);
    pattern.replace(QRegularExpression(u"(?<!M)M(?!M)"_s), u"MM"_s);
    QString text = locale.toString(d, pattern);
    if (withWeekday)
        text = locale.dayName(d.dayOfWeek(), QLocale::ShortFormat).remove(u'.') + u", "_s + text;
    return text;
}

QString DataService::plainText(const QString &note, int maxLength) const
{
    QString text = NoteFormat::toPlainText(note).simplified();
    if (maxLength > 0 && text.size() > maxLength)
        text = text.left(maxLength - 1).trimmed() + u'…';
    return text;
}

QString DataService::plainLines(const QString &note) const
{
    QStringList lines = NoteFormat::toPlainText(note).split(u'\n');
    for (QString &line : lines)
        line = line.trimmed();
    QString body = lines.join(u'\n').trimmed();
    while (body.contains(u"\n\n\n"_s))
        body.replace(u"\n\n\n"_s, u"\n\n"_s);
    return body;
}

QString DataService::shareableHomework(const QString &noteId) const
{
    // As the note is now: a menu opened before must not send a note made private or deleted
    // meanwhile (S4, review round 5); schema 8 has no visibility (0)
    const QVariantMap note = m_store->get(u"note"_s, noteId);
    if (note.isEmpty() || note.value(u"deleted"_s).toInt() != 0 || note.value(u"visibility"_s).toInt() == 1)
        return {};
    // Nothing public left (all of it a range "Nur für mich"): nothing to send, not an empty
    // message (review round 6); real data know no ranges
    if (NoteFormat::privateRanges() && NoteFormat::publicText(note.value(u"content"_s).toString()).trimmed().isEmpty())
        return {};
    return homeworkText(note.value(u"content"_s).toString(), note.value(u"date"_s).toString());
}

QString DataService::homeworkText(const QString &note, const QString &date) const
{
    // It leaves the device: without what is "Nur für mich" (D-35)
    QStringList lines = NoteFormat::publicText(note).split(u'\n');
    for (QString &line : lines)
        line = line.trimmed();
    QString body = lines.join(u'\n').trimmed();
    while (body.contains(u"\n\n\n"_s))
        body.replace(u"\n\n\n"_s, u"\n\n"_s);
    return qtTrId("note.share.heading").arg(formatDate(date, true)) + u"\n\n"_s + body;
}

QString DataService::noteHtml(const QString &note, const QString &markColor) const
{
    return NoteFormat::toHtml(note, markColor);
}

// ---------------------------------------------------------------------------- settings

QVariant DataService::setting(const QString &key, const QVariant &fallback) const
{
    const QVariantList r = rows(u"SELECT value FROM setting WHERE id = ? AND deleted = 0"_s, { key });
    if (r.isEmpty())
        return fallback;
    const QString v = r.first().toMap().value(u"value"_s).toString();
    if (fallback.typeId() == QMetaType::Int || fallback.typeId() == QMetaType::Bool)
        return fallback.typeId() == QMetaType::Bool ? QVariant(v.toInt() != 0) : QVariant(v.toInt());
    return v;
}

bool DataService::setSetting(const QString &key, const QVariant &given)
{
    Qupil::Store::Transaction write(m_store);
    // A list from QML can arrive as a JavaScript array (QJSValue), e.g. through a var signal parameter
    const QVariant value = given.metaType() == QMetaType::fromType<QJSValue>() ? given.value<QJSValue>().toVariant() : given;
    QString text;
    if (value.typeId() == QMetaType::QStringList || value.typeId() == QMetaType::QVariantList)
        text = QString::fromUtf8(QJsonDocument(QJsonArray::fromStringList(value.toStringList())).toJson(QJsonDocument::Compact));
    else if (value.typeId() == QMetaType::Bool)
        text = value.toBool() ? u"1"_s : u"0"_s;
    else
        text = value.toString();
    if (m_store->get(u"setting"_s, key).isEmpty())
        return write.end(!m_store->create(u"setting"_s, { { u"id"_s, key }, { u"value"_s, text } }).isEmpty());
    return write.end(m_store->update(u"setting"_s, key, { { u"value"_s, text }, { u"deleted"_s, 0 } }));
}

QStringList DataService::listSetting(const QString &key) const
{
    const QString json = setting(key, QString()).toString();
    QStringList out;
    for (const QJsonValue &v : QJsonDocument::fromJson(json.toUtf8()).array())
        if (!v.toString().trimmed().isEmpty())
            out << v.toString();
    return out;
}

QStringList DataService::instrumentChoices() const
{
    QStringList out;
    for (const QVariant &r : rows(u"SELECT name FROM instrument WHERE deleted = 0 ORDER BY position, name"_s))
        out << r.toMap().value(u"name"_s).toString();
    return out;
}

bool DataService::setInstrumentChoices(const QStringList &names)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantList existing = rows(u"SELECT id, name FROM instrument WHERE deleted = 0"_s);
    bool ok = true;
    QSet<QString> kept;
    for (int i = 0; i < names.size(); ++i) {
        const QString name = names.at(i).trimmed();
        if (name.isEmpty())
            continue;
        QString id;
        for (const QVariant &v : existing)
            if (v.toMap().value(u"name"_s).toString() == name && !kept.contains(v.toMap().value(u"id"_s).toString()))
                id = v.toMap().value(u"id"_s).toString();
        if (id.isEmpty())
            id = m_store->create(u"instrument"_s, { { u"name"_s, name }, { u"position"_s, i } });
        else
            ok = ok && m_store->update(u"instrument"_s, id, { { u"position"_s, i } });
        kept.insert(id);
    }
    for (const QVariant &v : existing) {
        const QString id = v.toMap().value(u"id"_s).toString();
        if (!kept.contains(id))
            ok = ok && m_store->remove(u"instrument"_s, id);
    }
    return write.end(ok);
}

QStringList DataService::instrumentNames() const
{
    QStringList out;
    for (const QVariant &r : rows(u"SELECT name FROM instrument WHERE deleted = 0 ORDER BY position, name"_s))
        out << r.toMap().value(u"name"_s).toString();
    // Instruments that students play but that are not in the list (yet)
    for (const QVariant &r : rows(u"SELECT DISTINCT instrument FROM student WHERE deleted = 0 AND instrument <> ''"_s)) {
        const QString name = r.toMap().value(u"instrument"_s).toString();
        if (!out.contains(name))
            out << name;
    }
    return out;
}

void DataService::ensureDefaults()
{
    if (!m_store->database()->isOpen())
        return;
    Qupil::Store::Transaction write(m_store);
    // A device that waits for its first sync gets the lists of the other devices
    if (m_store->database()->meta(u"awaiting_sync"_s) == u"1"_s)
        return;
    if (setting(u"genres"_s).isNull()) {
        setSetting(u"genres"_s, QStringList {
            qtTrId("defaults.genre.song"), qtTrId("defaults.genre.baroque"), qtTrId("defaults.genre.classical"),
            qtTrId("defaults.genre.romantic"), qtTrId("defaults.genre.modern"), qtTrId("defaults.genre.new_music"),
            qtTrId("defaults.genre.musical"), qtTrId("defaults.genre.jazz"), qtTrId("defaults.genre.rock"),
            qtTrId("defaults.genre.pop"), qtTrId("defaults.genre.irish_folk") });
    }
    if (setting(u"locations"_s).isNull()) {
        setSetting(u"locations"_s, QStringList { qtTrId("defaults.location.room20"), qtTrId("defaults.location.room16"),
                                                 qtTrId("defaults.location.auditorium") });
    }
    if (setting(u"instrument_sizes"_s).isNull())
        setSetting(u"instrument_sizes"_s, QStringList { u"4/4"_s, u"3/4"_s, u"1/2"_s, u"1/4"_s, u"1/8"_s, u"1/16"_s });
    if (scalar(u"SELECT COUNT(*) FROM instrument WHERE deleted = 0"_s).toInt() == 0) {
        int position = 0;
        for (const char *id : { "defaults.instrument.violin", "defaults.instrument.viola", "defaults.instrument.cello",
                                "defaults.instrument.double_bass" })
            m_store->create(u"instrument"_s, { { u"name"_s, qtTrId(id) }, { u"position"_s, position++ } });
    }
    write.end(true);
}

// ---------------------------------------------------------------------------- generic

QVariantMap DataService::get(const QString &entity, const QString &id) const
{
    const QVariantMap m = m_store->get(entity, id);
    return m.value(u"deleted"_s).toInt() != 0 ? QVariantMap() : m;
}

QVariantMap DataService::membershipInfo(const QString &membershipId) const
{
    QVariantMap m = m_store->get(u"membership"_s, membershipId);
    if (m.isEmpty())
        return {};
    const QVariantMap lesson = m_store->get(u"lesson"_s, m.value(u"lesson_id"_s).toString());
    m.insert(u"lessonName"_s, lesson.value(u"name"_s));
    m.insert(u"kind"_s, lesson.value(u"kind"_s, 1));
    const QVariantList members = activeMembers(m.value(u"lesson_id"_s).toString());
    m.insert(u"students"_s, members);
    m.insert(u"groupSize"_s, std::max<qsizetype>(1, members.size()));
    return m;
}

QString DataService::create(const QString &entity, const QVariantMap &fields)
{
    return m_store->create(entity, fields);
}

bool DataService::update(const QString &entity, const QString &id, const QVariantMap &fields)
{
    return m_store->update(entity, id, fields);
}

bool DataService::remove(const QString &entity, const QString &id)
{
    return m_store->remove(entity, id);
}

// ---------------------------------------------------------------------------- lessons

bool DataService::isActiveMember(const QString &lessonId, const QString &studentId) const
{
    for (const QVariant &v : activeMembers(lessonId))
        if (v.toMap().value(u"id"_s).toString() == studentId)
            return true;
    return false;
}

QVariantList DataService::activeMembers(const QString &lessonId) const
{
    QVariantList out;
    const QVariantList r = rows(
        u"SELECT m.id AS membership_id, s.id, s.forename, s.surname, s.instrument, s.instrument_size, s.birthday "
        u"FROM membership m JOIN student s ON s.id = m.student_id "
        u"WHERE m.deleted = 0 AND s.deleted = 0 AND m.lesson_id = ? AND (m.end_date = '' OR m.end_date > ?) "
        u"ORDER BY s.surname COLLATE NOCASE, s.forename COLLATE NOCASE"_s,
        { lessonId, todayIso() });
    for (const QVariant &v : r) {
        QVariantMap m = v.toMap();
        const QString forename = m.value(u"forename"_s).toString();
        const QString surname = m.value(u"surname"_s).toString();
        m.insert(u"name"_s, fullName(forename, surname));
        m.insert(u"listName"_s, listName(forename, surname));
        m.insert(u"initials"_s, initials(forename, surname));
        m.insert(u"age"_s, ageOn(m.value(u"birthday"_s).toString()));
        out << m;
    }
    return out;
}

QVariantMap DataService::lessonSummary(const QVariantMap &row, bool withDetails) const
{
    QVariantMap m = row;
    const QString id = row.value(u"id"_s).toString();
    const QVariantList members = activeMembers(id);
    QStringList names;
    for (const QVariant &s : members)
        names << s.toMap().value(u"name"_s).toString();
    m.insert(u"students"_s, members);
    m.insert(u"studentNames"_s, names.join(u", "_s));
    m.insert(u"studentCount"_s, members.size());
    m.insert(u"minutes"_s, minutesBetween(row.value(u"start_time"_s).toString(), row.value(u"end_time"_s).toString()));

    // Reminders for every lesson (mode 1), for one of its students (mode 2) or for this lesson (mode 3)
    int reminderCount = scalar(u"SELECT COUNT(*) FROM reminder WHERE deleted = 0 AND (mode = 1 OR (mode = 3 AND lesson_id = ?))"_s,
                               { row.value(u"id"_s) }).toInt();
    for (const QVariant &s : members)
        reminderCount += scalar(u"SELECT COUNT(*) FROM reminder WHERE deleted = 0 AND mode = 2 AND student_id = ?"_s,
                                { s.toMap().value(u"id"_s) }).toInt();
    m.insert(u"reminderCount"_s, reminderCount);

    if (withDetails) {
        QVariantList detailed;
        for (const QVariant &s : members) {
            QVariantMap st = s.toMap();
            // Lessons kept together: pieces and the last note of all of them
            const QStringList all = together(st.value(u"membership_id"_s).toString());
            const QVariantList ids(all.cbegin(), all.cend());
            const QString in = placeholders(all.size());
            st.insert(u"inProgress"_s, scalar(u"SELECT COUNT(*) FROM piece WHERE deleted = 0 AND membership_id IN (%1) AND state = 1"_s.arg(in), ids));
            st.insert(u"ready"_s, scalar(u"SELECT COUNT(*) FROM piece WHERE deleted = 0 AND membership_id IN (%1) AND state = 3"_s.arg(in), ids));
            // The preview lies open in the lesson: nothing "Nur für mich" (S4, review round 3;
            // SELECT *: schema 8 has no visibility)
            // Page by page past private notes (review round 8: 20 private ones hid an older public one)
            bool shownOne = false;
            for (int offset = 0; !shownOne; offset += 20) {
                QVariantList params = ids;
                params << offset;
                const QVariantList page = rows(u"SELECT * FROM note WHERE deleted = 0 AND membership_id IN (%1) "
                                               u"ORDER BY date DESC, id LIMIT 20 OFFSET ?"_s.arg(in), params);
                for (const QVariant &v : page) {
                    const QVariantMap n = v.toMap();
                    const QString shown = NoteFormat::withoutPrivate(n.value(u"content"_s).toString());
                    if (n.value(u"visibility"_s).toInt() == 1 || (NoteFormat::privateRanges() && shown.trimmed().isEmpty()))
                        continue;   // (real data: the newest note, as before)
                    st.insert(u"lastNoteDate"_s, n.value(u"date"_s));
                    st.insert(u"lastNote"_s, plainText(shown, 90));
                    shownOne = true;
                    break;
                }
                if (page.size() < 20)
                    break;
            }
            detailed << st;
        }
        m.insert(u"students"_s, detailed);
        QVariantList reminders;
        for (const QVariant &r : this->reminders()) {
            const QVariantMap rm = r.toMap();
            const int mode = rm.value(u"mode"_s).toInt();
            if (mode == 1 || (mode == 3 && rm.value(u"lesson_id"_s) == row.value(u"id"_s)))
                reminders << rm;
            else if (mode == 2) {
                for (const QVariant &s : members)
                    if (s.toMap().value(u"id"_s) == rm.value(u"student_id"_s))
                        reminders << rm;
            }
        }
        m.insert(u"reminders"_s, reminders);
    }
    return m;
}

QVariantList DataService::lessonsOn(int weekday) const
{
    QVariantList out;
    for (const QVariant &r : rows(u"SELECT * FROM lesson WHERE deleted = 0 AND active = 1 AND irregular = 0 AND weekday = ? "
                                  u"ORDER BY start_time, name"_s, { weekday }))
        out << lessonSummary(r.toMap(), true);
    return out;
}

QVariantList DataService::irregularLessons() const
{
    QVariantList out;
    for (const QVariant &r : rows(u"SELECT * FROM lesson WHERE deleted = 0 AND active = 1 AND irregular = 1 "
                                  u"ORDER BY name COLLATE NOCASE"_s))
        out << lessonSummary(r.toMap(), true);
    return out;
}

QVariantList DataService::lessonCountPerWeekday() const
{
    QVariantList counts { 0, 0, 0, 0, 0, 0, 0 };
    for (const QVariant &r : rows(u"SELECT weekday, COUNT(*) AS n FROM lesson WHERE deleted = 0 AND active = 1 "
                                  u"AND irregular = 0 GROUP BY weekday"_s)) {
        const QVariantMap m = r.toMap();
        const int day = m.value(u"weekday"_s).toInt();
        if (day >= 0 && day < 7)
            counts[day] = m.value(u"n"_s).toInt();
    }
    return counts;
}

QVariantMap DataService::lesson(const QString &id) const
{
    const QVariantList r = rows(u"SELECT * FROM lesson WHERE id = ? AND deleted = 0"_s, { id });
    return r.isEmpty() ? QVariantMap() : lessonSummary(r.first().toMap(), true);
}

QString DataService::autoLessonName(int kind, bool irregular, const QString &start, const QString &end,
                                    const QString &location, const QStringList &studentIds) const
{
    QString name = kind == 2 ? qtTrId("lesson.prefix.group")
                 : kind == 3 ? qtTrId("lesson.prefix.ensemble")
                             : qtTrId("lesson.prefix.individual");
    if (!irregular) {
        const int minutes = minutesBetween(start, end);
        if (minutes > 0)
            name += QString::number(minutes) + u'-';
    }
    if (!location.isEmpty())
        name += location.left(3) + u'-';
    QList<QVariantMap> people;
    for (const QString &id : studentIds) {
        const QVariantMap s = m_store->get(u"student"_s, id);
        if (!s.isEmpty())
            people << s;
    }
    std::sort(people.begin(), people.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return listName(a.value(u"forename"_s).toString(), a.value(u"surname"_s).toString()).localeAwareCompare(
                   listName(b.value(u"forename"_s).toString(), b.value(u"surname"_s).toString())) < 0;
    });
    if (kind == 1 && !people.isEmpty()) {
        name += people.first().value(u"forename"_s).toString().left(3) + people.first().value(u"surname"_s).toString().left(3);
    } else {
        for (const QVariantMap &p : people)
            name += p.value(u"forename"_s).toString().left(1);
    }
    return name;
}

bool DataService::endMembership(const QString &membershipId, const QString &lessonName)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap m = m_store->get(u"membership"_s, membershipId);
    const QDate start = QDate::fromString(m.value(u"start_date"_s).toString(), Qt::ISODate);
    // Added by mistake (less than 30 days): remove; otherwise keep the history under the old name
    if (!start.isValid() || start.daysTo(Qupil::Clock::today()) <= 30) {
        // Notes, pieces and practice-book tasks are content and keep the membership; a task
        // must never be left pointing to a removed membership (S1)
        bool hasContent = scalar(u"SELECT (SELECT COUNT(*) FROM note WHERE deleted = 0 AND membership_id = ?) + "
                                 u"(SELECT COUNT(*) FROM piece WHERE deleted = 0 AND membership_id = ?) + "
                                 u"(SELECT COUNT(*) FROM task WHERE deleted = 0 AND membership_id = ?)"_s,
                                 { membershipId, membershipId, membershipId }).toInt() > 0;
        // Schema 9: the card's tasks and lessons are content too (S1, review round 2)
        const QString card = m_practice->available() ? m_practice->cardOf(membershipId) : QString();
        if (!hasContent && !card.isEmpty())
            hasContent = scalar(u"SELECT (SELECT COUNT(*) FROM practice_task WHERE deleted = 0 AND card_id = ? AND student_id = ?) + "
                                u"(SELECT COUNT(*) FROM lesson_entry WHERE deleted = 0 AND card_id = ?) + "
                                u"(SELECT COUNT(*) FROM lesson_close WHERE deleted = 0 AND card_id = ? AND student_id = ?)"_s,
                                { card, m.value(u"student_id"_s), card, card, m.value(u"student_id"_s) })
                             .toInt()
                         > 0;
        if (!hasContent) {
            // Its plans go with it (they are not kept like notes and pieces)
            bool ok = true;
            for (const QVariant &p : rows(u"SELECT id FROM plan WHERE deleted = 0 AND membership_id = ?"_s, { membershipId }))
                ok = ok && m_store->remove(u"plan"_s, p.toMap().value(u"id"_s).toString());
            return write.end(ok && m_store->remove(u"membership"_s, membershipId));
        }
    }
    return write.end(m_store->update(u"membership"_s, membershipId, { { u"end_date"_s, todayIso() }, { u"previous_name"_s, lessonName } }));
}

QVariantMap DataService::changedFields(const QVariantMap &loaded, const QVariantMap &fields)
{
    const auto same = [](const QVariant &a, const QVariant &b) {
        const auto number = [](const QVariant &v) { return v.typeId() != QMetaType::QString && v.canConvert<double>(); };
        return number(a) && number(b) ? a.toDouble() == b.toDouble() : a.toString() == b.toString();
    };
    QVariantMap changed;
    for (auto it = fields.cbegin(); it != fields.cend(); ++it)
        if (!loaded.contains(it.key()) || !same(loaded.value(it.key()), it.value()))
            changed.insert(it.key(), it.value());
    return changed;
}

QVariantMap DataService::saveForm(const QString &entity, const QString &id, const QVariantMap &loaded, const QVariantMap &fields)
{
    Qupil::Store::Transaction write(m_store);
    const auto refused = [](const QString &why, const QVariantMap &now = {}) { return QVariantMap { { u"error"_s, why }, { u"now"_s, now } }; };
    const QVariantMap record = m_store->get(entity, id);
    if (record.isEmpty() || record.value(u"deleted"_s).toInt() != 0)
        return refused(qtTrId("booklet.error.save"));
    QVariantMap changed = changedFields(loaded, fields);
    const auto of = [](const QVariantMap &m, const QStringList &group) {
        QVariantMap out;
        for (const QString &f : group)
            out.insert(f, m.value(f));
        return out;
    };
    for (const QStringList &group : Qupil::Schema::together(entity)) {
        if (changedFields(of(loaded, group), of(fields, group)).isEmpty())
            continue;
        // Changed here: all of them go as they are in the window, or the window shows the new ones first
        const QVariantMap here = of(fields, group), now = of(record, group);
        if (!changedFields(of(loaded, group), now).isEmpty() && !changedFields(here, now).isEmpty())
            return refused(entity == u"reminder"_s ? qtTrId("reminder.changed_elsewhere") : qtTrId("event.time_changed"), now);
        changed.insert(here);
    }
    for (const QString &field : changed.keys())
        for (const QString &f : Qupil::Schema::saysToo(entity, field))
            changed.insert(f, fields.value(f));   // as the window shows it
    if (write.end(m_store->update(entity, id, changed)))
        return refused({});
    qWarning("Form: %s not saved: %s", qPrintable(entity), qPrintable(m_store->lastError()));
    return refused(qtTrId("booklet.error.save"));
}

QString DataService::saveLesson(const QString &id, const QVariantMap &input, const QStringList &students,
                                const QVariantMap &loaded, const QStringList &studentsLoaded)
{
    Qupil::Store::Transaction write(m_store);
    QVariantMap fields = input;
    // A student's other individual lesson to keep together with this one (only a new student here)
    const QString keepWith = fields.take(u"keep_together_with"_s).toString();
    QStringList studentIds = students;
    if (!id.isEmpty() && !loaded.isEmpty()) {
        // From a form: what its user left as it was is taken from the lesson as it is now, also
        // who is in it (OP-108); the made-up name is then that of the whole
        const QVariantMap now = m_store->get(u"lesson"_s, id);
        // (one that has been held is not deleted but no longer active, see deleteLesson)
        if (now.isEmpty() || now.value(u"deleted"_s).toInt() != 0 || now.value(u"active"_s).toInt() == 0)
            return qtTrId("booklet.error.save");
        const QVariantMap changed = changedFields(loaded, fields);
        // The day and the time are one appointment: changed here and elsewhere, a mix of both is one
        // nobody wanted, or ends before it begins (review round 2 of PR #33). The form shows the new one
        const auto appointment = [&loaded](const QVariantMap &m, bool proposed) {
            const bool irregular = m.value(u"irregular"_s).toBool();
            QStringList parts { irregular ? u"irregular"_s : QString::number(m.value(u"weekday"_s).toInt()) };
            for (const QString &time : { u"start_time"_s, u"end_time"_s })
                parts << (irregular ? QString() : proposed && m.value(time).toString().isEmpty() ? loaded.value(time).toString() : m.value(time).toString());
            return parts;
        };
        const QStringList shown = appointment(loaded, false), here = appointment(fields, false), there = appointment(now, true);
        if (here != shown && there != shown && here != there)
            return qtTrId("lesson.time_changed");
        for (auto it = fields.begin(); it != fields.end(); ++it)
            if (!changed.contains(it.key()))
                it.value() = now.value(it.key());
        for (const QString &time : { u"start_time"_s, u"end_time"_s })
            if (fields.value(time).toString().isEmpty())
                fields.insert(time, input.value(time));   // none yet: the one the form proposed
        if (fields.value(u"name"_s).toString().trimmed().isEmpty())
            fields.insert(u"auto_name"_s, 1);   // left empty by Qupil 1.x
        for (const QVariant &v : activeMembers(id)) {
            const QString student = v.toMap().value(u"id"_s).toString();
            if (!studentsLoaded.contains(student) && !studentIds.contains(student))
                studentIds << student;   // came meanwhile
        }
        for (const QString &student : studentsLoaded)
            if (students.contains(student) && !isActiveMember(id, student))
                studentIds.removeAll(student);   // left meanwhile
    }
    const int kind = fields.value(u"kind"_s, 1).toInt();
    if (kind == 1 && studentIds.size() > 1)
        return qtTrId("lesson.individual_one_student");
    const bool irregular = fields.value(u"irregular"_s).toBool();
    fields.insert(u"irregular"_s, irregular ? 1 : 0);
    if (irregular) {
        fields.insert(u"start_time"_s, QString());
        fields.insert(u"end_time"_s, QString());
    }
    if (fields.value(u"auto_name"_s, 1).toBool()) {
        fields.insert(u"auto_name"_s, 1);
        fields.insert(u"name"_s, autoLessonName(kind, irregular, fields.value(u"start_time"_s).toString(),
                                               fields.value(u"end_time"_s).toString(),
                                               fields.value(u"location"_s).toString(), studentIds));
    } else {
        fields.insert(u"auto_name"_s, 0);
    }

    bool ok = true;
    QString lessonId = id;
    QString oldName;
    if (lessonId.isEmpty()) {
        fields.insert(u"active"_s, 1);
        lessonId = m_store->create(u"lesson"_s, fields);
        ok = !lessonId.isEmpty();
    } else {
        oldName = m_store->get(u"lesson"_s, lessonId).value(u"name"_s).toString();
        ok = m_store->update(u"lesson"_s, lessonId, fields);
    }

    // Students who left / joined
    QSet<QString> wanted(studentIds.cbegin(), studentIds.cend());
    for (const QVariant &v : activeMembers(lessonId)) {
        const QVariantMap m = v.toMap();
        const QString student = m.value(u"id"_s).toString();
        if (!wanted.remove(student) && ok)
            ok = endMembership(m.value(u"membership_id"_s).toString(), oldName.isEmpty() ? fields.value(u"name"_s).toString() : oldName);
    }
    for (const QString &student : studentIds) {
        if (!wanted.contains(student) || !ok)
            continue;
        const QString created = m_store->create(u"membership"_s, { { u"lesson_id"_s, lessonId }, { u"student_id"_s, student },
                                                                    { u"start_date"_s, todayIso() } });
        ok = !created.isEmpty();
        if (ok && !keepWith.isEmpty() && kind == 1 && !irregular
            && m_store->get(u"membership"_s, keepWith).value(u"student_id"_s).toString() == student)
            ok = keepTogether({ keepWith, created }, true);
    }
    // Kept together only as weekly individual lessons: a group or irregular lesson leaves
    if (ok && (kind != 1 || irregular)) {
        for (const QVariant &v : rows(u"SELECT id FROM membership WHERE deleted = 0 AND lesson_id = ? AND shared_key <> ''"_s, { lessonId }))
            ok = ok && m_store->update(u"membership"_s, v.toMap().value(u"id"_s).toString(), { { u"shared_key"_s, QString() } });
    }
    ok = write.end(ok);
    m_lastId = ok ? lessonId : QString();
    return ok ? QString() : m_store->lastError();
}

bool DataService::deleteLesson(const QString &id)
{
    Qupil::Store::Transaction write(m_store);
    const QString name = m_store->get(u"lesson"_s, id).value(u"name"_s).toString();
    const qint64 before = m_store->lastTime();
    bool ok = true;
    for (const QVariant &v : activeMembers(id))
        ok = ok && endMembership(v.toMap().value(u"membership_id"_s).toString(), name);
    // Its own reminders (mode 3) go with it
    for (const QVariant &v : rows(u"SELECT id FROM reminder WHERE deleted = 0 AND mode = 3 AND lesson_id = ?"_s, { id }))
        ok = ok && m_store->remove(u"reminder"_s, v.toMap().value(u"id"_s).toString());
    // With history (ended memberships) the lesson stays as inactive record
    const int history = scalar(u"SELECT COUNT(*) FROM membership WHERE deleted = 0 AND lesson_id = ?"_s, { id }).toInt();
    ok = ok && (history > 0 ? m_store->update(u"lesson"_s, id, { { u"active"_s, 0 } }) : m_store->remove(u"lesson"_s, id));
    return write.end(ok && m_store->rememberGoneWith(id, before));
}

// ---------------------------------------------------------------------------- students

QVariantList DataService::students(const QString &filter) const
{
    // Active lessons per student
    QHash<QString, QStringList> lessons;
    for (const QVariant &v : rows(u"SELECT m.student_id, l.name FROM membership m JOIN lesson l ON l.id = m.lesson_id "
                                  u"WHERE m.deleted = 0 AND l.deleted = 0 AND l.active = 1 AND (m.end_date = '' OR m.end_date > ?) "
                                  u"ORDER BY l.weekday, l.start_time"_s, { todayIso() })) {
        const QVariantMap m = v.toMap();
        lessons[m.value(u"student_id"_s).toString()] << m.value(u"name"_s).toString();
    }

    const QString needle = filter.trimmed().toLower();
    QList<QVariantMap> list;
    for (const QVariant &v : rows(u"SELECT id, forename, surname, instrument, instrument_size, birthday FROM student "
                                  u"WHERE deleted = 0"_s)) {
        QVariantMap m = v.toMap();
        const QString forename = m.value(u"forename"_s).toString();
        const QString surname = m.value(u"surname"_s).toString();
        const QString instrument = m.value(u"instrument"_s).toString();
        if (!needle.isEmpty() && !(forename + u' ' + surname + u' ' + surname + u' ' + instrument).toLower().contains(needle))
            continue;
        QStringList ls = lessons.value(m.value(u"id"_s).toString());
        ls.removeDuplicates();   // two individual lessons have the same automatic name
        m.insert(u"name"_s, fullName(forename, surname));
        m.insert(u"listName"_s, listName(forename, surname));
        m.insert(u"initials"_s, initials(forename, surname));
        m.insert(u"age"_s, ageOn(m.value(u"birthday"_s).toString()));
        m.insert(u"lessons"_s, ls.join(u" · "_s));
        m.insert(u"active"_s, !ls.isEmpty());
        list << m;
    }
    QCollator collator(uiLocale());
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(list.begin(), list.end(), [&collator](const QVariantMap &a, const QVariantMap &b) {
        return collator.compare(a.value(u"listName"_s).toString(), b.value(u"listName"_s).toString()) < 0;
    });
    QVariantList out;
    for (const QVariantMap &m : list) {
        QVariantMap e = m;
        // Section letter for the list (umlauts sort with their base letter)
        const QString base = m.value(u"listName"_s).toString().normalized(QString::NormalizationForm_D).left(1).toUpper();
        e.insert(u"section"_s, base.isEmpty() ? u"#"_s : base);
        out << e;
    }
    return out;
}

QVariantMap DataService::student(const QString &id) const
{
    QVariantMap m = m_store->get(u"student"_s, id);
    if (m.isEmpty() || m.value(u"deleted"_s).toInt() != 0)
        return {};
    const QString forename = m.value(u"forename"_s).toString();
    const QString surname = m.value(u"surname"_s).toString();
    m.insert(u"name"_s, fullName(forename, surname));
    m.insert(u"listName"_s, listName(forename, surname));
    m.insert(u"initials"_s, initials(forename, surname));
    m.insert(u"age"_s, ageOn(m.value(u"birthday"_s).toString()));
    const QDate first = QDate::fromString(m.value(u"first_lesson"_s).toString(), Qt::ISODate);
    m.insert(u"since"_s, first.isValid() ? first.year() : 0);

    QVariantList memberships;
    for (const QVariant &v : rows(u"SELECT m.id, m.lesson_id, m.start_date, m.end_date, m.previous_name, m.shared_key, "
                                  u"l.name AS lesson_name, l.kind, l.active AS lesson_active, l.weekday, l.irregular, "
                                  u"l.start_time, l.end_time, l.location "
                                  u"FROM membership m LEFT JOIN lesson l ON l.id = m.lesson_id "
                                  u"WHERE m.deleted = 0 AND m.student_id = ? "
                                  u"ORDER BY (m.end_date = '' OR m.end_date > ?) DESC, m.start_date DESC"_s,
                                  { id, todayIso() })) {
        QVariantMap ms = v.toMap();
        const QString end = ms.value(u"end_date"_s).toString();
        const bool active = end.isEmpty() || end > todayIso();
        QString name = ms.value(u"lesson_name"_s).toString();
        if (!active && !ms.value(u"previous_name"_s).toString().isEmpty())
            name = ms.value(u"previous_name"_s).toString();
        ms.insert(u"active"_s, active);
        ms.insert(u"label"_s, active ? name : name + u' ' + qtTrId("lesson.inactive_suffix"));
        ms.insert(u"name"_s, name);
        memberships << ms;
    }
    m.insert(u"memberships"_s, memberships);
    const int activeLessons = std::count_if(memberships.cbegin(), memberships.cend(),
                                            [](const QVariant &v) { return v.toMap().value(u"active"_s).toBool(); });
    m.insert(u"activeLessons"_s, activeLessons);

    /*  The lesson chooser: one entry per lesson, lessons kept together as one ("ids": all of
        them, "id": the first active one). With more than one active lesson each says its day
        and time (two individual lessons have the same automatic name). */
    QVariantList choices;
    QHash<QString, int> byKey;
    for (const QVariant &v : std::as_const(memberships)) {
        const QVariantMap ms = v.toMap();
        const QString key = ms.value(u"shared_key"_s).toString();
        const bool weekly = ms.value(u"irregular"_s).toInt() == 0 && !ms.value(u"start_time"_s).toString().isEmpty();
        const QString shortDay = weekly ? dayAndTime(ms.value(u"weekday"_s).toInt(), ms.value(u"start_time"_s).toString(), false) : QString();
        if (!key.isEmpty() && byKey.contains(key)) {
            QVariantMap c = choices.at(byKey.value(key)).toMap();
            QStringList ids = c.value(u"ids"_s).toStringList();
            ids << ms.value(u"id"_s).toString();
            c.insert(u"ids"_s, ids);
            if (ms.value(u"active"_s).toBool()) {
                QStringList days = c.value(u"days"_s).toStringList();
                days << shortDay;
                c.insert(u"days"_s, days);
                if (!c.value(u"active"_s).toBool()) {   // an active one leads
                    c.insert(u"id"_s, ms.value(u"id"_s));
                    c.insert(u"label"_s, ms.value(u"label"_s));
                    c.insert(u"active"_s, true);
                }
            }
            choices[byKey.value(key)] = c;
            continue;
        }
        QVariantMap c { { u"id"_s, ms.value(u"id"_s) }, { u"ids"_s, QStringList { ms.value(u"id"_s).toString() } },
                        { u"label"_s, ms.value(u"label"_s) }, { u"active"_s, ms.value(u"active"_s) },
                        { u"lesson_id"_s, ms.value(u"lesson_id"_s) },
                        { u"days"_s, ms.value(u"active"_s).toBool() ? QStringList { shortDay } : QStringList() },
                        { u"day"_s, shortDay },
                        { u"detail"_s, weekly ? dayAndTime(ms.value(u"weekday"_s).toInt(), {}, true) + u' '
                                                    + ms.value(u"start_time"_s).toString() + u'–' + ms.value(u"end_time"_s).toString()
                                                    + (ms.value(u"location"_s).toString().isEmpty() ? QString() : u" · "_s + ms.value(u"location"_s).toString())
                                              : QString() } };
        if (!key.isEmpty())
            byKey.insert(key, choices.size());
        choices << c;
    }
    for (QVariant &v : choices) {
        QVariantMap c = v.toMap();
        const QStringList days = c.value(u"days"_s).toStringList();
        const bool kept = c.value(u"ids"_s).toStringList().size() > 1;
        c.insert(u"together"_s, kept);
        //: Under the lesson name when a student's lessons are kept together; %1 = "Mo 15:00 and Th 16:30"
        c.insert(u"togetherText"_s, kept ? qtTrId("together.label").arg(joinedList(days)) : QString());
        // Day and time behind the name when there is more than one lesson to choose
        c.insert(u"suffix"_s, !kept && activeLessons > 1 && c.value(u"active"_s).toBool() ? c.value(u"day"_s) : QVariant(QString()));
        v = c;
    }
    m.insert(u"choices"_s, choices);

    // Individual lessons on more than one day that are not kept together: the offer (until "keep separate")
    QStringList single;
    QStringList dayNames;
    for (const QVariant &v : togetherCandidates(id)) {
        const QVariantMap c = v.toMap();
        if (together(c.value(u"id"_s).toString()).size() > 1)
            continue;
        single << c.value(u"id"_s).toString();
        dayNames << c.value(u"dayName"_s).toString();
    }
    QStringList sorted = single;
    sorted.sort();
    if (single.size() > 1 && setting(u"keep_separate:"_s + id, QString()).toString() != sorted.join(u',')) {
        const QString forename = m.value(u"forename"_s).toString().isEmpty() ? m.value(u"name"_s).toString()
                                                                               : m.value(u"forename"_s).toString();
        m.insert(u"togetherOffer"_s, QVariantMap {
            { u"ids"_s, single },
            { u"title"_s, single.size() == 2 ? qtTrId("together.offer_title_two") : qtTrId("together.offer_title_more").arg(single.size()) },
            //: %1 = first name, %2 = the days ("Monday and Thursday")
            { u"text"_s, (single.size() == 2 ? qtTrId("together.offer_text_two") : qtTrId("together.offer_text_more"))
                             .arg(forename, joinedList(dayNames)) } });
    }
    // The switch in the lesson menu: the student's weekly individual lessons (kept together or not)
    QStringList candidates;
    QStringList candidateDays;
    for (const QVariant &v : togetherCandidates(id)) {
        candidates << v.toMap().value(u"id"_s).toString();
        candidateDays << v.toMap().value(u"dayName"_s).toString();
    }
    if (candidates.size() > 1) {
        const QStringList kept = together(candidates.first());
        m.insert(u"togetherSwitch"_s, QVariantMap {
            { u"ids"_s, candidates },
            { u"on"_s, std::all_of(candidates.cbegin(), candidates.cend(), [&](const QString &c) { return kept.contains(c); }) },
            { u"title"_s, candidates.size() == 2 ? qtTrId("together.switch_two") : qtTrId("together.switch_more") },
            //: %1 = the days ("Monday and Thursday")
            { u"hint"_s, qtTrId("together.switch_hint").arg(joinedList(candidateDays)) } });
    }
    return m;
}

QString DataService::createStudent(const QVariantMap &fields)
{
    QVariantMap f = fields;
    if (!f.contains(u"first_lesson"_s))
        f.insert(u"first_lesson"_s, todayIso());
    return m_store->create(u"student"_s, f);
}

bool DataService::deleteStudent(const QString &id)
{
    Qupil::Store::Transaction write(m_store);
    // A student with an active practice-book coupling is not deleted: the link to the
    // booklet must be gone first (BookletService::endCoupling), otherwise a working link
    // stays behind without its student (D-33). The same while an ended coupling has not
    // confirmed that its share is gone (ended without the Nextcloud). The record stays.
    if (linkMayRemain(id))
        return false;
    // The archive does not hold the tasks and lessons of schema 9 yet (phase 5, OP-23): a
    // student who has them stays, so nothing is lost (S1, review round 2)
    if (hasPracticeData(id))
        return false;
    const qint64 before = m_store->lastTime();
    bool ok = keepProgrammes(id);
    for (const QVariant &v : rows(u"SELECT id FROM membership WHERE deleted = 0 AND student_id = ?"_s, { id })) {
        const QString membership = v.toMap().value(u"id"_s).toString();
        for (const QString &table : { u"note"_s, u"piece"_s, u"plan"_s, u"task"_s })
            for (const QVariant &c : rows(u"SELECT id FROM %1 WHERE deleted = 0 AND membership_id = ?"_s.arg(table), { membership }))
                ok = ok && (table == "piece"_L1 ? m_store->removeWhole(u"piece"_s, c.toMap().value(u"id"_s).toString())
                                                : m_store->remove(table, c.toMap().value(u"id"_s).toString()));
        ok = ok && m_store->remove(u"membership"_s, membership);
    }
    for (const QVariant &v : rows(u"SELECT id FROM activity WHERE deleted = 0 AND student_id = ?"_s, { id }))
        ok = ok && m_store->remove(u"activity"_s, v.toMap().value(u"id"_s).toString());
    for (const QVariant &v : rows(u"SELECT id FROM reminder WHERE deleted = 0 AND student_id = ? AND mode = 2"_s, { id }))
        ok = ok && m_store->remove(u"reminder"_s, v.toMap().value(u"id"_s).toString());
    for (const QVariant &v : rows(u"SELECT id FROM library_item WHERE deleted = 0 AND lent_to = ?"_s, { id }))
        ok = ok && m_store->update(u"library_item"_s, v.toMap().value(u"id"_s).toString(), { { u"lent_to"_s, QString() } });
    ok = ok && m_store->removeWhole(u"student"_s, id);   // and their pieces: gone with them, not taken out
    return write.end(ok && m_store->rememberGoneWith(id, before));
}

bool DataService::hasPracticeData(const QString &studentId) const
{
    if (!m_practice->available())
        return false;
    if (scalar(u"SELECT (SELECT COUNT(*) FROM practice_task WHERE deleted = 0 AND student_id = ?) + "
               u"(SELECT COUNT(*) FROM lesson_close WHERE deleted = 0 AND student_id = ?) + "
               u"(SELECT COUNT(*) FROM task_feedback WHERE deleted = 0 AND student_id = ?)"_s,
               { studentId, studentId, studentId })
            .toInt()
        > 0)
        return true;
    // A lesson of one of the student's cards (a single lesson's lessons are the student's)
    for (const QVariant &v : rows(u"SELECT id FROM membership WHERE deleted = 0 AND student_id = ?"_s, { studentId })) {
        const QString card = m_practice->cardOf(v.toMap().value(u"id"_s).toString());
        if (!card.isEmpty() && scalar(u"SELECT COUNT(*) FROM lesson_entry WHERE deleted = 0 AND card_id = ?"_s, { card }).toInt() > 0)
            return true;
    }
    return false;
}

// ---------------------------------------------------------------------------- single lessons kept together

QString DataService::placeholders(qsizetype n)
{
    QStringList marks;
    for (qsizetype i = 0; i < std::max<qsizetype>(n, 1); ++i)
        marks << u"?"_s;
    return marks.join(u", "_s);
}

QString DataService::dayAndTime(int weekday, const QString &time, bool longDay) const
{
    const QLocale locale = uiLocale();
    QString day = locale.standaloneDayName(std::clamp(weekday, 0, 6) + 1, longDay ? QLocale::LongFormat : QLocale::ShortFormat);
    day.remove(u'.');
    if (time.isEmpty())
        return day;
    return longDay ? day + u", "_s + time : day + u' ' + time;
}

QString DataService::joinedList(const QStringList &items) const
{
    if (items.size() <= 1)
        return items.value(0);
    //: Two items of a list; %1 = all but the last (joined with ", "), %2 = the last one
    return qtTrId("together.and").arg(items.mid(0, items.size() - 1).join(u", "_s), items.last());
}

QStringList DataService::together(const QString &membershipId) const
{
    const QVariantMap m = m_store->get(u"membership"_s, membershipId);
    const QString key = m.value(u"shared_key"_s).toString();
    if (key.isEmpty() || m.value(u"deleted"_s).toInt() != 0)
        return { membershipId };
    QStringList out { membershipId };
    for (const QVariant &v : rows(u"SELECT m.id FROM membership m LEFT JOIN lesson l ON l.id = m.lesson_id "
                                  u"WHERE m.deleted = 0 AND m.shared_key = ? AND m.student_id = ? AND m.id <> ? "
                                  u"ORDER BY l.weekday, l.start_time"_s,
                                  { key, m.value(u"student_id"_s), membershipId }))
        out << v.toMap().value(u"id"_s).toString();
    return out;
}

QString DataService::membershipOn(const QString &membershipId, const QString &date) const
{
    const QStringList all = together(membershipId);
    const QDate d = QDate::fromString(date, Qt::ISODate);
    if (all.size() < 2 || !d.isValid())
        return membershipId;
    const QVariantList r = rows(u"SELECT m.id FROM membership m JOIN lesson l ON l.id = m.lesson_id "
                                u"WHERE m.id IN (%1) AND l.irregular = 0 AND l.weekday = ? "
                                u"ORDER BY (m.end_date = '' OR m.end_date > ?) DESC LIMIT 1"_s.arg(placeholders(all.size())),
                                QVariantList(all.cbegin(), all.cend()) << d.dayOfWeek() - 1 << date);
    return r.isEmpty() ? membershipId : r.first().toMap().value(u"id"_s).toString();
}

QVariantList DataService::togetherCandidates(const QString &studentId, const QString &exceptLessonId) const
{
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT m.id, m.lesson_id, m.shared_key, l.weekday, l.start_time, l.end_time, l.location "
                                  u"FROM membership m JOIN lesson l ON l.id = m.lesson_id "
                                  u"WHERE m.deleted = 0 AND l.deleted = 0 AND l.active = 1 AND l.kind = 1 AND l.irregular = 0 "
                                  u"AND m.student_id = ? AND m.lesson_id <> ? AND (m.end_date = '' OR m.end_date > ?) "
                                  u"ORDER BY l.weekday, l.start_time"_s,
                                  // (an empty QString would bind as NULL, and "<> NULL" matches nothing)
                                  { studentId, exceptLessonId.isEmpty() ? u"-"_s : exceptLessonId, todayIso() })) {
        QVariantMap c = v.toMap();
        c.insert(u"day"_s, dayAndTime(c.value(u"weekday"_s).toInt(), c.value(u"start_time"_s).toString(), true));
        c.insert(u"dayName"_s, dayAndTime(c.value(u"weekday"_s).toInt(), {}, true));
        out << c;
    }
    return out;
}

bool DataService::keepTogether(const QStringList &membershipIds, bool on)
{
    Qupil::Store::Transaction write(m_store);
    if (membershipIds.isEmpty())
        return false;
    bool ok = true;
    if (on) {
        // An existing key of one of them, so a third lesson joins the others
        QString key;
        for (const QString &id : membershipIds)
            if (key.isEmpty())
                key = m_store->get(u"membership"_s, id).value(u"shared_key"_s).toString();
        if (key.isEmpty())
            key = newId();
        for (const QString &id : membershipIds)
            if (m_store->get(u"membership"_s, id).value(u"shared_key"_s).toString() != key)
                ok = ok && m_store->update(u"membership"_s, id, { { u"shared_key"_s, key } });
    } else {
        for (const QString &id : together(membershipIds.first()))
            ok = ok && m_store->update(u"membership"_s, id, { { u"shared_key"_s, QString() } });
    }
    return write.end(ok);
}

bool DataService::keepSeparate(const QString &studentId, const QStringList &membershipIds)
{
    QStringList sorted = membershipIds;
    sorted.sort();
    return setSetting(u"keep_separate:"_s + studentId, sorted.join(u','));
}

// ---------------------------------------------------------------------------- notes and pieces

QStringList DataService::activeMembershipsOfSameLesson(const QString &membershipId) const
{
    QStringList out;
    const QString lesson = m_store->get(u"membership"_s, membershipId).value(u"lesson_id"_s).toString();
    for (const QVariant &v : activeMembers(lesson))
        out << v.toMap().value(u"membership_id"_s).toString();
    if (!out.contains(membershipId))
        out.prepend(membershipId);
    return out;
}

int DataService::groupSize(const QString &membershipId) const
{
    return activeMembershipsOfSameLesson(membershipId).size();
}

int DataService::reached(const QString &entity, const QString &id) const
{
    return int(groupCopies(entity, id).size());
}

//! Of the membership m: is its student in that lesson now, also with another membership (left and came back)?
static const QString kInLessonNow = u"EXISTS (SELECT 1 FROM membership n WHERE n.deleted = 0 AND n.student_id = m.student_id AND n.lesson_id = m.lesson_id "
                                    u"AND (n.end_date = '' OR n.end_date > ?))"_s;

//! The copies "for all" means: of those who are in the lesson now and have it, as the window counts them
//! (reached), and this one. Who is new since gets nothing old: that somebody has none may be meant so.
//! What is written at somebody who left stays as it was (decisions of 31.12.2026)
QStringList DataService::groupCopies(const QString &entity, const QString &id) const
{
    QStringList out;
    for (const QVariant &v : rows(u"SELECT c.id FROM %1 c JOIN membership m ON m.id = c.membership_id WHERE c.deleted = 0 AND c.group_key <> '' AND c.group_key = ? "
                                  u"AND (c.id = ? OR %2)"_s.arg(entity, kInLessonNow),
                                  { m_store->get(entity, id).value(u"group_key"_s), id, todayIso() }))
        out << v.toMap().value(u"id"_s).toString();
    return out.isEmpty() ? QStringList { id } : out;
}

//! Every copy, also of those who left
QStringList DataService::everyCopy(const QString &entity, const QString &id) const
{
    QStringList out;
    for (const QVariant &v : rows(u"SELECT id FROM %1 WHERE deleted = 0 AND group_key <> '' AND group_key = ?"_s.arg(entity), { m_store->get(entity, id).value(u"group_key"_s) }))
        out << v.toMap().value(u"id"_s).toString();
    return out.isEmpty() ? QStringList { id } : out;
}

QVariantList DataService::notes(const QString &membershipId) const
{
    const QStringList all = together(membershipId);
    QString sql = u"SELECT * FROM note WHERE deleted = 0 AND membership_id IN (%1) ORDER BY date DESC, id DESC"_s
                      .arg(placeholders(all.size()));
    if (setting(u"limit_notes"_s, 0).toInt() != 0)
        sql += u" LIMIT %1"_s.arg(std::max(1, setting(u"limit_notes_count"_s, 30).toInt()));
    QVariantList out;
    for (const QVariant &v : rows(sql, QVariantList(all.cbegin(), all.cend()))) {
        QVariantMap m = v.toMap();
        m.insert(u"shared"_s, int(groupCopies(u"note"_s, m.value(u"id"_s).toString()).size()));
        out << m;
    }
    return out;
}

QString DataService::addNote(const QString &membershipId, const QString &date, const QString &content, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    // Only for a lesson of the open data: a window left from other data (test mode ended
    // meanwhile) adds nothing, not even a note nobody sees (pre-check before round 12)
    if (membershipId.isEmpty() || m_store->get(u"membership"_s, membershipId).isEmpty())
        return {};
    const QString key = newId();
    // Lessons kept together: the note belongs to the one on its weekday
    const QString own = forAll ? membershipId : membershipOn(membershipId, date);
    const QStringList targets = forAll ? activeMembershipsOfSameLesson(membershipId) : QStringList { own };
    QString first;
    for (const QString &m : targets) {
        const QString id = m_store->create(u"note"_s, { { u"membership_id"_s, m }, { u"group_key"_s, key },
                                                        { u"date"_s, date }, { u"content"_s, NoteFormat::normalized(content) } });
        if (m == own)
            first = id;
    }
    return write.end(!first.isEmpty()) ? first : QString();
}

/*!
    What a window changed of a note or plan (S1, as changedFields for the forms): the text only when
    it is another than the one it loaded, the day only when one is given. The rest may have been
    changed on another device since.
*/
bool DataService::writeChanged(const QString &entity, const QStringList &copies, const QString &date, const QString &content, const QString &loaded)
{
    const QString text = NoteFormat::normalized(content);
    QVariantMap fields;
    if (text != NoteFormat::normalized(loaded))
        fields.insert(u"content"_s, text);
    if (!date.isEmpty())
        fields.insert(u"date"_s, date);
    if (fields.isEmpty())
        return true;
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    for (const QString &copy : copies) {
        QVariantMap own = fields;
        if (!date.isEmpty()) {
            // Lessons kept together: a new date can make it one of the other lesson
            const QString membership = m_store->get(entity, copy).value(u"membership_id"_s).toString();
            if (const QString then = membershipOn(membership, date); then != membership)
                own.insert(u"membership_id"_s, then);
        }
        ok = ok && m_store->update(entity, copy, own);
    }
    return write.end(ok);
}

bool DataService::updateNote(const QString &id, const QString &date, const QString &content, bool forAll,
                             const QString &loaded, bool loadedPrivate)
{
    Qupil::Store::Transaction write(m_store);   // the gate and the write in one
    if (!gateAllows(u"note"_s, id, forAll, loaded, loadedPrivate))
        return false;
    const QStringList copies = forAll ? groupCopies(u"note"_s, id) : QStringList { id };
    bool ok = writeChanged(u"note"_s, copies, date, content, loaded);
    // At who left nothing is written over. But something is made "Nur für mich" here, and there it may stand
    // open, perhaps in other words (S4): their own text is private as a whole then (as keepNotePrivate)
    if (changedToPrivate(content, loaded) && (forAll || copies.size() == groupCopies(u"note"_s, id).size()))
        for (const QString &copy : everyCopy(u"note"_s, id))
            if (!copies.contains(copy))
                ok = ok && m_store->update(u"note"_s, copy, { { u"content"_s, NoteFormat::markedPrivate(NoteFormat::normalized(m_store->get(u"note"_s, copy).value(u"content"_s).toString())) } });
    return write.end(ok);
}

bool DataService::deleteNote(const QString &id, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    for (const QString &copy : forAll ? groupCopies(u"note"_s, id) : QStringList { id })
        ok = ok && m_store->remove(u"note"_s, copy);
    return write.end(ok);
}

// ---------------------------------------------------------------------------- lesson plans

QString DataService::lessonWhen(const QString &membershipId, const QString &date) const
{
    // "heute, 14:00" or "Di, 03.11.2026, 14:00": the lesson a plan is for
    const QVariantMap lesson = m_store->get(u"lesson"_s, m_store->get(u"membership"_s, membershipId).value(u"lesson_id"_s).toString());
    const QString start = lesson.value(u"irregular"_s).toInt() != 0 ? QString() : lesson.value(u"start_time"_s).toString();
    //: %1 = time of the lesson
    return date == todayIso() && !start.isEmpty() ? qtTrId("plan.today_at").arg(start)
                                                  : formatDate(date, true) + (start.isEmpty() ? QString() : u", "_s + start);
}

QVariantList DataService::plans(const QString &membershipId) const
{
    // Each plan with the start of its own lesson (lessons kept together: different days)
    QHash<QString, QString> starts;
    const auto startOf = [&](const QString &membership) {
        if (!starts.contains(membership)) {
            const QVariantMap lesson = m_store->get(u"lesson"_s, m_store->get(u"membership"_s, membership).value(u"lesson_id"_s).toString());
            starts.insert(membership, lesson.value(u"irregular"_s).toInt() != 0 ? QString() : lesson.value(u"start_time"_s).toString());
        }
        return starts.value(membership);
    };
    const QDateTime now = Qupil::Clock::now();
    const QDate today = now.date();
    const QStringList all = together(membershipId);
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT * FROM plan WHERE deleted = 0 AND membership_id IN (%1) ORDER BY date, id"_s
                                      .arg(placeholders(all.size())),
                                  QVariantList(all.cbegin(), all.cend()))) {
        QVariantMap p = v.toMap();
        const QString start = startOf(p.value(u"membership_id"_s).toString());
        const QTime startTime = QTime::fromString(start, u"hh:mm"_s);
        p.insert(u"shared"_s, int(groupCopies(u"plan"_s, p.value(u"id"_s).toString()).size()));
        // Blocks (heading and lines), or one per line; points: their headings as plain text
        const QVariantList list = blocks(p.value(u"content"_s).toString());
        // The points lie open on the timetable and the lesson page: nothing "Nur für mich" in them
        // (S4, fresh agent before round 6); the blocks keep everything for "Planen"
        QStringList points;
        for (const QVariant &b : blocks(NoteFormat::withoutPrivate(NoteFormat::normalized(p.value(u"content"_s).toString())))) {
            const QString h = b.toMap().value(u"heading"_s).toString();
            if (!h.trimmed().isEmpty())
                points << h;
        }
        p.insert(u"blocks"_s, list);
        p.insert(u"points"_s, points);
        p.insert(u"time"_s, start);
        const QDate date = QDate::fromString(p.value(u"date"_s).toString(), Qt::ISODate);
        p.insert(u"today"_s, date == today);
        p.insert(u"when"_s, lessonWhen(p.value(u"membership_id"_s).toString(), p.value(u"date"_s).toString()));
        p.insert(u"due"_s, date.isValid() && (date < today || (date == today && (!startTime.isValid() || now.time() >= startTime))));
        out << p;
    }
    return out;
}

namespace {

//! A block's heading on one line: plain text, without the colon of "Bach Solo:"
QString heading(const QString &title, bool grouped)
{
    QString h = NoteFormat::toPlainText(title).trimmed();
    if (grouped && h.endsWith(u':'))
        h.chop(1);
    return h;
}

} // namespace

QVariantList DataService::blocks(const QString &content) const
{
    QVariantList out;
    const QList<NoteFormat::Block> list = NoteFormat::blocks(content);
    const bool grouped = NoteFormat::hasBlocks(list);
    for (const NoteFormat::Block &b : list) {
        out << QVariantMap { { u"title"_s, b.title },
                             { u"heading"_s, heading(b.title, grouped) },
                             { u"body"_s, b.lines.join(u'\n') },
                             { u"more"_s, int(b.lines.size()) },
                             { u"text"_s, b.text() } };
    }
    return out;
}

QStringList DataService::plannedOn(const QString &date) const
{
    QStringList out;
    // The plan of that day, or one for a coming lesson: planned on Monday for next week
    // shows in this week already (the schedule shows only the current week)
    for (const QVariant &v : rows(u"SELECT DISTINCT membership_id FROM plan WHERE deleted = 0 AND (date = ? OR date >= ?)"_s,
                                  { date, todayIso() }))
        for (const QString &m : together(v.toMap().value(u"membership_id"_s).toString()))
            if (!out.contains(m))
                out << m;
    return out;
}

QString DataService::nextLessonDate(const QString &membershipId, const QString &after) const
{
    // Lessons kept together: whichever of them comes first (ended ones do not count)
    QString next;
    for (const QString &m : together(membershipId)) {
        const QString end = m_store->get(u"membership"_s, m).value(u"end_date"_s).toString();
        if (m != membershipId && !end.isEmpty() && end <= todayIso())
            continue;
        const QString date = nextDateOf(m, after);
        if (next.isEmpty() || date < next)
            next = date;
    }
    return next;
}

QString DataService::lastLessonBeforeEnd(const QString &membershipId) const
{
    // "Stunde nachtragen" (decision 18.12.2026): the end day is the first day without the
    // student, so the day before it at the latest, back to the lesson's weekday
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    if (!lessonEnded(membership, today()))
        return {};   // an end planned for later: the lesson still runs (review round 5)
    const QDate end = QDate::fromString(membership.value(u"end_date"_s).toString(), Qt::ISODate);
    if (!end.isValid())
        return {};
    const QVariantMap lesson = m_store->get(u"lesson"_s, membership.value(u"lesson_id"_s).toString());
    QDate date = end.addDays(-1);
    if (!lesson.isEmpty() && lesson.value(u"irregular"_s).toInt() == 0)
        date = Qupil::Clock::lastWeekday(date, std::clamp(lesson.value(u"weekday"_s).toInt(), 0, 6) + 1);
    const QDate start = QDate::fromString(membership.value(u"start_date"_s).toString(), Qt::ISODate);
    if (start.isValid() && date < start)
        return {};
    return date.toString(Qt::ISODate);
}

QString DataService::nextDateOf(const QString &membershipId, const QString &after) const
{
    const QVariantMap membership = m_store->get(u"membership"_s, membershipId);
    const QVariantMap lesson = m_store->get(u"lesson"_s, membership.value(u"lesson_id"_s).toString());
    const QDateTime now = Qupil::Clock::now();
    QDate date = now.date();
    const QDate from = QDate::fromString(after, Qt::ISODate);
    if (from.isValid() && from.addDays(1) > date)
        date = from.addDays(1);
    if (lesson.isEmpty() || lesson.value(u"irregular"_s).toInt() != 0)
        return date.toString(Qt::ISODate);
    // Today's lesson has begun: the next one
    const QTime start = QTime::fromString(lesson.value(u"start_time"_s).toString(), u"hh:mm"_s);
    if (date == now.date() && (!start.isValid() || now.time() >= start))
        date = date.addDays(1);
    const int weekday = std::clamp(lesson.value(u"weekday"_s).toInt(), 0, 6) + 1;
    while (date.dayOfWeek() != weekday)
        date = date.addDays(1);
    return date.toString(Qt::ISODate);
}

QString DataService::savePlan(const QString &membershipId, const QString &id, const QString &date,
                              const QString &content, bool forAll, const QString &loaded)
{
    const QString text = NoteFormat::normalized(content);
    Qupil::Store::Transaction write(m_store);   // the gate and the write in one
    if (!id.isEmpty()) {
        if (!gateAllows(u"plan"_s, id, forAll, loaded, false))
            return {};
        return write.end(writeChanged(u"plan"_s, forAll ? groupCopies(u"plan"_s, id) : QStringList { id }, date, content, loaded)) ? id : QString();
    }
    // One plan per lesson: a new one for a date that has one already goes into it, for each of them
    const QString key = newId();
    const QString own = forAll ? membershipId : membershipOn(membershipId, date);
    const QStringList targets = forAll ? activeMembershipsOfSameLesson(membershipId) : QStringList { own };
    QString first;
    bool ok = true;
    for (const QString &m : targets) {
        const QString plan = planInto(m, date, {}, text, key);
        ok = ok && !plan.isEmpty();
        if (m == own)
            first = plan;
    }
    return write.end(ok && !first.isEmpty()) ? first : QString();
}

bool DataService::deletePlan(const QString &id, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    for (const QString &copy : forAll ? groupCopies(u"plan"_s, id) : QStringList { id })
        ok = ok && m_store->remove(u"plan"_s, copy);
    return write.end(ok);
}

//! The plan for the lesson of that day, but not \a except
QVariantMap DataService::planOn(const QString &membershipId, const QString &date, const QString &except) const
{
    const QStringList all = together(membershipId);
    return rows(u"SELECT id, content FROM plan WHERE deleted = 0 AND membership_id IN (%1) AND date = ? AND id <> ? LIMIT 1"_s.arg(placeholders(all.size())),
                QVariantList(all.cbegin(), all.cend()) << date << (except.isEmpty() ? u"-"_s : except)).value(0).toMap();   // (an empty one would bind as NULL)
}

//! \a text for the lesson of that day: in the plan that is there (but not \a except), or a new one of
//! \a groupKey. The plan it is in now
QString DataService::planInto(const QString &membershipId, const QString &date, const QString &except, const QString &text, const QString &groupKey)
{
    Qupil::Store::Transaction write(m_store);
    if (const QVariantMap there = planOn(membershipId, date, except); !there.isEmpty()) {
        const QString id = there.value(u"id"_s).toString();
        return write.end(m_store->update(u"plan"_s, id, { { u"content"_s, NoteFormat::joined(there.value(u"content"_s).toString(), text) } })) ? id : QString();
    }
    const QString created = m_store->create(u"plan"_s, { { u"membership_id"_s, membershipOn(membershipId, date) }, { u"group_key"_s, groupKey },
                                                         { u"date"_s, date }, { u"content"_s, text } });
    return write.end(!created.isEmpty()) ? created : QString();
}

QString DataService::postponePlan(const QString &id, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap plan = m_store->get(u"plan"_s, id);
    if (plan.isEmpty() || plan.value(u"deleted"_s).toInt() != 0)
        return {};
    const QString target = nextLessonDate(plan.value(u"membership_id"_s).toString(), plan.value(u"date"_s).toString());
    bool ok = true;
    for (const QString &copy : forAll ? groupCopies(u"plan"_s, id) : QStringList { id }) {
        const QVariantMap p = m_store->get(u"plan"_s, copy);
        // A plan for that lesson already: the points go there
        const QString membership = p.value(u"membership_id"_s).toString();
        if (planOn(membership, target, copy).isEmpty()) {
            // Lessons kept together: Monday's plan moved to Thursday is Thursday's
            QVariantMap fields { { u"date"_s, target } };
            const QString own = membershipOn(membership, target);
            if (own != membership)
                fields.insert(u"membership_id"_s, own);
            ok = ok && m_store->update(u"plan"_s, copy, fields);
        } else {
            ok = ok && !planInto(membership, target, copy, p.value(u"content"_s).toString(), {}).isEmpty() && m_store->remove(u"plan"_s, copy) && m_store->rememberTakenOver(copy);
        }
    }
    return write.end(ok) ? target : QString();
}

QString DataService::planToNote(const QString &planId, const QString &noteContent, const QString &rest, bool forAll,
                                const QString &loaded)
{
    Qupil::Store::Transaction write(m_store);   // the gate and the write in one
    const QVariantMap plan = m_store->get(u"plan"_s, planId);
    if (plan.isEmpty() || NoteFormat::normalized(noteContent).trimmed().isEmpty())
        return {};
    // Deleted or made private elsewhere since the sheet loaded it: the old blocks must not become
    // a (public) note – the gate (S1/S4, rounds 6)
    if (!gateAllows(u"plan"_s, planId, forAll, loaded, false))
        return {};
    const QString note = addNote(plan.value(u"membership_id"_s).toString(), plan.value(u"date"_s).toString(), noteContent, forAll);
    return write.end(!note.isEmpty() && finishPlan(planId, rest, forAll, loaded)) ? note : QString();
}

QVariantList DataService::pieces(const QString &membershipId, int stateFilter) const
{
    const QStringList all = together(membershipId);
    QString sql = u"SELECT * FROM piece WHERE deleted = 0 AND membership_id IN (%1)"_s.arg(placeholders(all.size()));
    QVariantList binds(all.cbegin(), all.cend());
    if (stateFilter >= 0) {
        sql += u" AND state = ?"_s;
        binds << stateFilter;
    }
    // Finished pieces last, newest first
    sql += u" ORDER BY (state = 4), start_date DESC, title COLLATE NOCASE"_s;
    if (setting(u"limit_pieces"_s, 0).toInt() != 0)
        sql += u" LIMIT %1"_s.arg(std::max(1, setting(u"limit_pieces_count"_s, 20).toInt()));
    QVariantList out;
    for (const QVariant &v : rows(sql, binds)) {
        QVariantMap m = v.toMap();
        m.insert(u"shared"_s, int(groupCopies(u"piece"_s, m.value(u"id"_s).toString()).size()));
        out << m;
    }
    return out;
}

QVariantList DataService::pieceCounts(const QString &membershipId) const
{
    QVariantList counts { 0, 0, 0, 0, 0, 0 };
    int all = 0;
    const QStringList kept = together(membershipId);
    for (const QVariant &v : rows(u"SELECT state, COUNT(*) AS n FROM piece WHERE deleted = 0 AND membership_id IN (%1) GROUP BY state"_s
                                      .arg(placeholders(kept.size())),
                                  QVariantList(kept.cbegin(), kept.cend()))) {
        const QVariantMap m = v.toMap();
        const int state = m.value(u"state"_s).toInt();
        if (state >= 0 && state < 5)
            counts[state] = m.value(u"n"_s).toInt();
        all += m.value(u"n"_s).toInt();
    }
    counts[5] = all;
    return counts;
}

QString DataService::addPiece(const QString &membershipId, const QVariantMap &fields, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    QVariantMap f = fields;
    f.insert(u"group_key"_s, newId());
    if (!f.contains(u"start_date"_s) || f.value(u"start_date"_s).toString().isEmpty())
        f.insert(u"start_date"_s, todayIso());
    if (f.value(u"state"_s).toInt() == 4 && f.value(u"end_date"_s).toString().isEmpty())
        f.insert(u"end_date"_s, todayIso());
    const QStringList targets = forAll ? activeMembershipsOfSameLesson(membershipId) : QStringList { membershipId };
    QString first;
    for (const QString &m : targets) {
        f.insert(u"membership_id"_s, m);
        const QString id = m_store->create(u"piece"_s, f);
        if (m == membershipId)
            first = id;
    }
    return write.end(!first.isEmpty()) ? first : QString();
}

bool DataService::updatePiece(const QString &id, const QVariantMap &fields, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    if (get(u"piece"_s, id).isEmpty())
        return false;   // deleted on another device meanwhile: what was typed stays in the window
    QVariantMap f = fields;
    f.remove(u"membership_id"_s);
    f.remove(u"group_key"_s);
    if (f.value(u"state"_s).toInt() == 4 && f.contains(u"state"_s) && f.value(u"end_date"_s).toString().isEmpty()) {
        const QVariantMap current = m_store->get(u"piece"_s, id);
        if (current.value(u"end_date"_s).toString().isEmpty())
            f.insert(u"end_date"_s, todayIso());
    }
    bool ok = true;
    for (const QString &copy : forAll ? groupCopies(u"piece"_s, id) : QStringList { id })
        ok = ok && m_store->update(u"piece"_s, copy, f);
    return write.end(ok);
}

bool DataService::deletePiece(const QString &id, bool forAll)
{
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    const QStringList copies = forAll ? groupCopies(u"piece"_s, id) : QStringList { id };
    const QString key = m_store->get(u"piece"_s, id).value(u"group_key"_s).toString();
    const auto left = [&] {   // who has one, those of the lesson first
        return rows(u"SELECT p.id, %1 AS now FROM piece p JOIN membership m ON m.id = p.membership_id "
                    u"WHERE p.deleted = 0 AND p.group_key <> '' AND p.group_key = ? ORDER BY now DESC, p.id"_s.arg(kInLessonNow), { todayIso(), key }).value(0).toMap();
    };
    const bool played = left().value(u"now"_s).toInt() != 0;
    for (const QString &copy : copies)
        ok = ok && m_store->remove(u"piece"_s, copy);
    // The programme names one copy of a group's piece: it is the piece of all who have one. Another's copy
    // takes its place; the item goes with the last one. When nobody of the lesson has it any more, who left
    // keeps it only where it was played. An item of a past event stays, not shown (programmeRow): another device
    // may have written in there what a deleted student played, and the programme stays complete then
    const QVariantMap other = left();
    const bool over = played && other.value(u"now"_s).toInt() == 0;
    for (const QVariant &v : rows(u"SELECT i.id, i.event_id, i.piece_id FROM event_item i JOIN piece p ON p.id = i.piece_id "
                                  u"WHERE i.deleted = 0 AND i.external_id = '' AND (p.id = ? OR (p.group_key <> '' AND p.group_key = ?))"_s, { id, key })) {
        const QVariantMap item = v.toMap();
        const QString itemId = item.value(u"id"_s).toString();
        if ((other.isEmpty() || over) && !isPast(m_store->get(u"event"_s, item.value(u"event_id"_s).toString())))
            ok = ok && m_store->remove(u"event_item"_s, itemId);
        else if (!other.isEmpty() && copies.contains(item.value(u"piece_id"_s).toString()))
            ok = ok && m_store->update(u"event_item"_s, itemId, { { u"piece_id"_s, other.value(u"id"_s) } });
    }
    return write.end(ok);
}

QStringList DataService::composers() const
{
    QStringList out;
    for (const QVariant &v : rows(u"SELECT composer FROM piece WHERE deleted = 0 AND composer <> '' UNION "
                                  u"SELECT x.composer FROM external_piece x JOIN event_item i ON i.external_id = x.id AND i.deleted = 0 "
                                  u"JOIN event e ON e.id = i.event_id AND e.deleted = 0 WHERE x.deleted = 0 AND x.composer <> '' "
                                  u"ORDER BY 1 COLLATE NOCASE"_s))
        out << v.toMap().value(u"composer"_s).toString();
    return out;
}

QVariantList DataService::activities(const QString &studentId) const
{
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT * FROM activity WHERE deleted = 0 AND student_id = ? "
                                  u"ORDER BY continuous DESC, date DESC"_s, { studentId })) {
        QVariantMap m = v.toMap();
        const QString end = m.value(u"end_date"_s).toString();
        m.insert(u"running"_s, m.value(u"continuous"_s).toInt() == 1 && (end.isEmpty() || end > todayIso()));
        out << m;
    }
    return out;
}

QVariantList DataService::loans(const QString &studentId) const
{
    return rows(u"SELECT * FROM library_item WHERE deleted = 0 AND lent_to = ? ORDER BY lent_since DESC"_s, { studentId });
}

// ---------------------------------------------------------------------------- events

QString DataService::performers(const QString &groupKey, const QString &onDate, qint64 playedAt) const
{
    // Everyone who has a copy of this piece, also students who left the lesson. And of a programme that
    // is past those who had it then and were deleted later, with their pieces (Store::Whole). A copy
    // deleted by itself: named by mistake. Of a student an older Qupil deleted nothing tells which it was
    QVariantList people;
    QSet<QString> seen;
    for (const QVariant &v : rows(
             u"SELECT s.id, s.forename, s.surname, s.birthday, s.instrument, p.id AS copy, p.deleted AS copy_gone, (p.deleted <> 0 OR s.deleted <> 0) AS gone, "
             u"(p.deleted = 2 OR s.deleted = 1) AS with_them FROM piece p "
             u"JOIN membership m ON m.id = p.membership_id JOIN student s ON s.id = m.student_id "
             u"WHERE p.group_key = ? AND p.group_key <> '' ORDER BY s.surname COLLATE NOCASE, s.forename, s.id"_s, { groupKey })) {
        const QVariantMap p = v.toMap();
        const QString copy = p.value(u"copy"_s).toString(), student = p.value(u"id"_s).toString();
        const qint64 until = p.value(u"gone"_s).toInt() != 0 && p.value(u"copy_gone"_s).toInt() != 0 ? m_store->writtenAt(u"piece"_s, copy, u"deleted"_s) : 0;
        if (seen.contains(student) || (p.value(u"gone"_s).toInt() != 0 && (p.value(u"with_them"_s).toInt() == 0 || playedAt == 0 || until < playedAt)))
            continue;
        seen.insert(student);
        people << p;
    }
    return performerLine(people, onDate);
}

QString DataService::performerLine(const QVariantList &people, const QString &onDate) const
{
    QList<Qupil::Performers::Person> list;
    for (const QVariant &v : people) {
        const QVariantMap p = v.toMap();
        const int age = ageOn(p.value(u"birthday"_s).toString(), onDate);
        QString name = listName(p.value(u"forename"_s).toString(), p.value(u"surname"_s).toString());
        if (age >= 0)
            name += u" (%1)"_s.arg(age);
        list << Qupil::Performers::Person { name, p.value(u"instrument"_s).toString() };
    }
    return Qupil::Performers::line(list);
}

//! When it begins; without a time with its day, without a day never
static QDateTime beginOf(const QVariantMap &event)
{
    const QDate date = QDate::fromString(event.value(u"date"_s).toString(), Qt::ISODate);
    const QTime time = QTime::fromString(event.value(u"time"_s).toString(), u"H:mm"_s);
    return date.isValid() ? QDateTime(date, time.isValid() ? time : QTime(0, 0)) : QDateTime();
}

bool DataService::isPast(const QVariantMap &event)
{
    if (event.value(u"state"_s).toInt() == 1)
        return true;   // finished
    // Begun counts as well: who is deleted in the evening has played in the afternoon
    const QDateTime begin = beginOf(event);
    return begin.isValid() && begin <= Qupil::Clock::now();
}

//! Who was there then has played. Of an event that is finished, without a day or with one to come: when
//! it was finished. 0: not yet. As the changes are timed (Store::writtenAt), so that two of them in one
//! millisecond have an order, as when the clock of another device is ahead
qint64 DataService::playedAt(const QVariantMap &event) const
{
    if (!isPast(event))
        return 0;
    const QDateTime begin = beginOf(event);
    const qint64 finished = event.value(u"state"_s).toInt() == 1 ? m_store->writtenAt(u"event"_s, event.value(u"id"_s).toString(), u"state"_s) : std::numeric_limits<qint64>::max();
    return begin.isValid() ? std::min(Qupil::HybridClock::make(begin.toMSecsSinceEpoch(), 0), finished) : finished;
}

/*!
    Before a student's records go (decision of 28.12.2026, variant A): a past programme stays complete.
    What was played is written into it once, with the names and ages of that day, so it no longer
    depends on the student – also when he comes back, is deleted again, or on a device with an older
    Qupil. From a programme still to come the piece goes, unless others play it too: event() leaves
    it out by the time of the deletion, so that this is never final.
*/
bool DataService::keepProgrammes(const QString &studentId)
{
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    QSet<QString> done;
    for (const QVariant &v : rows(u"SELECT DISTINCT i.id, i.event_id, i.piece_id, i.position, own.id AS own_id, own.group_key FROM event_item i "
                                  u"JOIN piece p ON p.id = i.piece_id "
                                  u"JOIN piece own ON own.deleted = 0 AND (own.id = p.id OR (own.group_key <> '' AND own.group_key = p.group_key)) "
                                  u"JOIN membership m ON m.id = own.membership_id "
                                  u"WHERE i.deleted = 0 AND i.external_id = '' AND m.student_id = ?"_s, { studentId })) {
        const QVariantMap item = v.toMap();
        const QString id = item.value(u"id"_s).toString();
        if (done.contains(id))
            continue;   // two copies of the student, in two lessons
        done.insert(id);
        const QVariantMap e = m_store->get(u"event"_s, item.value(u"event_id"_s).toString());
        if (e.isEmpty() || e.value(u"deleted"_s).toInt() != 0)
            continue;   // not here yet, its sync was broken off: nothing tells whether it is past. Or deleted
        if (isPast(e)) {
            const QVariantMap shown = programmeRow(e, m_store->get(u"event_item"_s, id));
            // One id for one item: two devices that delete the same student write it in once
            const QString written = QUuid::createUuidV5(QUuid(u"b1f7c0de-6d0e-5a51-9c55-51d0c5a7e001"_s), id).toString(QUuid::WithoutBraces);
            QVariantMap fields { { u"composer"_s, shown.value(u"composer"_s) }, { u"title"_s, shown.value(u"title"_s) }, { u"genre"_s, shown.value(u"genre"_s) },
                                 { u"duration"_s, shown.value(u"duration"_s) }, { u"deleted"_s, 0 },
                                 { u"performer"_s, shown.value(u"performers"_s).toString().replace(u" · "_s, u"\n"_s) } };
            if (m_store->exists(u"external_piece"_s, written)) {
                ok = ok && m_store->update(u"external_piece"_s, written, fields);
            } else {
                fields.remove(u"deleted"_s);
                fields.insert(u"id"_s, written);
                ok = ok && !m_store->create(u"external_piece"_s, fields).isEmpty();
            }
            // It stays the same item, so what another device changes at it (its place, taken out) arrives. It names
            // the deleted student's own piece: an older Qupil that takes out another player's takes every item that
            // names that one along. (One that was offline since then knows it by its id: OP-119)
            ok = ok && m_store->update(u"event_item"_s, id, { { u"external_id"_s, written }, { u"piece_id"_s, item.value(u"own_id"_s) } });
            continue;
        }
        const QVariantList others = rows(u"SELECT p.id FROM piece p JOIN membership m ON m.id = p.membership_id WHERE p.deleted = 0 "
                                         u"AND p.group_key <> '' AND p.group_key = ? AND m.student_id <> ? ORDER BY p.id LIMIT 1"_s,
                                         { item.value(u"group_key"_s), studentId });
        if (others.isEmpty() && e.value(u"date"_s).toString().isEmpty())
            ok = ok && m_store->remove(u"event_item"_s, id);   // without a day nothing tells later that it was still to come
        else if (!others.isEmpty() && item.value(u"piece_id"_s) == item.value(u"own_id"_s))
            ok = ok && m_store->update(u"event_item"_s, id, { { u"piece_id"_s, others.first().toMap().value(u"id"_s) } });
    }
    return write.end(ok);
}

QVariantList DataService::events() const
{
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT * FROM event WHERE deleted = 0 ORDER BY state, date, time"_s)) {
        QVariantMap m = v.toMap();
        const QString id = m.value(u"id"_s).toString();
        m.insert(u"itemCount"_s, event(id).value(u"programme"_s).toList().size());   // what it shows, not what is stored
        out << m;
    }
    return out;
}

//! One line of a programme as it is shown; empty if there is nothing to show
QVariantMap DataService::programmeRow(const QVariantMap &e, const QVariantMap &item) const
{
    const QString date = e.value(u"date"_s).toString();
    const QString playedOn = isPast(e) ? date : QString();
    const qint64 then = playedAt(e);
    QVariantMap row { { u"itemId"_s, item.value(u"id"_s) } };
    const QString external = item.value(u"external_id"_s).toString();
    // Written in for a student who was deleted (keepProgrammes): that is about what was over then. An event that
    // was put off meanwhile and began later, or is still to come, is played by who has the piece
    const bool putOff = !external.isEmpty() && !item.value(u"piece_id"_s).toString().isEmpty()
        && (then == 0 || (beginOf(e).isValid() && m_store->writtenAt(u"external_piece"_s, external, u"performer"_s) < then));
    if (!external.isEmpty() && !putOff) {
        const QVariantMap x = m_store->get(u"external_piece"_s, external);
        if (x.isEmpty() || x.value(u"deleted"_s).toInt())
            return {};
        // With a piece as well: a student's, written in when the student was deleted (keepProgrammes)
        const bool fromOutside = item.value(u"piece_id"_s).toString().isEmpty();
        row.insert(u"external"_s, fromOutside);
        row.insert(u"composer"_s, x.value(u"composer"_s));
        row.insert(u"title"_s, x.value(u"title"_s));
        row.insert(u"genre"_s, x.value(u"genre"_s));
        row.insert(u"duration"_s, x.value(u"duration"_s));
        row.insert(u"performers"_s, x.value(u"performer"_s).toString().split(u'\n', Qt::SkipEmptyParts).join(u" · "_s));
    } else {
        QVariantMap p = m_store->get(u"piece"_s, item.value(u"piece_id"_s).toString());
        QString names;
        if (p.value(u"deleted"_s).toInt() != 0) {
            // Deleted by an older Qupil or meanwhile on another device, the programme was left as it
            // was: played by others too, it is theirs; else what was over then stays, with the name
            const QVariantList others = rows(u"SELECT * FROM piece WHERE deleted = 0 AND group_key = ? AND group_key <> '' ORDER BY id LIMIT 1"_s,
                                             { p.value(u"group_key"_s) });
            const QVariantMap s = m_store->get(u"student"_s, m_store->get(u"membership"_s, p.value(u"membership_id"_s).toString()).value(u"student_id"_s).toString());
            const QString all = others.isEmpty() ? performers(p.value(u"group_key"_s).toString(), playedOn, then) : QString();
            if (!others.isEmpty())
                p = others.first().toMap();
            else if (!all.isEmpty())
                names = all;   // nobody of the group is left
            else if (then != 0 && !s.isEmpty() && (p.value(u"deleted"_s).toInt() == Qupil::Store::Whole || s.value(u"deleted"_s).toInt() == 1) && m_store->writtenAt(u"piece"_s, p.value(u"id"_s).toString(), u"deleted"_s) >= then)
                names = performerLine({ s }, playedOn);
            else
                return {};
        }
        if (p.isEmpty())
            return {};
        row.insert(u"external"_s, false);
        row.insert(u"pieceId"_s, p.value(u"id"_s));
        row.insert(u"composer"_s, p.value(u"composer"_s));
        row.insert(u"title"_s, p.value(u"title"_s));
        row.insert(u"genre"_s, p.value(u"genre"_s));
        row.insert(u"duration"_s, p.value(u"duration"_s));
        row.insert(u"performers"_s, names.isEmpty() ? performers(p.value(u"group_key"_s).toString(), playedOn, then) : names);
    }
    return row;
}

QVariantMap DataService::event(const QString &id) const
{
    QVariantMap e = m_store->get(u"event"_s, id);
    if (e.isEmpty() || e.value(u"deleted"_s).toInt() != 0)
        return {};
    QVariantList programme;
    int playing = 0;
    int externals = 0;
    for (const QVariant &v : rows(u"SELECT * FROM event_item WHERE deleted = 0 AND event_id = ? ORDER BY position, id"_s, { id })) {
        const QVariantMap item = v.toMap();
        QVariantMap row = programmeRow(e, item);
        if (row.isEmpty())
            continue;
        externals += row.value(u"external"_s).toBool() ? 1 : 0;
        playing += row.value(u"duration"_s).toInt();
        row.insert(u"position"_s, programme.size() + 1);
        programme << row;
    }
    const int moderation = setting(u"event_moderation_minutes"_s, 4).toInt();
    const int between = setting(u"event_between_minutes"_s, 2).toInt();
    e.insert(u"programme"_s, programme);
    e.insert(u"externalCount"_s, externals);
    e.insert(u"playingMinutes"_s, playing);
    e.insert(u"moderationMinutes"_s, moderation);
    e.insert(u"betweenMinutes"_s, between);
    e.insert(u"totalMinutes"_s, programme.isEmpty() ? 0 : playing + moderation + between * int(programme.size()));
    return e;
}

QVariantList DataService::readyPieces(const QString &eventId) const
{
    QSet<QString> planned;
    for (const QVariant &v : rows(u"SELECT p.group_key FROM event_item i JOIN piece p ON p.id = i.piece_id "
                                  u"WHERE i.deleted = 0 AND i.event_id = ?"_s, { eventId }))
        planned.insert(v.toMap().value(u"group_key"_s).toString());
    QVariantList out;
    QSet<QString> seen;
    for (const QVariant &v : rows(u"SELECT p.*, l.location, m.student_id FROM piece p JOIN membership m ON m.id = p.membership_id "
                                  u"JOIN lesson l ON l.id = m.lesson_id "
                                  u"WHERE p.deleted = 0 AND m.deleted = 0 AND p.state = 3 AND (m.end_date = '' OR m.end_date > ?) "
                                  u"ORDER BY p.composer COLLATE NOCASE, p.title COLLATE NOCASE"_s, { todayIso() })) {
        QVariantMap m = v.toMap();
        const QString key = m.value(u"group_key"_s).toString();
        if (planned.contains(key) || seen.contains(key))
            continue;
        seen.insert(key);
        m.insert(u"performers"_s, performers(key, QString()));
        out << m;
    }
    return out;
}

QVariantList DataService::pieceCopies(const QString &groupKey) const
{
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT p.id AS piece_id, p.membership_id, m.student_id, s.forename, s.surname, "
                                  u"(m.end_date = '' OR m.end_date > ?) AS current FROM piece p "
                                  u"JOIN membership m ON m.id = p.membership_id JOIN student s ON s.id = m.student_id "
                                  u"WHERE p.deleted = 0 AND m.deleted = 0 AND s.deleted = 0 AND p.group_key = ? "
                                  u"ORDER BY current DESC, s.surname COLLATE NOCASE, s.forename COLLATE NOCASE"_s,
                                  { todayIso(), groupKey })) {
        QVariantMap m = v.toMap();
        m.insert(u"name"_s, fullName(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
        out << m;
    }
    return out;
}

bool DataService::deleteEvent(const QString &id)
{
    // Its programme stays under it, seen nowhere: when the event has to come back (another device had
    // added something, Store::bringBackHidden), it is whole on every device, and what was taken out of it
    // before is still taken out
    return m_store->removeWhole(u"event"_s, id);
}

bool DataService::addToProgramme(const QString &eventId, const QStringList &pieceIds)
{
    Qupil::Store::Transaction write(m_store);
    int position = scalar(u"SELECT COALESCE(MAX(position), -1) FROM event_item WHERE deleted = 0 AND event_id = ?"_s, { eventId }).toInt();
    // (A piece deleted on another device meanwhile is refused: nobody would see it in the programme)
    bool ok = std::none_of(pieceIds.cbegin(), pieceIds.cend(), [this](const QString &piece) { return get(u"piece"_s, piece).isEmpty(); });
    for (const QString &piece : pieceIds) {
        // (Put in on another device meanwhile, also as another player's copy: once is enough)
        if (scalar(u"SELECT COUNT(*) FROM event_item i JOIN piece p ON p.id = i.piece_id WHERE i.deleted = 0 AND i.event_id = ? "
                   u"AND (p.id = ? OR (p.group_key <> '' AND p.group_key = ?))"_s, { eventId, piece, get(u"piece"_s, piece).value(u"group_key"_s) }).toInt() > 0) {
            continue;
        }
        ok = ok && !m_store->create(u"event_item"_s, { { u"event_id"_s, eventId }, { u"piece_id"_s, piece },
                                                       { u"position"_s, ++position } }).isEmpty();
    }
    // (An event deleted meanwhile is there again with a new piece; with none of them nobody would see it)
    return write.end(ok && !get(u"event"_s, eventId).isEmpty());
}

bool DataService::addExternal(const QString &eventId, const QVariantMap &fields)
{
    Qupil::Store::Transaction write(m_store);
    const int position = scalar(u"SELECT COALESCE(MAX(position), -1) FROM event_item WHERE deleted = 0 AND event_id = ?"_s, { eventId }).toInt() + 1;
    const QString external = m_store->create(u"external_piece"_s, fields);
    const bool ok = !external.isEmpty()
                    && !m_store->create(u"event_item"_s, { { u"event_id"_s, eventId }, { u"external_id"_s, external },
                                                           { u"position"_s, position } }).isEmpty();
    return write.end(ok);
}

bool DataService::removeFromProgramme(const QString &itemId)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap item = m_store->get(u"event_item"_s, itemId);
    bool ok = m_store->remove(u"event_item"_s, itemId);
    if (!item.value(u"external_id"_s).toString().isEmpty())
        ok = ok && m_store->remove(u"external_piece"_s, item.value(u"external_id"_s).toString());
    return write.end(ok);
}

bool DataService::reorderProgramme(const QString &, const QStringList &itemIds)
{
    Qupil::Store::Transaction write(m_store);
    bool ok = true;
    for (int i = 0; i < itemIds.size(); ++i)
        ok = ok && m_store->update(u"event_item"_s, itemIds.at(i), { { u"position"_s, i } });
    return write.end(ok);
}

bool DataService::setEventState(const QString &id, int state, bool addActivities, bool finishPieces)
{
    Qupil::Store::Transaction write(m_store);
    const QVariantMap e = m_store->get(u"event"_s, id);
    if (e.isEmpty() || e.value(u"deleted"_s).toInt() != 0)
        return false;   // deleted on another device, its page is still open
    bool ok = m_store->update(u"event"_s, id, { { u"state"_s, state } });
    if (state == 1 && (addActivities || finishPieces)) {
        for (const QVariant &v : rows(u"SELECT i.*, p.group_key FROM event_item i JOIN piece p ON p.id = i.piece_id "
                                      u"WHERE i.deleted = 0 AND i.event_id = ?"_s, { id })) {
            // What was played is what the programme shows (programmeRow); the piece says who has it
            QVariantMap piece = programmeRow(e, v.toMap());
            if (piece.isEmpty())
                continue;
            piece.insert(u"group_key"_s, v.toMap().value(u"group_key"_s));
            const QString key = piece.value(u"group_key"_s).toString();
            const QVariantList copies = rows(
                u"SELECT p.id, p.state, m.student_id, l.kind FROM piece p JOIN membership m ON m.id = p.membership_id "
                u"LEFT JOIN lesson l ON l.id = m.lesson_id WHERE p.deleted = 0 AND p.group_key = ?"_s, { key });
            for (const QVariant &c : copies) {
                const QVariantMap copy = c.toMap();
                if (addActivities) {
                    const QString description = u"%1, %2: %3 - %4"_s.arg(e.value(u"title"_s).toString(), e.value(u"location"_s).toString(),
                                                                         piece.value(u"composer"_s).toString(), piece.value(u"title"_s).toString());
                    ok = ok && !m_store->create(u"activity"_s, {
                        { u"student_id"_s, copy.value(u"student_id"_s) }, { u"continuous"_s, 0 },
                        { u"description"_s, description }, { u"date"_s, e.value(u"date"_s) },
                        { u"single_kind"_s, copy.value(u"kind"_s).toInt() == 3 ? 1 : 0 } }).isEmpty();
                }
                if (finishPieces && copy.value(u"state"_s).toInt() != 4)   // finished before it keeps its day
                    ok = ok && m_store->update(u"piece"_s, copy.value(u"id"_s).toString(),
                                               { { u"state"_s, 4 }, { u"end_date"_s, todayIso() } });
            }
        }
    }
    return write.end(ok);
}

// ---------------------------------------------------------------------------- notices

QVariantList DataService::birthdays(int daysAhead, int daysBack) const
{
    const QDate today = Qupil::Clock::today();
    QList<QVariantMap> list;
    for (const QVariant &v : rows(u"SELECT id, forename, surname, birthday FROM student WHERE deleted = 0 AND birthday <> ''"_s)) {
        const QVariantMap row = v.toMap();
        const QDate b = QDate::fromString(row.value(u"birthday"_s).toString(), Qt::ISODate);
        if (!b.isValid())
            continue;
        // The coming one (or today), and the last one if it lies within daysBack
        QDate next = Qupil::Birthday::inYear(b, today.year());
        if (next < today)
            next = Qupil::Birthday::inYear(b, today.year() + 1);
        QDate last = Qupil::Birthday::inYear(b, today.year());
        if (last >= today)
            last = Qupil::Birthday::inYear(b, today.year() - 1);
        QList<QDate> dates;
        if (daysBack > 0 && last.daysTo(today) <= daysBack && last > b)
            dates << last;
        if (today.daysTo(next) <= daysAhead)
            dates << next;
        for (const QDate &date : dates) {
            QVariantMap m = row;
            const QString id = m.value(u"id"_s).toString();
            m.insert(u"name"_s, fullName(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
            m.insert(u"initials"_s, initials(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
            m.insert(u"days"_s, int(today.daysTo(date)));
            m.insert(u"date"_s, date.toString(Qt::ISODate));
            m.insert(u"turns"_s, date.year() - b.year());
            m.insert(u"greeted"_s, setting(u"birthday_greeted:"_s + id, QString()).toString() == date.toString(Qt::ISODate));
            list << m;
        }
    }
    std::sort(list.begin(), list.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a.value(u"days"_s).toInt() < b.value(u"days"_s).toInt();
    });
    QVariantList out;
    for (const QVariantMap &m : list)
        out << m;
    return out;
}

QVariantMap DataService::birthdayNote(const QString &studentId) const
{
    if (studentId.isEmpty() || setting(u"birthday_reminder"_s, 1).toInt() == 0)
        return {};
    const QVariantMap s = m_store->get(u"student"_s, studentId);
    const QDate birth = QDate::fromString(s.value(u"birthday"_s).toString(), Qt::ISODate);
    if (!birth.isValid() || s.value(u"deleted"_s).toInt() != 0)
        return {};
    const QDate today = Qupil::Clock::today();
    // Most birthdays are far away: no need to look for the last note
    const QDate thisYear = Qupil::Birthday::inYear(birth, today.year());
    const QDate last = thisYear <= today ? thisYear : Qupil::Birthday::inYear(birth, today.year() - 1);
    if (last.daysTo(today) > Qupil::Birthday::MaxDays)
        return {};
    const QDate lastNote = QDate::fromString(
        scalar(u"SELECT MAX(n.date) FROM note n JOIN membership m ON m.id = n.membership_id "
               u"WHERE n.deleted = 0 AND m.deleted = 0 AND m.student_id = ? AND n.date < ?"_s,
               { studentId, today.toString(Qt::ISODate) }).toString(), Qt::ISODate);
    const Qupil::Birthday::Note note = Qupil::Birthday::noteFor(birth, today, lastNote);
    if (note.kind == Qupil::Birthday::Kind::None)
        return {};
    const QString date = note.date.toString(Qt::ISODate);
    if (setting(u"birthday_greeted:"_s + studentId, QString()).toString() == date)
        return {};
    // "Samstag" within the last week, otherwise the date
    static const char *const weekdays[] = { "weekday.monday", "weekday.tuesday", "weekday.wednesday", "weekday.thursday",
                                            "weekday.friday", "weekday.saturday", "weekday.sunday" };
    QString when = formatDate(date, false);
    if (note.days <= 6) {
        when = qtTrId(weekdays[note.date.dayOfWeek() - 1]);
        const QLocale::Language language = uiLocale().language();
        if (language == QLocale::French || language == QLocale::Spanish)
            when = when.toLower();   // in the middle of a sentence
    }
    return { { u"kind"_s, note.kind == Qupil::Birthday::Kind::Today ? u"today"_s : u"past"_s },
             { u"date"_s, date },
             { u"when"_s, when },
             { u"turns"_s, note.turns },
             { u"days"_s, note.days },
             { u"forename"_s, s.value(u"forename"_s) },
             { u"name"_s, fullName(s.value(u"forename"_s).toString(), s.value(u"surname"_s).toString()) } };
}

void DataService::greetBirthday(const QString &studentId)
{
    Qupil::Store::Transaction write(m_store);
    // The date of the birthday: next year's birthday shows again
    const QString date = birthdayNote(studentId).value(u"date"_s).toString();
    if (!date.isEmpty())
        write.end(setSetting(u"birthday_greeted:"_s + studentId, date));
}

QVariantList DataService::reminders() const
{
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT r.*, s.forename, s.surname, l.name AS lesson_name, l.kind AS lesson_kind, "
                                  u"l.weekday AS lesson_weekday, l.start_time AS lesson_start, l.irregular AS lesson_irregular "
                                  u"FROM reminder r LEFT JOIN student s ON s.id = r.student_id "
                                  u"LEFT JOIN lesson l ON l.id = r.lesson_id AND l.deleted = 0 "
                                  u"WHERE r.deleted = 0 ORDER BY r.mode, r.text COLLATE NOCASE"_s)) {
        QVariantMap m = v.toMap();
        m.insert(u"studentName"_s, fullName(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
        // Mode 3: the lesson with its day and time ("Streichquartett", "Fr 16:00")
        const bool weekly = m.value(u"lesson_irregular"_s).toInt() == 0 && !m.value(u"lesson_start"_s).toString().isEmpty();
        m.insert(u"lessonDay"_s, weekly ? dayAndTime(m.value(u"lesson_weekday"_s).toInt(), m.value(u"lesson_start"_s).toString(), false)
                                        : QString());
        out << m;
    }
    return out;
}

QVariantList DataService::reminderLessons() const
{
    QVariantList out;
    // Who is in each active lesson (first names for groups, the full name for one student)
    QHash<QString, QStringList> forenames, fullNames;
    for (const QVariant &v : rows(u"SELECT m.lesson_id, s.forename, s.surname FROM membership m JOIN student s ON s.id = m.student_id "
                                  u"WHERE m.deleted = 0 AND s.deleted = 0 AND (m.end_date = '' OR m.end_date > ?) "
                                  u"ORDER BY s.forename COLLATE NOCASE, s.surname COLLATE NOCASE"_s, { todayIso() })) {
        const QVariantMap r = v.toMap();
        const QString lesson = r.value(u"lesson_id"_s).toString();
        forenames[lesson] << r.value(u"forename"_s).toString();
        fullNames[lesson] << fullName(r.value(u"forename"_s).toString(), r.value(u"surname"_s).toString());
    }
    for (const QVariant &v : rows(u"SELECT id, name, kind, auto_name, weekday, start_time, end_time, irregular FROM lesson "
                                  u"WHERE deleted = 0 AND active = 1 "
                                  u"ORDER BY irregular, weekday, start_time, name COLLATE NOCASE"_s)) {
        QVariantMap l = v.toMap();
        const QString id = l.value(u"id"_s).toString();
        const int kind = l.value(u"kind"_s).toInt();
        const bool weekly = l.value(u"irregular"_s).toInt() == 0 && !l.value(u"start_time"_s).toString().isEmpty();
        const QStringList names = fullNames.value(id);
        // An automatic name says little ("EU-45-Rau-LenMus"): the student, or the first names of a group
        QString title = l.value(u"name"_s).toString();
        if (l.value(u"auto_name"_s).toInt() != 0 && kind == 1 && names.size() == 1)
            title = names.first();
        else if (l.value(u"auto_name"_s).toInt() != 0 && kind == 2 && !names.isEmpty() && names.size() <= 4)
            title = forenames.value(id).join(u", "_s);
        const QTime start = QTime::fromString(l.value(u"start_time"_s).toString(), u"hh:mm"_s);
        const QTime end = QTime::fromString(l.value(u"end_time"_s).toString(), u"hh:mm"_s);
        const int minutes = start.isValid() && end.isValid() ? start.secsTo(end) / 60 : 0;
        l.insert(u"title"_s, title);
        l.insert(u"students"_s, names);
        l.insert(u"initials"_s, kind == 1 && names.size() == 1 ? names.first().split(u' ').first().left(1)
                                                                    + names.first().split(u' ').last().left(1)
                                                              : QString());
        l.insert(u"minutes"_s, minutes);
        l.insert(u"day"_s, weekly ? dayAndTime(l.value(u"weekday"_s).toInt(), {}, false) : QString());
        l.insert(u"dayLong"_s, weekly ? dayAndTime(l.value(u"weekday"_s).toInt(), {}, true) : qtTrId("common.irregular"));
        l.insert(u"time"_s, weekly ? l.value(u"start_time"_s).toString() : QString());
        l.insert(u"label"_s, title + u" · "_s
                                 + (weekly ? dayAndTime(l.value(u"weekday"_s).toInt(), l.value(u"start_time"_s).toString(), false)
                                           : qtTrId("common.irregular")));
        out << l;
    }
    return out;
}

QVariantList DataService::recitalCandidates() const
{
    const bool soloOnly = setting(u"recital_check_solo_only"_s, 1).toInt() != 0;
    const QDate today = Qupil::Clock::today();
    QList<QVariantMap> list;
    for (const QVariant &v : rows(u"SELECT id, forename, surname, recital_interval, first_lesson FROM student "
                                  u"WHERE deleted = 0 AND recital_interval > 0"_s)) {
        QVariantMap s = v.toMap();
        const QString id = s.value(u"id"_s).toString();
        const int interval = s.value(u"recital_interval"_s).toInt();
        if (interval <= 0 || interval >= int(std::size(kIntervalDays)))
            continue;
        if (scalar(u"SELECT COUNT(*) FROM membership WHERE deleted = 0 AND student_id = ? AND (end_date = '' OR end_date > ?)"_s,
                   { id, todayIso() }).toInt() == 0)
            continue;
        // Already in a programme, with a piece they have
        if (scalar(u"SELECT COUNT(*) FROM event_item i JOIN piece p ON p.id = i.piece_id "
                   u"JOIN piece c ON c.deleted = 0 AND c.group_key = p.group_key JOIN membership m ON m.id = c.membership_id "
                   u"JOIN event e ON e.id = i.event_id "
                   u"WHERE i.deleted = 0 AND e.deleted = 0 AND e.state = 0 AND m.student_id = ?"_s, { id }).toInt() > 0)
            continue;
        const QString last = scalar(soloOnly
                                        ? u"SELECT MAX(date) FROM activity WHERE deleted = 0 AND continuous = 0 AND single_kind = 0 AND student_id = ?"_s
                                        : u"SELECT MAX(date) FROM activity WHERE deleted = 0 AND continuous = 0 AND single_kind IN (0, 1) AND student_id = ?"_s,
                                    { id }).toString();
        QDate reference = QDate::fromString(last, Qt::ISODate);
        if (!reference.isValid())
            reference = QDate::fromString(s.value(u"first_lesson"_s).toString(), Qt::ISODate);
        if (!reference.isValid())
            continue;
        const int ago = int(reference.daysTo(today));
        if (ago <= kIntervalDays[interval])
            continue;
        s.insert(u"name"_s, fullName(s.value(u"forename"_s).toString(), s.value(u"surname"_s).toString()));
        s.insert(u"initials"_s, initials(s.value(u"forename"_s).toString(), s.value(u"surname"_s).toString()));
        s.insert(u"days"_s, ago);
        s.insert(u"lastDate"_s, reference.toString(Qt::ISODate));
        s.insert(u"hasRecital"_s, !last.isEmpty());
        list << s;
    }
    std::sort(list.begin(), list.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a.value(u"days"_s).toInt() > b.value(u"days"_s).toInt();
    });
    QVariantList out;
    for (const QVariantMap &m : list)
        out << m;
    return out;
}

// ---------------------------------------------------------------------------- ensemble candidates

QVariantMap DataService::ensembleCandidates() const
{
    QList<QVariantMap> list;
    int active = 0;
    for (const QVariant &v : rows(u"SELECT id, forename, surname FROM student WHERE deleted = 0 AND ensemble_expected = 1"_s)) {
        QVariantMap s = v.toMap();
        const QString id = s.value(u"id"_s).toString();
        if (scalar(u"SELECT COUNT(*) FROM membership WHERE deleted = 0 AND student_id = ? AND (end_date = '' OR end_date > ?)"_s,
                   { id, todayIso() }).toInt() == 0)
            continue;
        // The latest ensemble (continuous activity of kind 0); open end = still playing
        const QVariantList last = rows(u"SELECT description, end_date FROM activity WHERE deleted = 0 AND continuous = 1 "
                                       u"AND continuous_kind = 0 AND student_id = ? "
                                       u"ORDER BY CASE WHEN end_date = '' THEN 1 ELSE 0 END DESC, end_date DESC LIMIT 1"_s, { id });
        const QVariantMap ensemble = last.isEmpty() ? QVariantMap() : last.first().toMap();
        const QString end = ensemble.value(u"end_date"_s).toString();
        if (!ensemble.isEmpty() && (end.isEmpty() || end > todayIso())) {   // open or still running
            ++active;
            continue;
        }
        s.insert(u"name"_s, fullName(s.value(u"forename"_s).toString(), s.value(u"surname"_s).toString()));
        s.insert(u"initials"_s, initials(s.value(u"forename"_s).toString(), s.value(u"surname"_s).toString()));
        s.insert(u"lastDate"_s, ensemble.value(u"end_date"_s).toString());
        s.insert(u"lastEnsemble"_s, ensemble.value(u"description"_s).toString());
        list << s;
    }
    std::sort(list.begin(), list.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a.value(u"lastDate"_s).toString() > b.value(u"lastDate"_s).toString();
    });
    QVariantList out;
    for (const QVariantMap &m : list)
        out << m;
    return { { u"candidates"_s, out }, { u"active"_s, active } };
}

// ---------------------------------------------------------------------------- library

int DataService::nextLibraryNumber() const
{
    return scalar(u"SELECT COALESCE(MAX(number), 0) FROM library_item WHERE deleted = 0"_s).toInt() + 1;
}

QVariantList DataService::libraryItems(int mode, const QString &filter) const
{
    QString where = u"l.deleted = 0"_s;
    if (mode == 1)
        where += u" AND (l.lent_to = '' OR s.id IS NULL)"_s;
    else if (mode == 2)
        where += u" AND l.lent_to <> '' AND s.id IS NOT NULL"_s;
    QVariantList out;
    const QString needle = filter.trimmed();
    QCollator collator(uiLocale());
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    QList<QVariantMap> list;
    for (const QVariant &v : rows(u"SELECT l.*, s.forename, s.surname FROM library_item l "
                                  u"LEFT JOIN student s ON s.id = l.lent_to AND s.deleted = 0 WHERE "_s + where)) {
        QVariantMap m = v.toMap();
        const bool lent = !m.value(u"surname"_s).isNull() || !m.value(u"forename"_s).isNull();
        const QString borrower = lent ? fullName(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()) : QString();
        m.insert(u"lent"_s, lent);
        m.insert(u"borrower"_s, borrower);
        if (!needle.isEmpty()) {
            const int number = m.value(u"number"_s).toInt();
            const QString haystack = m.value(u"author"_s).toString() + u' ' + m.value(u"title"_s).toString() + u' '
                                     + m.value(u"publisher"_s).toString() + u' ' + borrower
                                     + (number > 0 ? u' ' + QString::number(number).rightJustified(4, u'0') : QString());
            if (!haystack.contains(needle, Qt::CaseInsensitive))
                continue;
        }
        list << m;
    }
    std::sort(list.begin(), list.end(), [&collator](const QVariantMap &a, const QVariantMap &b) {
        const int c = collator.compare(a.value(u"author"_s).toString(), b.value(u"author"_s).toString());
        return c != 0 ? c < 0 : collator.compare(a.value(u"title"_s).toString(), b.value(u"title"_s).toString()) < 0;
    });
    for (const QVariantMap &m : list)
        out << m;
    return out;
}

int DataService::lentCount() const
{
    return scalar(u"SELECT COUNT(*) FROM library_item l JOIN student s ON s.id = l.lent_to AND s.deleted = 0 "
                  u"WHERE l.deleted = 0"_s).toInt();
}

bool DataService::lendLibraryItem(const QString &itemId, const QString &studentId, const QString &since)
{
    return m_store->update(u"library_item"_s, itemId, { { u"lent_to"_s, studentId },
                                                        { u"lent_since"_s, since.isEmpty() ? todayIso() : since } });
}

bool DataService::returnLibraryItem(const QString &itemId)
{
    // lent_since stays: when it was lent the last time
    return m_store->update(u"library_item"_s, itemId, { { u"lent_to"_s, QString() } });
}

QStringList DataService::libraryAuthors() const
{
    QStringList out;
    for (const QVariant &v : rows(u"SELECT DISTINCT author FROM library_item WHERE deleted = 0 AND author <> '' "
                                  u"ORDER BY author COLLATE NOCASE"_s))
        out << v.toMap().value(u"author"_s).toString();
    return out;
}

QStringList DataService::libraryPublishers() const
{
    QStringList out;
    for (const QVariant &v : rows(u"SELECT DISTINCT publisher FROM library_item WHERE deleted = 0 AND publisher <> '' "
                                  u"ORDER BY publisher COLLATE NOCASE"_s))
        out << v.toMap().value(u"publisher"_s).toString();
    return out;
}

// ---------------------------------------------------------------------------- instruments

QVariantMap DataService::instrumentOverview() const
{
    QVariantList students;
    QMap<QString, int> byInstrument;
    QMap<QString, int> bySize;
    int rental = 0;
    int nextSize = 0;
    for (const QVariant &v : rows(u"SELECT id, forename, surname, birthday, instrument, instrument_size, rental, "
                                  u"rental_desc, rental_since, next_size FROM student WHERE deleted = 0 "
                                  u"AND (instrument <> '' OR instrument_size <> '' OR rental = 1) "
                                  u"ORDER BY surname COLLATE NOCASE, forename COLLATE NOCASE"_s)) {
        QVariantMap m = v.toMap();
        m.insert(u"name"_s, listName(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
        m.insert(u"initials"_s, initials(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
        const QString instrument = m.value(u"instrument"_s).toString();
        const QString size = m.value(u"instrument_size"_s).toString();
        if (!instrument.isEmpty())
            ++byInstrument[instrument];
        if (!size.isEmpty())
            ++bySize[size];
        rental += m.value(u"rental"_s).toInt() == 1;
        nextSize += m.value(u"next_size"_s).toInt() == 1;
        students << m;
    }
    auto counts = [](const QMap<QString, int> &map) {
        QVariantList out;
        for (auto it = map.cbegin(); it != map.cend(); ++it)
            out << QVariantMap { { u"name"_s, it.key() }, { u"count"_s, it.value() } };
        return out;
    };
    return { { u"students"_s, students }, { u"byInstrument"_s, counts(byInstrument) },
             { u"bySize"_s, counts(bySize) }, { u"rentalCount"_s, rental }, { u"nextSizeCount"_s, nextSize } };
}

// ---------------------------------------------------------------------------- archives

QVariantList DataService::studentArchive() const
{
    QVariantList out;
    for (const QVariant &v : rows(u"SELECT id, forename, surname, archived_on FROM student_archive WHERE deleted = 0 "
                                  u"ORDER BY surname COLLATE NOCASE, forename COLLATE NOCASE"_s)) {
        QVariantMap m = v.toMap();
        m.insert(u"name"_s, listName(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
        m.insert(u"initials"_s, initials(m.value(u"forename"_s).toString(), m.value(u"surname"_s).toString()));
        out << m;
    }
    return out;
}

QVariantList DataService::eventArchive() const
{
    // Titles start with "yyyy-MM-dd_HH:mm" (as in Qupil 1.x): newest first
    return rows(u"SELECT id, title FROM event_archive WHERE deleted = 0 ORDER BY title DESC"_s);
}

// ---------------------------------------------------------------------------- CSV import

namespace {

const char *const kCsvFields[] = { "mobile", "phone", "email", "forename", "surname", "birthday", "zip", "city", "street" };

//! Words that column titles of common address books contain (several languages)
QStringList csvPatterns(const QString &field)
{
    if (field == u"forename"_s)
        return { u"first name"_s, u"firstname"_s, u"given name"_s, u"vorname"_s, u"prénom"_s, u"prenom"_s, u"nombre"_s };
    if (field == u"surname"_s)
        return { u"last name"_s, u"lastname"_s, u"surname"_s, u"family name"_s, u"nachname"_s, u"familienname"_s,
                 u"nom de famille"_s, u"apellido"_s, u"nom"_s };
    if (field == u"birthday"_s)
        return { u"birthday"_s, u"birth"_s, u"geburtstag"_s, u"geburtsdatum"_s, u"anniversaire"_s, u"naissance"_s,
                 u"cumpleaños"_s, u"nacimiento"_s };
    if (field == u"street"_s)
        return { u"street"_s, u"straße"_s, u"strasse"_s, u"adresse"_s, u"address"_s, u"rue"_s, u"calle"_s, u"dirección"_s };
    if (field == u"zip"_s)
        return { u"zip"_s, u"postal"_s, u"postcode"_s, u"plz"_s, u"postleitzahl"_s, u"code postal"_s, u"código postal"_s };
    if (field == u"city"_s)
        return { u"city"_s, u"town"_s, u"ort"_s, u"stadt"_s, u"ville"_s, u"ciudad"_s };
    if (field == u"email"_s)
        return { u"mail"_s };
    if (field == u"mobile"_s)
        return { u"mobile"_s, u"cell"_s, u"handy"_s, u"mobil"_s, u"portable"_s, u"móvil"_s };
    if (field == u"phone"_s)
        return { u"phone"_s, u"telefon"_s, u"téléphone"_s, u"teléfono"_s, u"tel"_s };
    return {};
}

QByteArray readFile(const QUrl &url)
{
    QFile f(url.isLocalFile() ? url.toLocalFile() : url.toString());   // content:// on Android
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll();
}

} // namespace

QVariantMap DataService::readCsv(const QUrl &file, bool utf8) const
{
    const QByteArray data = readFile(file);
    if (data.isEmpty())
        return { { u"error"_s, u"open"_s } };
    const auto table = Qupil::Csv::parse(data, utf8);
    if (!table)
        return { { u"error"_s, u"separator"_s } };
    QVariantMap suggested;
    QSet<int> taken;
    for (const char *f : kCsvFields) {
        const QString field = QString::fromLatin1(f);
        int column = -1;
        for (const QString &pattern : csvPatterns(field)) {
            for (int i = 0; i < table->headers.size() && column < 0; ++i) {
                if (taken.contains(i))
                    continue;
                const QString header = table->headers.at(i).toLower();
                // "nom" and "tel" only as whole words (not "Nombre", "Hotel")
                const bool word = pattern.size() <= 3;
                const bool match = word ? QRegularExpression(u"\\b"_s + QRegularExpression::escape(pattern) + u"\\b"_s,
                                                             QRegularExpression::UseUnicodePropertiesOption)
                                              .match(header).hasMatch()
                                        : header.contains(pattern);
                if (match)
                    column = i;
            }
            if (column >= 0)
                break;
        }
        if (column >= 0)
            taken.insert(column);
        suggested.insert(field, column);
    }
    return { { u"headers"_s, table->headers }, { u"count"_s, table->rows.size() }, { u"suggested"_s, suggested },
             { u"error"_s, QString() } };
}

int DataService::importCsv(const QUrl &file, bool utf8, const QVariantMap &mapping)
{
    const auto table = Qupil::Csv::parse(readFile(file), utf8);
    if (!table)
        return 0;
    Qupil::Store::Transaction write(m_store);   // after the file is read: the sync waits meanwhile
    auto value = [&mapping](const QStringList &row, const char *field) {
        const int column = mapping.value(QString::fromLatin1(field), -1).toInt();
        return column >= 0 && column < row.size() ? row.at(column).trimmed() : QString();
    };
    int count = 0;
    for (const QStringList &row : table->rows) {
        const QString forename = value(row, "forename");
        const QString surname = value(row, "surname");
        if (forename.isEmpty() && surname.isEmpty())
            continue;   // no name, no student
        const QString street = value(row, "street");
        const QString place = (value(row, "zip") + u' ' + value(row, "city")).trimmed();
        QStringList address;
        if (!street.isEmpty())
            address << street;
        if (!place.isEmpty())
            address << place;
        m_store->create(u"student"_s, { { u"forename"_s, forename }, { u"surname"_s, surname },
                                        { u"birthday"_s, Qupil::Csv::isoDate(value(row, "birthday")) },
                                        { u"address"_s, address.join(u", "_s) }, { u"email"_s, value(row, "email") },
                                        { u"phone"_s, value(row, "phone") }, { u"mobile"_s, value(row, "mobile") },
                                        { u"first_lesson"_s, todayIso() } });
        ++count;
    }
    return write.end(true) ? count : 0;
}

