// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "BookletService.h"
#include "BackgroundWork.h"

#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QThread>
#include <utility>

#include "AppController.h"
#include "Booklet.h"
#include "BookletInbox.h"
#include "Clock.h"
#include "Crypto.h"
#include "DataService.h"
#include "Database.h"
#include "NextcloudShares.h"
#include "QrCode.h"
#include "SyncController.h"
#include "WebDavFolder.h"

using namespace Qt::StringLiterals;
using namespace Qupil;

namespace {

BookletService *s_instance = nullptr;

//! Where the students' folders are, next to the sync folder "Qupil" (not in it)
const QString kRoot = u"Qupil Übeheft"_s;
constexpr int kSoonMs = 20 * 1000;
constexpr int kNextMs = 2000;   // a round right after another one, or after a sync

//! Random text from an alphabet without look-alikes
QString randomText(int length)
{
    static const QString alphabet = u"abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789"_s;
    const QByteArray bytes = Crypto::randomBytes(length);
    QString out;
    for (const char b : bytes)
        out += alphabet.at(uchar(b) % alphabet.size());
    return out;
}

//! A link password any password policy takes: upper and lower case, digits, a sign
QString linkPassword()
{
    return u"Qp-7"_s + randomText(24);
}

Booklet::Link linkOf(const QVariantMap &coupling)
{
    Booklet::Link link;
    link.server = coupling.value(u"server"_s).toString();
    link.token = coupling.value(u"token"_s).toString();
    link.password = coupling.value(u"password"_s).toString();
    link.key = QByteArray::fromBase64(coupling.value(u"key"_s).toString().toLatin1());
    return link;
}

QString serverText(const QUrl &server)
{
    QString s = server.toString(QUrl::RemoveUserInfo | QUrl::StripTrailingSlash);
    return s;
}

} // namespace

BookletService::BookletService(AppController *app, DataService *data, SyncController *sync, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_data(data)
    , m_sync(sync)
{
    Q_ASSERT_X(!s_instance, "BookletService", "only one instance allowed");
    s_instance = this;
    m_soon.setSingleShot(true);
    m_soon.setInterval(kSoonMs);
    connect(&m_soon, &QTimer::timeout, this, &BookletService::publishAll);
    connect(m_sync, &SyncController::accountChanged, this, &BookletService::availableChanged);
    connect(m_app, &AppController::testModeChanged, this, &BookletService::availableChanged);
    // After each sync: what the other devices changed goes into the booklets too
    connect(m_sync, &SyncController::statusChanged, this, [this] {
        if (!m_sync->busy() && m_sync->error().isEmpty())
            m_soon.start(kNextMs);
    });
    // Tasks changed here: written again shortly after (several changes in a row once)
    connect(m_data, &DataService::changed, this, [this] {
        if (m_publishing)
            m_again = true;
        else if (available())
            m_soon.start(kSoonMs);
    });
}

BookletService::~BookletService()
{
    if (s_instance == this)
        s_instance = nullptr;
}

BookletService *BookletService::instance()
{
    return s_instance;
}

BookletService *BookletService::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT_X(s_instance, "BookletService", "create the instance in main() before loading QML");
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

bool BookletService::available() const
{
    return m_sync->connected() && !m_app->testMode();
}

void BookletService::setRunning(const QString &job, bool running)
{
    const bool before = busy();
    if (running)
        m_running.insert(job);
    else
        m_running.remove(job);
    if (before != busy())
        emit busyChanged();
}

// ---------------------------------------------------------------------------- coupling

void BookletService::couple(const QString &studentId)
{
    if (!available()) {
        emit coupled(studentId, u"no-nextcloud"_s);
        return;
    }
    if (m_data->isCoupled(studentId)) {
        emit coupled(studentId, QString());
        return;
    }
    const QString job = u"couple:"_s + studentId;
    if (m_running.contains(job))
        return;
    setRunning(job, true);
    const SyncController::AccountInfo account = m_sync->account();
    struct Result
    {
        std::optional<NextcloudShares::Share> share;
        QString folder, password, error;
    };
    if (!inWorker<Result>(m_app, this, [account] {
        Result r;
        WebDavFolder dav(account.server, account.loginName, account.userId, account.appPassword);
        r.folder = kRoot + u'/' + randomText(12);
        if (!dav.makeFolder(kRoot) || !dav.makeFolder(r.folder)) {
            r.error = dav.lastStatus() == 401 ? u"access"_s : u"offline"_s;
            return r;
        }
        NextcloudShares api(account.server, account.loginName, account.appPassword);
        r.password = linkPassword();
        r.share = api.createLink(u'/' + r.folder, r.password);
        if (!r.share) {
            r.error = api.lastError() == u"links-disabled"_s ? u"links-disabled"_s : u"link"_s;
            dav.remove(r.folder);
        }
        return r;
    }, [this, studentId, job, account](const Result &r) {
        setRunning(job, false);
        if (!r.share) {
            emit coupled(studentId, r.error);
            return;
        }
        const QString id = m_data->startCoupling(studentId, {
            { u"server"_s, serverText(account.server) }, { u"folder"_s, r.folder },
            { u"share_id"_s, r.share->id }, { u"token"_s, r.share->token }, { u"password"_s, r.password },
            { u"key"_s, QString::fromLatin1(Crypto::randomBytes(Crypto::KeySize).toBase64()) },
            { u"created"_s, Clock::today().toString(Qt::ISODate) }, { u"receives"_s, r.share->canReceive() ? 1 : 0 } });
        emit coupled(studentId, id.isEmpty() ? u"save"_s : QString());
        if (id.isEmpty()) {
            // Not saved here, so nothing would ever end this link: it goes again, with its folder
            const QString undo = u"undo:"_s + r.share->id;
            setRunning(undo, true);
            if (!inWorker<bool>(m_app, this, [account, share = r.share->id, folder = r.folder] {
                NextcloudShares api(account.server, account.loginName, account.appPassword);
                const bool gone = api.remove(share);
                WebDavFolder dav(account.server, account.loginName, account.userId, account.appPassword);
                return dav.remove(folder) || gone;   // without its folder the link leads nowhere
            }, [this, undo](bool) { setRunning(undo, false); }))
                setRunning(undo, false);
            return;
        }
        publishAll();
    })) {
        setRunning(job, false);   // no worker thread: tried again later
        emit coupled(studentId, u"offline"_s);
    }
}

void BookletService::endCoupling(const QString &studentId)
{
    // Every coupling whose link may still work: the active one and ended ones whose link
    // was never confirmed gone; all of them, so one attempt is enough for deleting
    const QVariantList open = m_data->openLinks(studentId);
    if (open.isEmpty()) {
        emit ended(studentId, QString());
        return;
    }
    // confirmed: the link no longer works (asked the link itself), so its share id is
    // cleared; until then the student is not deleted (DataService::linkMayRemain, D-33)
    if (!available()) {
        // Without the Nextcloud the link cannot go: ended here, not confirmed
        QStringList all;
        for (const QVariant &v : open)
            all << v.toMap().value(u"id"_s).toString();
        const bool kept = m_data->endCouplings(studentId, all, false);
        emit ended(studentId, kept ? u"no-nextcloud"_s : u"save"_s);
        return;
    }
    const QString job = u"end:"_s + studentId;
    setRunning(job, true);
    const SyncController::AccountInfo account = m_sync->account();
    // The data the links were read from: if other data is open when the answers come (a
    // restore meanwhile), nothing is marked and nothing deleted there
    const auto dataNow = [this] { return m_app->databasePath() + u'|' + m_app->database()->meta(u"device_id"_s); };
    const QString data = dataNow();
    struct Link
    {
        QString server, shareId, token, password, folder;
    };
    QList<Link> links;
    for (const QVariant &v : open) {
        const QVariantMap c = v.toMap();
        links.append({ c.value(u"server"_s).toString(), c.value(u"share_id"_s).toString(), c.value(u"token"_s).toString(),
                       c.value(u"password"_s).toString(), c.value(u"folder"_s).toString() });
    }
    using State = NextcloudShares::LinkState;
    if (!inWorker<QList<State>>(m_app, this, [account, links] {
        NextcloudShares api(account.server, account.loginName, account.appPassword);
        QList<State> states;
        for (const Link &l : links) {
            const State state = api.endLink(l.server, l.shareId, l.token, l.password);
            // The folder goes only with a link that is gone, and only from this account
            if (state == State::Gone && !l.folder.isEmpty() && NextcloudShares::sameServer(l.server, account.server)) {
                WebDavFolder dav(account.server, account.loginName, account.userId, account.appPassword);
                dav.remove(l.folder);
            }
            states << state;
        }
        return states;
    }, [this, studentId, job, open, data, dataNow](const QList<State> &states) {
        setRunning(job, false);
        if (dataNow() != data) {
            emit ended(studentId, u"offline"_s);   // tried again with the data that is open now
            return;
        }
        bool unknown = false;
        bool works = false;
        QStringList gone;
        for (qsizetype i = 0; i < open.size(); ++i) {
            const State state = i < states.size() ? states.at(i) : State::Unknown;
            if (state == State::Gone)
                gone << open.at(i).toMap().value(u"id"_s).toString();
            else if (state == State::Works)
                works = true;   // an active coupling stays active, as before
            else
                unknown = true;
        }
        const bool kept = gone.isEmpty() || m_data->endCouplings(studentId, gone, true);
        // Not reachable: try again later; still working: removable only from the account
        // or the Nextcloud it was made on
        emit ended(studentId, !kept ? u"save"_s : unknown ? u"offline"_s : works ? u"link-works"_s : QString());
    })) {
        setRunning(job, false);   // no worker thread: tried again later
        emit ended(studentId, u"offline"_s);
    }
}

QString BookletService::link(const QString &studentId) const
{
    const QVariantMap c = m_data->coupling(studentId);
    if (c.isEmpty())
        return {};
    const Booklet::Link l = linkOf(c);
    return l.isValid() ? Booklet::encodeLink(l) : QString();
}

QVariantMap BookletService::qrCode(const QString &studentId) const
{
    const QString text = link(studentId);
    if (text.isEmpty())
        return {};
    const QrCode::Code code = QrCode::encode(text);
    if (code.isEmpty())
        return {};
    return { { u"path"_s, QrCode::toSvgPath(code) }, { u"size"_s, code.size + 8 } };
}

// ---------------------------------------------------------------------------- booklets and answers

void BookletService::publishAll()
{
    m_soon.stop();
    publish({});
}

void BookletService::lookFor(const QString &studentId)
{
    if (!studentId.isEmpty())
        publish(studentId);
}

void BookletService::publish(const QString &onlyStudentId)
{
    if (!available())
        return;
    const bool write = onlyStudentId.isEmpty();
    if (m_running.contains(u"publish"_s)) {
        if (write)
            m_soon.start(kNextMs);   // what changed since that one began has to go out too
        return;
    }
    // Everything from the database in the GUI thread; only the network in the worker
    struct Student
    {
        QString id, folder, coupling;   // one entry per coupling: a student can have two of them
        QByteArray key;
        QList<std::pair<QString, QByteArray>> files;   // name -> sealed; empty: only look for answers
    };
    QList<Student> students;
    for (const QVariant &v : m_data->couplings()) {
        const QVariantMap c = v.toMap();
        const Booklet::Link l = linkOf(c);
        if (!l.isValid() || c.value(u"folder"_s).toString().isEmpty())
            continue;
        const QString studentId = c.value(u"student_id"_s).toString();
        if (!write && studentId != onlyStudentId)
            continue;
        Student s { studentId, c.value(u"folder"_s).toString(), c.value(u"id"_s).toString(), l.key, {} };
        // Nothing to write (a card whose state cannot be told): the files in the folder stay as
        // they are (OP-10), what the student sent is looked for all the same
        if (write)
            for (const QJsonObject &content : m_data->bookletContents(studentId, s.coupling))
                s.files.append({ Booklet::bookletFileName(content.value(u"format"_s).toInt()),
                                 Booklet::seal(l.key, Booklet::Purpose::Booklet, content) });
        students << s;
    }
    if (students.isEmpty())
        return;
    setRunning(u"publish"_s, true);
    const SyncController::AccountInfo account = m_sync->account();
    struct Answers
    {
        QString studentId, folder, coupling;
        QByteArray key;
        QHash<QString, QByteArray> files;
        bool ok = false;
        bool listed = false;   // the folder could be read: no files means no device
    };
    if (!inWorker<QList<Answers>>(m_app, this, [account, students] {
        WebDavFolder dav(account.server, account.loginName, account.userId, account.appPassword);
        QList<Answers> out;
        for (const Student &s : students) {
            Answers a { s.id, s.folder, s.coupling, s.key, {}, false, false };
            a.ok = true;
            for (const auto &[name, sealed] : s.files)
                a.ok = dav.write(s.folder + u'/' + name, sealed) && a.ok;
            if (const auto names = dav.list(s.folder)) {
                a.listed = true;
                for (const QString &name : *names) {
                    const QString file = name.section(u'/', -1);
                    if (!Booklet::isFeedbackFileName(file))
                        continue;
                    if (const auto data = dav.read(s.folder + u'/' + file))
                        a.files.insert(file, *data);
                    else
                        a.listed = false;   // a device's file is missing: say nothing about the devices
                }
            }
            out << a;
        }
        return out;
    }, [this, account](const QList<Answers> &all) {
        QStringList arrived;
        QStringList toDelete;
        m_publishing = true;
        // Which devices have the booklet is of no use in it: no other round for that
        const auto setDevices = [this](const Answers &a, const QVariantList &devices, const QStringList &unread) {
            const bool again = m_again;
            m_data->setCouplingDevices(a.studentId, devices, unread, a.coupling);
            m_again = again;
        };
        for (const Answers &a : all) {
            if (a.files.isEmpty()) {
                if (a.listed)
                    setDevices(a, {}, {});
                continue;
            }
            // What this teacher's Qupil has so far, so only newer answers count
            QJsonObject known;
            QJsonObject feedback;
            for (const QVariant &v : m_data->studentTasks(a.studentId)) {
                const QVariantMap t = v.toMap();
                if (!t.value(u"feedback"_s).toMap().isEmpty())
                    feedback.insert(t.value(u"id"_s).toString(), QJsonObject::fromVariantMap(t.value(u"feedback"_s).toMap()));
            }
            known.insert(u"feedback"_s, feedback);
            known.insert(u"questions"_s, m_data->storedQuestions(a.studentId));
            const Booklet::Inbox inbox = Booklet::collect(a.key, a.files, known, m_data->answersWaitSince());
            if (a.listed)
                setDevices(a, inbox.devices.toVariantList(), inbox.unread);
            bool kept = true;
            bool feedbackKept = true;
            const bool answered = m_data->applyAnswers(a.studentId, inbox.answers.toVariantList(), inbox.days.toVariantMap(), &kept);
            if ((inbox.changed && m_data->applyFeedback(a.studentId, inbox.feedback.toVariantMap(), inbox.questions.toVariantList(), &feedbackKept)) || answered)
                arrived << a.studentId;
            if (!kept || !feedbackKept)
                continue;   // not stored here: its files stay, the next look tries again
            for (const QString &file : inbox.superseded)
                toDelete << a.folder + u'/' + file;
        }
        m_publishing = false;
        // What came in goes into the booklets at once, also what is no news for the teacher: the
        // student's other devices have to know it before they say the next word (review round 5).
        // The round after that finds nothing new and ends it
        if (std::exchange(m_again, false))
            m_soon.start(kNextMs);
        if (!arrived.isEmpty())
            emit answersArrived(arrived);
        if (toDelete.isEmpty()) {
            setRunning(u"publish"_s, false);
            return;
        }
        if (!inWorker<bool>(m_app, this, [account, toDelete] {
                WebDavFolder dav(account.server, account.loginName, account.userId, account.appPassword);
                for (const QString &path : toDelete)
                    dav.remove(path);
                return true;
            }, [this](bool) { setRunning(u"publish"_s, false); }))
            setRunning(u"publish"_s, false);   // no worker thread: deleted next round
    })) {
        setRunning(u"publish"_s, false);   // no worker thread: the next round tries again
    }
}
