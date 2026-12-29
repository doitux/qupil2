// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "StudentApp.h"

#include "AnswerMerge.h"
#include "OldAppName.h"

#include "Crypto.h"
#include "QrScanner.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QRandomGenerator>
#include <QThread>
#include <QUuid>

#include <optional>

using namespace Qt::StringLiterals;
namespace Booklet = Qupil::Booklet;

namespace {

QString s_dataDir;
QDate s_today;
qint64 s_clockOffset = 0;

// A goodbye that cannot be sent (no network, the app closed) is tried again this long
constexpr int kGoodbyeDays = 30;
// Answers and practice days are sent again with every upload this long (the teacher's Qupil
// keeps the days as long, DataServiceBooklet.cpp)
constexpr int kAnswerDays = 120;

bool isTaskBook(const QJsonObject &booklet)
{
    return booklet.value(u"format"_s).toInt() >= 2;
}

QString answerKey(const QString &task, const QString &round)
{
    return task + u'~' + round;
}

QString dataDir()
{
    if (!s_dataDir.isEmpty())
        return s_dataDir;
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString stateFile()
{
    return dataDir() + u"/student.json"_s;
}

qint64 nowMs()
{
    return QDateTime::currentMSecsSinceEpoch() + s_clockOffset;
}

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).remove(u'-');
}

} // namespace

StudentApp::StudentApp(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
    m_uploadTimer.setSingleShot(true);
    m_uploadTimer.setInterval(2500);
    connect(&m_uploadTimer, &QTimer::timeout, this, &StudentApp::sendPending);
    load();
    // Going to the background: send what is still waiting, refresh when coming back
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationSuspended || state == Qt::ApplicationInactive)
            sendPending();
        else if (state == Qt::ApplicationActive)
            refresh();
    });
}

StudentApp::~StudentApp() = default;

StudentApp *StudentApp::instance()
{
    static StudentApp *app = new StudentApp(qGuiApp);
    return app;
}

StudentApp *StudentApp::create(QQmlEngine *, QJSEngine *)
{
    StudentApp *app = instance();
    QJSEngine::setObjectOwnership(app, QJSEngine::CppOwnership);
    return app;
}

void StudentApp::setDataDir(const QString &dir)
{
    s_dataDir = dir;
}

void StudentApp::setToday(const QDate &today)
{
    s_today = today;
}

void StudentApp::setClockOffset(qint64 ms)
{
    s_clockOffset = ms;
}

QDate StudentApp::today()
{
    return s_today.isValid() ? s_today : QDate::currentDate();
}

QString StudentApp::version() const
{
    return QCoreApplication::applicationVersion();
}

QString StudentApp::build() const
{
#ifdef QUPIL_STUDENT_BUILD
    return QStringLiteral(QUPIL_STUDENT_BUILD);
#else
    return u"dev"_s;
#endif
}

QString StudentApp::versionText() const
{
    return version() + u" ("_s + build() + u')';
}

void StudentApp::copyVersion() const
{
    // The English name: the same in every language, for a report to the developers
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(u"Qupil Practice "_s + versionText());
}

void StudentApp::restart()
{
    m_uploadTimer.stop();
    m_teachers.clear();
    m_leaving.clear();
    load();
    emit changed();
}

// ---------------------------------------------------------------------------- state on disk

void StudentApp::load()
{
    QFile file(stateFile());
    QJsonObject root;
    if (file.open(QIODevice::ReadOnly))
        root = QJsonDocument::fromJson(file.readAll()).object();
    m_deviceId = root.value(u"device"_s).toString();
    if (m_deviceId.isEmpty())
        m_deviceId = newId().left(16);
    m_lastFile = qint64(root.value(u"lastFile"_s).toDouble());
    m_current = root.value(u"current"_s).toInt();
    const auto read = [](const QJsonValue &v) -> std::optional<Teacher> {
        const QJsonObject o = v.toObject();
        Teacher t;
        t.demo = o.value(u"demo"_s).toBool();
        if (!t.demo) {
            const auto link = Booklet::decodeLink(o.value(u"link"_s).toString());
            if (!link)
                return std::nullopt;
            t.link = *link;
            t.id = link->id();
        } else {
            t.id = u"demo"_s;
        }
        t.booklet = t.demo ? demoBooklet() : o.value(u"booklet"_s).toObject();
        t.fetched = QDateTime::fromString(o.value(u"fetched"_s).toString(), Qt::ISODate);
        t.feedback = o.value(u"feedback"_s).toObject();
        t.answers = o.value(u"answers"_s).toObject();
        t.days = o.value(u"days"_s).toObject();
        t.questions = o.value(u"questions"_s).toArray();
        t.changedAt = qint64(o.value(u"changedAt"_s).toDouble());
        t.sentAt = qint64(o.value(u"sentAt"_s).toDouble());
        t.sentState = qint64(o.value(u"sentState"_s).toDouble());
        t.since = qint64(o.value(u"since"_s).toDouble());
        t.said = o.value(u"said"_s).toBool();
        t.left = qint64(o.value(u"left"_s).toDouble());
        t.legacy = o.value(u"legacy"_s).toBool();
        return t;
    };
    for (const QJsonValue &v : root.value(u"teachers"_s).toArray())
        if (const auto t = read(v))
            m_teachers.append(*t);
    // A goodbye that could not be sent: tried again for a month, then dropped
    for (const QJsonValue &v : root.value(u"leaving"_s).toArray())
        if (const auto t = read(v); t && !t->demo && t->left > nowMs() - kGoodbyeDays * 24LL * 3600 * 1000)
            m_leaving.append(*t);
    if (m_current >= m_teachers.size())
        m_current = 0;
}

qint64 StudentApp::lastFileOfAnOlderApp() const
{
    // An app from before phase 4 did not note the time in the name of its last file. When the
    // clock was ahead then and is right now, everything else it noted is later than now: the
    // next file gets a name after that (the upload took a moment, hence the minute). Asked before
    // every upload: the clock can be put right long after the update (review round 5)
    qint64 last = 0;
    for (const QList<Teacher> *list : {&m_teachers, &m_leaving})
        for (const Teacher &t : *list)
            last = std::max({last, t.changedAt, t.sentAt, t.sentState, t.since, t.left, t.fetched.isValid() ? t.fetched.toMSecsSinceEpoch() : 0});
    return last > nowMs() ? last + 60000 : 0;
}

void StudentApp::save() const
{
    const auto write = [](const Teacher &t) {
        QJsonObject o{{u"demo"_s, t.demo},
                      {u"fetched"_s, t.fetched.toString(Qt::ISODate)},
                      {u"feedback"_s, t.feedback},
                      {u"answers"_s, t.answers},
                      {u"days"_s, t.days},
                      {u"questions"_s, t.questions},
                      {u"changedAt"_s, double(t.changedAt)},
                      {u"sentAt"_s, double(t.sentAt)},
                      {u"sentState"_s, double(t.sentState)},
                      {u"since"_s, double(t.since)},
                      {u"legacy"_s, t.legacy},   // started without a connection: where uploads go
                      {u"said"_s, t.said}};
        if (!t.demo) {
            o.insert(u"link"_s, Booklet::encodeLink(t.link));
            o.insert(u"booklet"_s, t.booklet);
        }
        if (t.left > 0) {
            o.insert(u"left"_s, double(t.left));
            o.remove(u"booklet"_s);   // the tasks are gone from this device
        }
        return o;
    };
    QJsonArray teachers, leaving;
    for (const Teacher &t : m_teachers)
        teachers.append(write(t));
    for (const Teacher &t : m_leaving)
        leaving.append(write(t));
    QJsonObject root{{u"device"_s, m_deviceId}, {u"lastFile"_s, double(m_lastFile)}, {u"current"_s, m_current}, {u"teachers"_s, teachers}};
    if (!leaving.isEmpty())
        root.insert(u"leaving"_s, leaving);
    QDir().mkpath(dataDir());
    QSaveFile file(stateFile());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
        file.commit();
    }
}

// ---------------------------------------------------------------------------- what QML sees

StudentApp::Teacher *StudentApp::find(const QString &id)
{
    for (Teacher &t : m_teachers)
        if (t.id == id)
            return &t;
    return nullptr;
}

StudentApp::Teacher *StudentApp::currentTeacher()
{
    return m_current >= 0 && m_current < m_teachers.size() ? &m_teachers[m_current] : nullptr;
}

const StudentApp::Teacher *StudentApp::currentTeacher() const
{
    return m_current >= 0 && m_current < m_teachers.size() ? &m_teachers[m_current] : nullptr;
}

QVariantList StudentApp::teachers() const
{
    QVariantList list;
    for (const Teacher &t : m_teachers) {
        list.append(QVariantMap{{u"id"_s, t.id},
                                {u"teacher"_s, t.booklet.value(u"teacher"_s).toString()},
                                {u"student"_s, t.booklet.value(u"student"_s).toString()},
                                {u"instrument"_s, t.booklet.value(u"instrument"_s).toString()},
                                {u"updated"_s, t.fetched},
                                {u"error"_s, t.error},
                                {u"demo"_s, t.demo},
                                {u"empty"_s, t.booklet.isEmpty()}});
    }
    return list;
}

void StudentApp::setCurrentIndex(int index)
{
    if (index == m_current || index < 0 || index >= m_teachers.size())
        return;
    m_current = index;
    save();
    emit changed();
}

QJsonObject StudentApp::feedbackFor(const Teacher &teacher, const QString &taskId)
{
    // In the old book beside a new one the name holds the round: the same answer as there
    if (const auto [task, round] = Booklet::taskAndRoundOf(taskId); !task.isEmpty())
        return answerFor(teacher, task, round);
    // The book of today: the teacher's Qupil sends back what it received (also from the student's
    // other devices); per part whatever is newer wins. How old each part is stands beside it; from a
    // teacher's Qupil of before it does not, then all are as old as the whole
    QJsonObject echo = Booklet::fromOldApp(teacher.booklet.value(u"feedback"_s).toObject().value(taskId).toObject());
    if (const QJsonObject times = echoTimes(teacher, taskId); !times.isEmpty())
        echo.insert(u"times"_s, times);
    return Booklet::mergeAnswers({Booklet::fromOldApp(teacher.feedback.value(taskId).toObject()), echo});
}

QJsonObject StudentApp::echoTimes(const Teacher &teacher, const QString &taskId)
{
    return teacher.booklet.value(u"feedbackTimes"_s).toObject().value(taskId).toObject();
}

bool StudentApp::knowsNotAtAll(const Teacher &teacher, const QString &taskId)
{
    // The new book, or the old one beside it (the name holds a round)
    return isTaskBook(teacher.booklet) || !Booklet::taskAndRoundOf(taskId).first.isEmpty();
}

QString StudentApp::roundOf(const Teacher &teacher, const QString &taskId)
{
    for (const QJsonValue &cv : teacher.booklet.value(u"cards"_s).toArray()) {
        const QJsonObject card = cv.toObject();
        for (const QJsonValue &tv : card.value(u"tasks"_s).toArray())
            if (tv.toObject().value(u"id"_s).toString() == taskId)
                return tv.toObject().value(u"answer"_s).toBool() ? card.value(u"round"_s).toString() : QString();
    }
    return {};
}

QJsonObject StudentApp::answerFor(const Teacher &teacher, const QString &taskId, const QString &round)
{
    // Per part the newest word of what this device said – also before it was updated, under the name
    // of the old booklet – and what the teacher sends back; put together as the teacher's Qupil does
    QJsonObject before = Booklet::fromOldApp(teacher.feedback.value(Booklet::oldAppName(taskId, round)).toObject());
    // As the teacher's Qupil takes it in: an old app does not know "not at all"
    QJsonObject times{{u"old"_s, true}};
    for (const QString &part : Booklet::answerParts())
        if (const double at = Booklet::saidAt(before, part); at > 0)
            times.insert(part, at);
    before.insert(u"times"_s, times);
    QList<QJsonObject> said{before, teacher.answers.value(answerKey(taskId, round)).toObject()};
    for (const QJsonValue &v : teacher.booklet.value(u"answers"_s).toArray())
        if (v.toObject().value(u"task"_s).toString() == taskId && v.toObject().value(u"round"_s).toString() == round)
            said.append(v.toObject());
    return Booklet::mergeAnswers(said);
}

QJsonObject StudentApp::dayFor(const Teacher &teacher, const QString &day)
{
    const QJsonObject mine = teacher.days.value(day).toObject();
    const QJsonObject theirs = Booklet::wordOfADay(teacher.booklet.value(u"days"_s).toObject().value(day).toObject());
    return Booklet::dayCounts(theirs, mine) ? theirs : mine;
}

void StudentApp::dropOldAnswers(Teacher &teacher)
{
    const double oldest = double(nowMs() - kAnswerDays * 24LL * 3600 * 1000);
    for (QJsonObject *list : {&teacher.answers, &teacher.days})
        for (const QString &key : list->keys())
            if (list->value(key).toObject().value(u"at"_s).toDouble() < oldest)
                list->remove(key);
}

//! The parts of a task both formats have in common for the page: the open points stand there at
//! once, the done ones are folded (decision 24.12.2026)
QVariantMap StudentApp::taskForQml(const QJsonObject &task)
{
    QVariantMap out = task.toVariantMap();
    QStringList open, done;
    for (const QJsonValue &v : task.value(u"hints"_s).toArray())
        open << v.toString();
    for (const QJsonValue &v : task.value(u"points"_s).toArray()) {
        const QJsonObject p = v.toObject();
        (p.value(u"done"_s).toString().isEmpty() ? open : done) << p.value(u"text"_s).toString();
    }
    out.remove(u"hints"_s);
    out.remove(u"points"_s);
    out.insert(u"open"_s, open);
    out.insert(u"doneItems"_s, done);
    return out;
}

void StudentApp::addTasks(const Teacher &teacher, QVariantMap &out) const
{
    const QJsonObject &b = teacher.booklet;
    QVariantList groups, paused, finished;
    if (isTaskBook(b)) {
        // What is on, per lesson; paused and finished tasks of all lessons together below
        for (const QJsonValue &cv : b.value(u"cards"_s).toArray()) {
            const QJsonObject card = cv.toObject();
            const QString round = card.value(u"round"_s).toString();
            QVariantList running;
            for (const QJsonValue &tv : card.value(u"tasks"_s).toArray()) {
                QVariantMap task = taskForQml(tv.toObject());
                const QString state = task.value(u"state"_s).toString();
                // For "open since": the lesson of the round; what no round asks about was added to the last one
                const bool added = state == u"active" && !task.value(u"answer"_s).toBool() && card.contains(u"last"_s);
                task.insert(u"date"_s, card.value(added ? u"last"_s : u"date"_s).toString());
                task.insert(u"fourSteps"_s, true);
                if (state == u"paused") {
                    paused.append(task);
                } else if (state == u"done") {
                    finished.append(task);
                } else {
                    const QJsonObject answer = task.value(u"answer"_s).toBool()
                                                   ? answerFor(teacher, task.value(u"id"_s).toString(), round) : QJsonObject();
                    task.insert(u"practiced"_s, answer.value(u"practised"_s).toInt());
                    task.insert(u"works"_s, answer.value(u"works"_s).toInt());
                    task.insert(u"done"_s, answer.value(u"done"_s).toBool());
                    running.append(task);
                }
            }
            if (!running.isEmpty())
                groups.append(QVariantMap{{u"lesson"_s, card.value(u"lesson"_s).toString()},
                                          {u"weekdays"_s, card.value(u"weekdays"_s).toArray().toVariantList()},
                                          {u"start"_s, card.value(u"start"_s).toString()},
                                          {u"tasks"_s, running}});
        }
    } else {
        // Format 1: by lesson, newest first
        QMap<QString, QVariantList> byDate;
        for (const QJsonValue &v : b.value(u"tasks"_s).toArray()) {
            QVariantMap task = taskForQml(v.toObject());
            const QJsonObject fb = feedbackFor(teacher, task.value(u"id"_s).toString());
            // (false: a task no round asks about, DataService::practiceBookletForOldApps)
            task.insert(u"answer"_s, v.toObject().value(u"answer"_s).toBool(true));
            task.insert(u"fourSteps"_s, knowsNotAtAll(teacher, task.value(u"id"_s).toString()));
            task.insert(u"practiced"_s, fb.value(u"practised"_s).toInt());
            task.insert(u"works"_s, fb.value(u"works"_s).toInt());
            task.insert(u"done"_s, fb.value(u"done"_s).toBool());
            byDate[task.value(u"date"_s).toString()].append(task);
        }
        for (auto it = byDate.constEnd(); it != byDate.constBegin();) {
            --it;
            groups.append(QVariantMap{{u"date"_s, it.key()}, {u"tasks"_s, it.value()}});
        }
    }
    for (const QString &raw : {u"cards"_s, u"answers"_s, u"days"_s, u"tasks"_s, u"feedbackTimes"_s})
        out.remove(raw);
    out.insert(u"groups"_s, groups);
    out.insert(u"paused"_s, paused);
    out.insert(u"finished"_s, finished);
}

void StudentApp::addPracticeDays(const Teacher &teacher, QVariantMap &out) const
{
    // The days after the last lesson, in whole weeks since then, two at most: the student taps
    // the ones he practised on. With several lessons each counts from its own (decision 24.12.2026,
    // B): what is asked begins with the earliest of their days, still in whole weeks
    QVariantList list;
    QDate lesson, first;
    if (isTaskBook(teacher.booklet) && teacher.booklet.value(u"allow"_s).toObject().value(u"days"_s).toBool())
        for (const QJsonValue &v : teacher.booklet.value(u"cards"_s).toArray()) {
            // The last lesson; one that gave nothing to practise began no round ("date")
            const QDate d = QDate::fromString(v.toObject().value(v.toObject().contains(u"last"_s) ? u"last"_s : u"date"_s).toString(), Qt::ISODate);
            if (!d.isValid() || d >= today())
                continue;
            const qint64 weeks = (d.daysTo(today()) + 6) / 7;   // begun since the lesson
            const QDate begins = d.addDays(7 * std::max<qint64>(weeks - 2, 0) + 1);
            if (!first.isValid() || begins < first || (begins == first && d > lesson)) {
                first = begins;
                lesson = d;
            }
        }
    if (first.isValid()) {
        const qint64 weeks = first.daysTo(today()) / 7 + 1;
        for (QDate d = first; d < first.addDays(7 * weeks); d = d.addDays(1)) {
            const QString iso = d.toString(Qt::ISODate);
            list.append(QVariantMap{{u"date"_s, iso}, {u"future"_s, d > today()}, {u"on"_s, d <= today() && dayFor(teacher, iso).value(u"on"_s).toBool()}});
        }
    }
    out.insert(u"practiceDays"_s, list);
    out.insert(u"practiceSince"_s, lesson.isValid() ? lesson.toString(Qt::ISODate) : QString());
}

QVariantMap StudentApp::current() const
{
    const Teacher *t = currentTeacher();
    if (!t)
        return {};
    const QJsonObject &b = t->booklet;
    QVariantMap out = b.toVariantMap();
    out.remove(u"feedback"_s);
    out.insert(u"id"_s, t->id);
    out.insert(u"demo"_s, t->demo);
    out.insert(u"updated"_s, t->fetched);
    out.insert(u"error"_s, t->error);
    out.insert(u"empty"_s, b.isEmpty());

    addTasks(*t, out);
    addPracticeDays(*t, out);

    // Next lessons as dates (QML formats them in the user's language)
    QVariantList next;
    for (const QJsonValue &v : b.value(u"next"_s).toArray()) {
        QVariantMap lesson = v.toObject().toVariantMap();
        // Dates stay ISO strings; QML reads them at local noon, so no time zone can shift the day
        lesson.insert(u"daysAway"_s, today().daysTo(QDate::fromString(lesson.value(u"date"_s).toString(), Qt::ISODate)));
        next.append(lesson);
    }
    out.insert(u"next"_s, next);
    QVariantList events;
    for (const QJsonValue &v : b.value(u"events"_s).toArray()) {
        events.append(v.toObject().toVariantMap());
    }
    out.insert(u"events"_s, events);

    out.insert(u"questions"_s, t->questions.toVariantList());
    const bool pending = t->changedAt > t->sentState;
    out.insert(u"sendState"_s, t->demo ? u"demo"_s
                               : pending ? u"pending"_s
                               : t->sentAt > 0 ? u"sent"_s : u"none"_s);
    out.insert(u"sentAt"_s, t->sentAt > 0 ? QDateTime::fromMSecsSinceEpoch(t->sentAt) : QDateTime());
    return out;
}

// ---------------------------------------------------------------------------- coupling

QString StudentApp::addLink(const QString &text)
{
    const auto link = Booklet::decodeLink(text);
    if (!link)
        return u"invalid"_s;
    const QString id = link->id();
    int index = -1;
    for (int i = 0; i < m_teachers.size(); ++i)
        if (m_teachers[i].id == id)
            index = i;
    // Back again before the goodbye went out: nothing to say goodbye for. What had not been sent is
    // still there, else it would be lost without a word
    Teacher back;
    for (const Teacher &t : std::as_const(m_leaving))
        if (t.id == id)
            back = t;
    m_leaving.removeIf([&id](const Teacher &t) { return t.id == id; });
    if (index < 0) {
        Teacher t = back;
        t.id = id;
        t.link = *link;
        t.since = std::max(nowMs(), back.since + 1);
        t.left = 0;
        t.sending = false;
        t.refused = 0;
        t.elsewhere = 0;
        t.said = false;   // a goodbye may have been on its way: "here" is said again
        m_teachers.append(t);
        index = int(m_teachers.size()) - 1;
    } else {
        m_teachers[index].link = *link;   // a new password or key wins
    }
    m_current = index;
    save();
    emit changed();
    load(m_teachers[index]);
    return {};
}

void StudentApp::openDemo()
{
    int index = -1;
    for (int i = 0; i < m_teachers.size(); ++i)
        if (m_teachers[i].demo)
            index = i;
    if (index < 0) {
        Teacher t;
        t.id = u"demo"_s;
        t.demo = true;
        t.booklet = demoBooklet();
        t.fetched = QDateTime::currentDateTime();
        m_teachers.append(t);
        index = int(m_teachers.size()) - 1;
    }
    m_current = index;
    save();
    emit changed();
}

void StudentApp::removeTeacher(const QString &id)
{
    for (int i = 0; i < m_teachers.size(); ++i) {
        if (m_teachers[i].id == id) {
            // The teacher's Qupil shows how many devices have the booklet: this one says
            // that it is gone here (with what it sent so far, the newest file of a device
            // is the one that counts). Without a connection it is said later. Also when the
            // booklet is not here (taken again a moment ago) and something was not sent yet.
            if (canUpload(m_teachers[i]) || (!m_teachers[i].demo && m_teachers[i].changedAt > m_teachers[i].sentState)) {
                Teacher gone = m_teachers[i];
                gone.left = nowMs();
                gone.booklet = {};
                gone.sending = false;   // (an upload on its way belongs to the entry that is removed)
                gone.refused = 0;
                gone.elsewhere = 0;
                m_leaving.append(gone);
            }
            m_teachers.removeAt(i);
            if (m_current >= m_teachers.size())
                m_current = std::max(0, int(m_teachers.size()) - 1);
            save();
            emit changed();
            sendPending();
            return;
        }
    }
}

void StudentApp::setKeyboardHeight(qreal height)
{
    height = std::max<qreal>(0, height);
    if (qFuzzyCompare(height + 1, m_keyboardHeight + 1))
        return;
    m_keyboardHeight = height;
    emit keyboardHeightChanged();
}

void StudentApp::setSafeArea(qreal top, qreal bottom)
{
    top = std::max<qreal>(0, top);
    bottom = std::max<qreal>(0, bottom);
    if (qFuzzyCompare(top + 1, m_safeTop + 1) && qFuzzyCompare(bottom + 1, m_safeBottom + 1))
        return;
    m_safeTop = top;
    m_safeBottom = bottom;
    emit safeAreaChanged();
}

bool StudentApp::canUpload(const Teacher &teacher) const
{
    if (teacher.demo)
        return false;
    // A teacher's Qupil since 11/2026 says whether its Nextcloud takes uploads by link;
    // before that the two switches told (both are off without uploads)
    if (teacher.booklet.contains(u"uploads"_s))
        return teacher.booklet.value(u"uploads"_s).toBool();
    const QJsonObject allow = teacher.booklet.value(u"allow"_s).toObject();
    return allow.value(u"feedback"_s).toBool() || allow.value(u"questions"_s).toBool();
}

void StudentApp::openUrl(const QUrl &url)
{
    // Android hands a link over on its own main thread while the app is running (only at
    // the app's start it comes on Qt's thread): go on where the app's state lives. Without
    // this the link opened the app and nothing else happened.
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(this, [this, url] { openUrl(url); }, Qt::QueuedConnection);
        return;
    }
    // Handed over twice (iOS at the app's start: by Qt and by the scene's start options)
    if (url == m_lastUrl && m_lastUrlAt.isValid() && m_lastUrlAt.elapsed() < 5000)
        return;
    m_lastUrl = url;
    m_lastUrlAt.start();
    const QString text = url.toString();
    const bool ok = Booklet::decodeLink(text) && addLink(text).isEmpty();
    // For the tests on a device (adb logcat); never the link itself, it is the key
    qInfo("Qupil student: link received, %s", ok ? "teacher added" : "not a coupling link");
    if (ok) {
        setScanError({});
        emit notice(qtTrId("s.coupled"));
    }
}

bool StudentApp::canScan() const
{
    return QrScanner::available();
}

void StudentApp::setScanError(const QString &error)
{
    if (m_scanError == error)
        return;
    m_scanError = error;
    emit scanErrorChanged();
}

void StudentApp::scan()
{
    setScanError({});
    QrScanner::scan({ qtTrId("s.add.scan.prompt"), qtTrId("s.add.scan.cancel") }, [this](const QrScanner::Result &result) {
        if (result.denied) {
            setScanError(u"denied"_s);
        } else if (result.text.isEmpty()) {
            // closed without a code
        } else if (addLink(result.text).isEmpty()) {
            emit notice(qtTrId("s.coupled"));
        } else {
            setScanError(u"invalid"_s);
        }
        qInfo("Qupil student: scanner closed, %s", result.denied ? "camera refused" : result.text.isEmpty() ? "no code"
                  : m_scanError.isEmpty() ? "teacher added" : "not a coupling code");
    });
}

QString StudentApp::clipboardLink() const
{
    const QString text = QGuiApplication::clipboard() ? QGuiApplication::clipboard()->text() : QString();
    return Booklet::decodeLink(text) ? text.trimmed() : QString();
}

// ---------------------------------------------------------------------------- network

void StudentApp::setBusy(bool on)
{
    m_busy += on ? 1 : -1;
    emit busyChanged();
}

void StudentApp::refresh()
{
    for (Teacher &t : m_teachers)
        if (!t.demo)
            load(t);
    sendPending();
}

void StudentApp::load(Teacher &teacher)
{
    teacher.asked = ++m_asked;
    fetch(teacher, teacher.asked, NewBook);
}

void StudentApp::fetch(Teacher &teacher, quint64 asked, Place place)
{
    // First the book of the task model, then the old one; both also at the old public WebDAV
    // (Nextcloud before 29)
    const QString id = teacher.id;
    const bool legacy = place == NewBookLegacy || place == OldBookLegacy;
    const QString file = Booklet::bookletFileName(place == NewBook || place == NewBookLegacy ? 2 : 1);
    QNetworkRequest request(legacy ? Booklet::legacyFileUrl(teacher.link, file) : Booklet::fileUrl(teacher.link, file));
    request.setRawHeader("Authorization", legacy ? Booklet::legacyAuthorization(teacher.link)
                                                 : Booklet::authorization(teacher.link));
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    request.setTransferTimeout(20000);
    setBusy(true);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, id, asked, place, legacy] {
        reply->deleteLater();
        setBusy(false);
        Teacher *t = find(id);
        if (!t || asked < t->shown)
            return;   // removed, or what was asked for later is shown already
        // Asked again meanwhile: a booklet is still newer than the one shown, but whether something
        // is wrong says the later one
        const bool latest = asked == t->asked;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError) {
            // Not here: the next place. (Nextcloud before 29 has no new public WebDAV)
            if (place != OldBookLegacy && (status == 404 || status == 405 || status == 501)) {
                fetch(*t, asked, Place(place + 1));
                return;
            }
            if (latest)
                t->error = (status == 404 || status == 401 || status == 403) ? u"gone"_s : u"offline"_s;
        } else {
            const auto content = Booklet::open(t->link.key, Booklet::Purpose::Booklet, reply->readAll());
            if (!content || content->value(u"format"_s).toInt() > Booklet::NewestFormat) {
                if (latest)
                    t->error = content ? u"newer"_s : u"key"_s;
            } else {
                t->shown = asked;
                t->booklet = *content;
                t->legacy = legacy;
                t->fetched = QDateTime::currentDateTime();
                if (latest)
                    t->error.clear();
                // Not said yet: tell the teacher that this device has the booklet ("1 device
                // connected"; also for a booklet taken before the app did this). What the
                // student sees as "sent" is only about feedback and questions.
                // And what waited for the right address goes at once
                if ((!t->said && canUpload(*t)) || (!t->sending && t->changedAt > t->sentState))
                    scheduleUpload();
            }
        }
        save();
        emit changed();
    });
}

void StudentApp::touch(Teacher &teacher)
{
    teacher.changedAt = std::max(nowMs(), teacher.changedAt + 1);
    save();
    emit changed();
    scheduleUpload();
}

void StudentApp::scheduleUpload()
{
    m_uploadTimer.start();
}

void StudentApp::sendPending()
{
    m_uploadTimer.stop();
    for (Teacher &t : m_teachers)
        if (!t.demo && (t.changedAt > t.sentState || (!t.said && !t.sending && !t.booklet.isEmpty() && canUpload(t))))
            upload(t);   // ("I have the booklet" not twice while the first one is on its way)
    for (Teacher &t : m_leaving) {
        if (t.sending)
            continue;
        t.sending = true;
        upload(t);
    }
}

void StudentApp::upload(Teacher &teacher)
{
    const qint64 state = teacher.changedAt;
    dropOldAnswers(teacher);
    QJsonArray answers;
    for (const QJsonValue &v : std::as_const(teacher.answers))
        answers.append(v);
    QJsonObject content{{u"device"_s, m_deviceId},
                        {u"written"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                        {u"feedback"_s, teacher.feedback},
                        {u"answers"_s, answers},
                        {u"days"_s, teacher.days},
                        {u"questions"_s, teacher.questions}};
    // For the teacher's count of devices: since when the booklet is here, and that it is gone
    if (teacher.since > 0)
        content.insert(u"since"_s, double(teacher.since));
    const qint64 since = teacher.since;
    const qint64 left = teacher.left;
    const bool legacy = teacher.legacy;
    if (left > 0)
        content.insert(u"left"_s, double(left));
    // The teacher's Qupil takes the newest file of a device: later than the last one, also when
    // the clock was put back meanwhile
    m_lastFile = std::max({nowMs(), m_lastFile + 1, lastFileOfAnOlderApp()});
    save();
    const QString name = Booklet::feedbackFileName(m_deviceId, m_lastFile);
    QNetworkRequest request(teacher.legacy ? Booklet::legacyFileUrl(teacher.link, name) : Booklet::fileUrl(teacher.link, name));
    request.setRawHeader("Authorization", teacher.legacy ? Booklet::legacyAuthorization(teacher.link)
                                                         : Booklet::authorization(teacher.link));
    request.setRawHeader("X-Requested-With", "XMLHttpRequest");
    request.setHeader(QNetworkRequest::ContentTypeHeader, u"application/octet-stream"_s);
    request.setTransferTimeout(20000);
    const QString id = teacher.id;
    teacher.sending = true;
    setBusy(true);
    QNetworkReply *reply = m_net->put(request, Booklet::seal(teacher.link.key, Booklet::Purpose::Feedback, content));
    connect(reply, &QNetworkReply::finished, this, [this, reply, id, state, since, left, legacy] {
        reply->deleteLater();
        setBusy(false);
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool sent = reply->error() == QNetworkReply::NoError;
        // Refused one after another, for this teacher (0: not refused)
        const auto tries = [&](int more) {
            for (QList<Teacher> *list : {&m_teachers, &m_leaving})
                for (Teacher &one : *list)
                    if (one.id == id && one.left == left && one.since == since)
                        return one.refused = more > 0 ? one.refused + more : 0;
            return 0;
        };
        if (sent) {
            tries(0);
        } else if (status == 403) {
            // The link may add files but not replace one. So there is one of this name already: from
            // a device set up from this one's backup, which has the same name and the same last time.
            // Or the folder takes no uploads any more. A few tries at once with a name further on,
            // then with the next refresh or change; it is no end of the coupling (review round 4)
            m_lastFile += QRandomGenerator::global()->bounded(1, 1000);
            if (const int refused = tries(1); refused > 0 && refused <= 3)
                scheduleUpload();   // (0: the entry is gone or was taken again, that one has its own)
        }
        if (left > 0) {
            // The goodbye: said once, or the link is gone anyway (the teacher ended it). "Not found" can
            // also be the address: a Nextcloud before 29 has only the old one, a later one may not have
            // it any more, and nobody loads the booklet again that would tell. So only when neither
            // of them knows the link it is gone, with all that was not sent (review round 8)
            const bool unknown = status == 401 || status == 404 || status == 405 || status == 501;
            bool over = sent;
            for (Teacher &t : m_leaving) {
                if (t.id != id || t.left != left)
                    continue;
                t.sending = false;   // later again
                if (!unknown)
                    continue;
                // 405 and 501 say that there is no such address, not that the link is gone: one of
                // the two has to say that
                const bool first = t.elsewhere == 0;
                const auto gone = [](int said) { return said == 401 || said == 404; };
                over = !first && (gone(status) || gone(t.elsewhere));
                if (first)
                    scheduleUpload();   // at once at the other address
                t.elsewhere = first ? status : 0;
                t.legacy = !t.legacy;
            }
            if (over)
                m_leaving.removeIf([&](const Teacher &t) { return t.id == id && t.left == left; });
            if (over || unknown)
                save();
            return;
        }
        Teacher *t = find(id);
        if (!t || t->since != since)
            return;   // removed, or taken again meanwhile: that one says for itself that it is here
        t->sending = false;
        if (sent) {
            t->said = true;
            if (state > t->sentState) {   // feedback or questions went, not only "I am here"
                t->sentState = state;
                t->sentAt = nowMs();
            }
            save();
            emit changed();
        } else if (t->legacy != legacy) {
            scheduleUpload();   // loading found the right address meanwhile
        }
        // Otherwise it stays pending and goes with the next change, refresh or app switch
    });
}

// ---------------------------------------------------------------------------- feedback

void StudentApp::updateFeedback(const QString &taskId, const QString &field, const QJsonValue &value)
{
    Teacher *t = currentTeacher();
    if (!t || taskId.isEmpty())
        return;
    const QString part = field == u"practiced" ? u"practised"_s : field;
    // The answer belongs to the round on the page; the next lesson asks anew. In the old book
    // beside a new one (that is missing just now) the name says which round
    const auto [task, round] = isTaskBook(t->booklet) ? std::pair(taskId, roundOf(*t, taskId)) : Booklet::taskAndRoundOf(taskId);
    if (isTaskBook(t->booklet) && round.isEmpty())
        return;
    if (!round.isEmpty()) {
        // Only what this device says itself, and only the part that was tapped gets a new time:
        // the others may be older than what another device said meanwhile
        QJsonObject entry = Booklet::mergeAnswers({t->answers.value(answerKey(task, round)).toObject()});
        // After the word it changes, also when that came from a device whose clock is ahead
        const double at = std::max(double(nowMs()), Booklet::latestKnown(answerFor(*t, task, round), part) + 1);
        QJsonObject times = entry.value(u"times"_s).toObject();
        times.insert(part, at);
        entry.insert(part, value);
        entry.insert(u"times"_s, times);
        entry.insert(u"at"_s, std::max(at, entry.value(u"at"_s).toDouble()));
        entry.insert(u"task"_s, task);
        entry.insert(u"round"_s, round);
        t->answers.insert(answerKey(task, round), entry);
        touch(*t);
        return;
    }
    // The book of today: the whole answer as it is now, for a teacher's Qupil that knows one time
    // for all of it (the newest), and when each part was said for one that knows better
    QJsonObject entry = feedbackFor(*t, taskId);
    const double at = std::max(double(nowMs()), entry.value(u"at"_s).toDouble() + 1);
    QJsonObject times = entry.value(u"times"_s).toObject();
    if (echoTimes(*t, taskId).isEmpty() && t->booklet.value(u"feedback"_s).toObject().contains(taskId)) {
        // Nobody told how old the parts sent back are. The time of the whole is too young for all
        // but one of them, and would take away what another device said in between: a part this
        // device said itself is as old as that, any other one has no time – it is not said here
        const QJsonObject own = Booklet::mergeAnswers({Booklet::fromOldApp(t->feedback.value(taskId).toObject())});
        for (const QString &p : Booklet::answerParts())
            if (own.contains(p) && own.value(p) == entry.value(p))
                times.insert(p, Booklet::saidAt(own, p));
            else
                times.remove(p);
    }
    times.insert(part, at);
    entry.insert(part, value);
    entry.insert(u"times"_s, times);
    entry.insert(u"at"_s, at);
    t->feedback.insert(taskId, Booklet::toOldApp(entry));
    touch(*t);
}

void StudentApp::setPracticed(const QString &taskId, int value)
{
    // 4, "not at all", only where the teacher's Qupil knows it (the task model)
    const Teacher *t = currentTeacher();
    updateFeedback(taskId, u"practiced"_s, std::clamp(value, 0, t && knowsNotAtAll(*t, taskId) ? 4 : 3));
}

void StudentApp::setWorks(const QString &taskId, int value)
{
    updateFeedback(taskId, u"works"_s, std::clamp(value, 0, 3));
}

void StudentApp::setDone(const QString &taskId, bool done)
{
    updateFeedback(taskId, u"done"_s, done);
}

void StudentApp::setPracticeDay(const QString &day, bool practised)
{
    Teacher *t = currentTeacher();
    const QDate date = QDate::fromString(day, Qt::ISODate);
    if (!t || !date.isValid() || date > today())
        return;
    const double before = dayFor(*t, day).value(u"at"_s).toDouble();
    t->days.insert(day, QJsonObject{{u"on"_s, practised}, {u"at"_s, std::max(double(nowMs()), before + 1)}});
    touch(*t);
}

void StudentApp::askQuestion(const QString &text, const QString &taskId)
{
    Teacher *t = currentTeacher();
    const QString trimmed = text.trimmed();
    if (!t || trimmed.isEmpty())
        return;
    t->questions.append(QJsonObject{{u"id"_s, newId().left(12)},
                                    {u"text"_s, trimmed.left(1000)},
                                    {u"task"_s, taskId},
                                    {u"at"_s, double(nowMs())}});
    touch(*t);
}

// ---------------------------------------------------------------------------- example

QJsonObject StudentApp::demoBooklet()
{
    // Invented data only (the example and Apple's review); dates around today
    const QDate d = today();
    const QDate lastLesson = d.addDays(-((d.dayOfWeek() - 2 + 7) % 7 == 0 ? 7 : (d.dayOfWeek() - 2 + 7) % 7));
    const QDate nextLesson = lastLesson.addDays(7);
    const auto iso = [](const QDate &date) { return date.toString(Qt::ISODate); };
    const bool de = QLocale().language() == QLocale::German;
    const auto t = [de](const char *german, const char *english) {
        return QString::fromUtf8(de ? german : english);
    };
    const auto task = [](const QString &id, const QString &title, const QStringList &open, const QStringList &done = {},
                         const QString &state = u"active"_s, const QString &kind = u"practice"_s) {
        QJsonArray points;
        for (const QString &text : open)
            points.append(QJsonObject{{u"text"_s, text}, {u"done"_s, QString()}});
        for (const QString &text : done)
            points.append(QJsonObject{{u"text"_s, text}, {u"done"_s, u"2026-01-01"_s}});
        return QJsonObject{{u"id"_s, id}, {u"title"_s, title}, {u"kind"_s, kind}, {u"state"_s, state},
                           {u"answer"_s, state == u"active"}, {u"points"_s, points}};
    };
    QJsonObject paused = task(u"demo-4"_s, t("Tonleiter D-Dur, zwei Oktaven", "D major scale, two octaves"), {}, {}, u"paused"_s);
    paused.insert(u"until"_s, iso(d.addDays(21)));
    const QString round = u"demo-"_s + iso(lastLesson);   // each week asks anew, like the real book
    const QJsonArray tasks{
        task(u"demo-1"_s, u"Bourrée"_s,
             {t("Takt 17–24 langsam, Metronom 60", "Bars 17–24 slowly, metronome 60"),
              t("Rechter Ellenbogen locker", "Right elbow relaxed")},
             {t("Takt 1–16 auswendig", "Bars 1–16 by heart"),
              t("Linkes Handgelenk gerade", "Left wrist straight"),
              t("Finger rund", "Round fingers")}),
        task(u"demo-2"_s, t("Lagenwechsel 1.–3. Lage", "Shifting 1st–3rd position"),
             {t("Daumen wandert mit", "The thumb moves along")},
             {t("Erst hörbar gleiten", "Slide audibly first")}),
        task(u"demo-3"_s, t("Noten „Suzuki 3“ besorgen", "Get the music \"Suzuki 3\""), {}, {}, u"active"_s, u"todo"_s),
        paused,
        task(u"demo-5"_s, t("Menuett G-Dur", "Minuet in G major"), {}, {}, u"done"_s),
        task(u"demo-6"_s, t("Etüde Nr. 3", "Study no. 3"), {}, {}, u"done"_s),
    };
    return QJsonObject{
        {u"format"_s, 2},
        {u"teacher"_s, t("Frau Rau", "Ms Rau")},
        {u"student"_s, u"Jonas"_s},
        {u"instrument"_s, t("Viola", "Viola")},
        {u"allow"_s, QJsonObject{{u"feedback"_s, true}, {u"questions"_s, true}, {u"days"_s, true}}},
        {u"next"_s, QJsonArray{
             QJsonObject{{u"date"_s, iso(nextLesson)}, {u"start"_s, u"15:30"_s}, {u"end"_s, u"16:30"_s},
                         {u"place"_s, t("Musikschule, Raum 6", "Music school, room 6")},
                         {u"changed"_s, t("Raum 6 statt Raum 4", "Room 6 instead of room 4")}},
             QJsonObject{{u"date"_s, iso(nextLesson.addDays(7))}, {u"start"_s, u"15:30"_s}, {u"end"_s, u"16:30"_s},
                         {u"place"_s, t("Musikschule, Raum 4", "Music school, room 4")},
                         {u"cancelled"_s, true}, {u"reason"_s, t("Fortbildung", "Training day")}}}},
        {u"cards"_s, QJsonArray{QJsonObject{{u"id"_s, u"demo"_s}, {u"lesson"_s, u"single"_s}, {u"weekdays"_s, QJsonArray{1}}, {u"start"_s, u"15:30"_s},
                                            {u"round"_s, round}, {u"date"_s, iso(lastLesson)}, {u"tasks"_s, tasks}}}},
        {u"answers"_s, QJsonArray{QJsonObject{{u"task"_s, u"demo-2"_s}, {u"round"_s, round}, {u"practised"_s, 3}, {u"works"_s, 3}, {u"at"_s, 1.0}}}},
        {u"pieces"_s, QJsonArray{
             QJsonObject{{u"title"_s, u"Bourrée"_s}, {u"composer"_s, u"J. S. Bach"_s},
                         {u"since"_s, iso(d.addMonths(-2))}, {u"ready"_s, true}},
             QJsonObject{{u"title"_s, t("Etüde Nr. 4", "Study no. 4")}, {u"composer"_s, u"F. Wohlfahrt"_s},
                         {u"since"_s, iso(d.addMonths(-1))}}}},
        {u"events"_s, QJsonArray{
             QJsonObject{{u"date"_s, iso(d.addDays(21))}, {u"time"_s, u"18:00"_s},
                         {u"name"_s, t("Wintervorspiel", "Winter recital")}, {u"place"_s, t("Aula", "Hall")},
                         {u"contribution"_s, u"Bourrée"_s}}}},
    };
}
