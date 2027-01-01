// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "SyncController.h"
#include "BackgroundWork.h"

using Qupil::inWorker;
using Qupil::inWorkerForData;

#include <QScopeGuard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QQmlEngine>
#include <QSettings>
#include <QSysInfo>
#include <QThread>
#include <QUrlQuery>

#include <algorithm>

#include "AppController.h"
#include "Crypto.h"
#include "Database.h"
#include "FolderSync.h"
#include "Store.h"
#include "TakeOver.h"
#include "WebDavFolder.h"

using namespace Qt::StringLiterals;
using Qupil::FolderSync;

namespace {

SyncController *s_instance = nullptr;

constexpr int kPollMs = 2000;
constexpr int kMaxPolls = 600;            // 20 minutes for the login in the browser
constexpr int kPeriodicMs = 10 * 60 * 1000;
constexpr int kAfterChangeMs = 15 * 1000;

struct Account
{
    QUrl server;
    QString loginName;
    QString userId;
    QString password;
};

} // namespace

SyncController::SyncController(AppController *app, QObject *parent)
    : QObject(parent)
    , m_app(app)
{
    Q_ASSERT_X(!s_instance, "SyncController", "only one instance allowed");
    s_instance = this;
    loadSettings();

    m_pollTimer.setInterval(kPollMs);
    connect(&m_pollTimer, &QTimer::timeout, this, &SyncController::pollLogin);
    m_periodic.setInterval(kPeriodicMs);
    connect(&m_periodic, &QTimer::timeout, this, [this] {
        if (m_autoSync)
            syncNow();
    });
    m_periodic.start();
    m_soon.setSingleShot(true);
    m_soon.setInterval(kAfterChangeMs);
    connect(&m_soon, &QTimer::timeout, this, &SyncController::syncNow);

    // After local changes, when the app comes to the front, when data is ready
    connect(app->store(), &Qupil::Store::dataChanged, this, [this] {
        if (!m_applyingRemote && m_autoSync)
            scheduleSoon();
    });
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive && m_autoSync)
            QTimer::singleShot(1500, this, &SyncController::syncNow);
    });
    connect(app, &AppController::phaseChanged, this, [this] {
        if (m_app->phase() == AppController::Ready && m_autoSync)
            QTimer::singleShot(3000, this, &SyncController::syncNow);
    });
    // After an import or restore the data on this device is a different one:
    // pause until the user decides how it goes together with the folder
    connect(app, &AppController::testModeChanged, this, [this] {
        m_soon.stop();
        if (!m_app->testMode() && m_autoSync)
            QTimer::singleShot(3000, this, &SyncController::syncNow);
        // A folder check dropped by the switch is done again (round 13)
        if (!m_app->testMode() && connected() && m_key.isEmpty() && !m_checking)
            checkFolder();
    });
    connect(app, &AppController::deviceReset, this, &SyncController::resetAll);
    connect(app, &AppController::dataReplaced, this, [this] {
        if (m_app->testMode())
            return;   // a backup put into the sample data: the real data is the same
        if (!m_replacingData && connected() && !m_key.isEmpty())
            forgetKey(qtTrId("sync.paused_after_replace"));
        // Whether the folder shares the data is another question for other data (OP-65)
        // – also on a page that is open, when the folder cannot be asked just now
        if (!m_replacingData && connected()) {
            emit folderExistsChanged();
            checkFolder();
        }
    });
    connect(app, &AppController::busyChanged, this, [this] {
        if (!m_app->busy() && m_syncAgain) {
            m_syncAgain = false;
            QTimer::singleShot(500, this, &SyncController::syncNow);
        }
    });
    if (connected())
        QTimer::singleShot(3000, this, [this] {
            if (m_key.isEmpty())
                checkFolder();
            else if (m_autoSync)
                syncNow();
        });
}

SyncController::~SyncController()
{
    if (s_instance == this)
        s_instance = nullptr;
}

SyncController *SyncController::instance()
{
    return s_instance;
}

SyncController *SyncController::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT_X(s_instance, "SyncController", "create the instance in main() before loading QML");
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

// ---------------------------------------------------------------------------- settings

void SyncController::loadSettings()
{
    QSettings s;
    s.beginGroup(u"sync"_s);
    m_server = QUrl(s.value(u"server"_s).toString());
    m_loginName = s.value(u"loginName"_s).toString();
    m_userId = s.value(u"userId"_s, m_loginName).toString();
    m_appPassword = s.value(u"appPassword"_s).toString();
    m_key = QByteArray::fromBase64(s.value(u"key"_s).toByteArray());
    if (m_key.size() != Qupil::Crypto::KeySize)
        m_key.clear();
    m_autoSync = s.value(u"auto"_s, true).toBool();
    m_lastSync = s.value(u"lastSync"_s).toString();
    m_devices.clear();
    const QJsonArray devices = QJsonDocument::fromJson(s.value(u"deviceList"_s).toByteArray()).array();
    for (const QJsonValue &v : devices)
        m_devices << v.toObject().toVariantMap();
    if (devices.isEmpty()) {
        // Before the versions: names only
        for (const QString &name : s.value(u"devices"_s).toStringList())
            m_devices << QVariantMap { { u"name"_s, name }, { u"schema"_s, 0 } };
    }
    m_folderExists = s.value(u"folderExists"_s, false).toBool();
    QString fallback = QSysInfo::machineHostName();
    if (fallback.isEmpty() || fallback == u"localhost"_s)
        fallback = QSysInfo::prettyProductName();
    m_deviceName = s.value(u"deviceName"_s, fallback).toString();
}

void SyncController::saveSettings()
{
    QSettings s;
    s.beginGroup(u"sync"_s);
    s.setValue(u"server"_s, m_server.toString());
    s.setValue(u"loginName"_s, m_loginName);
    s.setValue(u"userId"_s, m_userId);
    s.setValue(u"appPassword"_s, m_appPassword);
    s.setValue(u"key"_s, m_key.toBase64());
    s.setValue(u"auto"_s, m_autoSync);
    s.setValue(u"lastSync"_s, m_lastSync);
    s.setValue(u"deviceList"_s, QJsonDocument(QJsonArray::fromVariantList(m_devices)).toJson(QJsonDocument::Compact));
    s.remove(u"devices"_s);
    s.setValue(u"folderExists"_s, m_folderExists);
    s.setValue(u"deviceName"_s, m_deviceName);
}

void SyncController::setAutoSync(bool on)
{
    if (on == m_autoSync)
        return;
    m_autoSync = on;
    saveSettings();
    emit autoSyncChanged();
}

void SyncController::setDeviceName(const QString &name)
{
    const QString n = name.trimmed();
    if (n.isEmpty() || n == m_deviceName)
        return;
    m_deviceName = n;
    saveSettings();
    emit deviceNameChanged();
}

void SyncController::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    emit busyChanged();
    if (!busy && m_checkAgain) {
        m_checkAgain = false;
        QTimer::singleShot(0, this, [this] {
            if (m_key.isEmpty())
                checkFolder();
        });
    }
}

void SyncController::setError(const QString &error)
{
    m_error = error;
    emit statusChanged();
}

void SyncController::scheduleSoon()
{
    if (connected() && !m_key.isEmpty() && !m_app->testMode())
        m_soon.start();
}

void SyncController::forgetKey(const QString &reason)
{
    Qupil::Crypto::wipe(m_key);
    m_key.clear();
    saveSettings();
    emit accountChanged();
    if (!reason.isEmpty()) {
        setError(reason);
        emit message(reason);
    }
}

// ---------------------------------------------------------------------------- login (Nextcloud Login Flow v2)

void SyncController::connectNextcloud(const QString &serverAddress)
{
    QString address = serverAddress.trimmed();
    if (address.isEmpty())
        return;
    if (!address.contains(u"://"_s))
        address = u"https://"_s + address;
    // Accept pasted addresses like https://cloud.example.org/index.php/apps/files
    const qsizetype index = address.indexOf(u"/index.php"_s);
    if (index > 0)
        address = address.left(index);
    while (address.endsWith(u'/'))
        address.chop(1);
    m_server = QUrl(address);
    setError(QString());

    QNetworkRequest request(QUrl(address + u"/index.php/login/v2"_s));
    request.setRawHeader("User-Agent", ("Qupil (" + m_deviceName + u')').toUtf8());
    request.setTransferTimeout(30000);
    m_loginReply = m_network.post(request, QByteArray());
    emit loggingInChanged();
    connect(m_loginReply, &QNetworkReply::finished, this, [this, reply = m_loginReply.data()] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString login = o.value(u"login"_s).toString();
        m_pollEndpoint = QUrl(o.value(u"poll"_s).toObject().value(u"endpoint"_s).toString());
        m_pollToken = o.value(u"poll"_s).toObject().value(u"token"_s).toString().toUtf8();
        if (status != 200 || login.isEmpty() || !m_pollEndpoint.isValid()) {
            //: %1 = server address
            QString text = qtTrId("sync.error.server").arg(m_server.host().isEmpty() ? m_server.toString() : m_server.host());
            if (reply->error() != QNetworkReply::NoError)
                text += u" ("_s + reply->errorString() + u")"_s;   // e.g. no TLS, no network, wrong address
            setError(text);
            emit message(text);
            m_loginReply = nullptr;
            emit loggingInChanged();
            return;
        }
        m_loginReply = nullptr;
        m_pollCount = 0;
        m_pollTimer.start();
        emit loggingInChanged();
        QDesktopServices::openUrl(QUrl(login));
    });
}

void SyncController::pollLogin()
{
    if (++m_pollCount > kMaxPolls) {
        cancelLogin();
        setError(qtTrId("sync.error.login_timeout"));
        return;
    }
    QNetworkRequest request(m_pollEndpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setTransferTimeout(15000);
    QNetworkReply *reply = m_network.post(request, "token=" + QUrl::toPercentEncoding(QString::fromUtf8(m_pollToken)));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (!m_pollTimer.isActive())
            return;
        if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
            return;   // 404 until the user has logged in
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString loginName = o.value(u"loginName"_s).toString();
        const QString appPassword = o.value(u"appPassword"_s).toString();
        QUrl server(o.value(u"server"_s).toString());
        if (loginName.isEmpty() || appPassword.isEmpty())
            return;
        m_pollTimer.stop();
        emit loggingInChanged();
        fetchUserId(loginName, appPassword, server.isValid() ? server : m_server);
    });
}

void SyncController::cancelLogin()
{
    m_pollTimer.stop();
    if (m_loginReply)
        m_loginReply->abort();
    m_loginReply = nullptr;
    emit loggingInChanged();
}

// The WebDAV path uses the user id, which can differ from the login name (e.g. e-mail login)
void SyncController::fetchUserId(const QString &loginName, const QString &appPassword, const QUrl &server)
{
    QUrl url = server;
    url.setPath(url.path() + u"/ocs/v1.php/cloud/user"_s);
    url.setQuery(u"format=json"_s);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", "Basic " + (loginName + u':' + appPassword).toUtf8().toBase64());
    request.setRawHeader("OCS-APIRequest", "true");
    request.setTransferTimeout(30000);
    QNetworkReply *reply = m_network.get(request);
    const quint64 account = m_accountGeneration;
    connect(reply, &QNetworkReply::finished, this, [this, reply, loginName, appPassword, server, account] {
        reply->deleteLater();
        if (account != m_accountGeneration)
            return;   // disconnected or reset meanwhile: a late answer brings no account back
        ++m_accountGeneration;
        m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);   // another account: a replace still loading must not swap
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString id = o.value(u"ocs"_s).toObject().value(u"data"_s).toObject().value(u"id"_s).toString();
        m_server = server;
        m_loginName = loginName;
        m_userId = id.isEmpty() ? loginName : id;
        m_appPassword = appPassword;
        m_key.clear();
        m_folderExists = false;    // of the account before; checkFolder() looks
        m_folderOrigins.clear();
        saveSettings();
        emit accountChanged();
        emit folderExistsChanged();
        checkFolder();
    });
}

void SyncController::disconnectNextcloud()
{
    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);   // a replace still loading must not swap any more
    ++m_accountGeneration;
    cancelLogin();
    Qupil::Crypto::wipe(m_key);
    m_appPassword.clear();
    m_loginName.clear();
    m_userId.clear();
    m_lastSync.clear();
    m_devices.clear();
    m_folderExists = false;
    saveSettings();
    emit accountChanged();
    emit folderExistsChanged();
    setError(QString());
}

void SyncController::removeDevice(const QString &id)
{
    if (id.isEmpty())
        return;
    QSettings s;
    QStringList remove = s.value(u"device/remove"_s).toStringList();
    if (!remove.contains(id))
        remove << id;
    s.setValue(u"device/remove"_s, remove);
    for (qsizetype i = m_devices.size() - 1; i >= 0; --i)
        if (m_devices.at(i).toMap().value(u"id"_s).toString() == id)
            m_devices.removeAt(i);
    saveSettings();
    emit statusChanged();
    if (connected())
        syncNow();
}

//! Qupil on this device is reset: no account, no server, the device name of a new install
void SyncController::resetAll()
{
    m_app->cancelReplace(AppController::ReplaceBy::Nextcloud);
    ++m_accountGeneration;
    cancelLogin();
    m_soon.stop();
    m_pollEndpoint.clear();
    m_pollToken.clear();
    m_pollCount = 0;
    Qupil::Crypto::wipe(m_key);
    m_key.clear();
    m_appPassword.clear();
    m_server.clear();
    m_loginName.clear();
    m_userId.clear();
    m_lastSync.clear();
    m_devices.clear();
    m_folderOrigins.clear();
    m_folderExists = false;
    m_syncAgain = false;
    QSettings s;
    s.remove(u"sync"_s);
    s.sync();
    loadSettings();   // the defaults of a new install (automatic sync, the computer's name)
    emit accountChanged();
    emit folderExistsChanged();
    emit autoSyncChanged();
    emit deviceNameChanged();
    setError(QString());
}

// ---------------------------------------------------------------------------- password and sync

bool SyncController::sharesData() const
{
    return anyKnown(m_folderOrigins, m_app->syncHistory());
}

bool SyncController::anyKnown(const QStringList &origins, const QStringList &known)
{
    return std::any_of(origins.cbegin(), origins.cend(), [&known](const QString &origin) { return known.contains(origin); });
}

void SyncController::checkFolder()
{
    if (!connected() || m_app->testMode())
        return;
    if (m_busy) {
        m_checkAgain = true;   // not beside a setup or a sync: its end would end their "busy"
        return;
    }
    const Account account { m_server, m_loginName, m_userId, m_appPassword };
    const quint64 generation = m_accountGeneration;
    struct Result { std::optional<bool> exists; QStringList origins; QString error; int http = 0; };
    m_checking = true;
    setBusy(true);
    const auto stop = [this] {   // the data was switched meanwhile, or no worker started
        m_checking = false;
        setBusy(false);
    };
    const bool started = inWorkerForData<Result>(m_app, this, [account] {
        WebDavFolder folder(account.server, account.loginName, account.userId, account.password);
        FolderSync sync(nullptr, &folder);
        Result r;
        r.exists = sync.isSetUp();
        if (r.exists.value_or(false))
            r.origins = sync.origins().value_or(QStringList());
        r.error = sync.error();
        r.http = folder.lastStatus();
        return r;
    }, [this, generation](const Result &r) {
        m_checking = false;
        setBusy(false);
        if (generation != m_accountGeneration)
            return;   // about the account before
        if (!r.exists) {
            // Never over a reason that stands there (the sync pauses because of other data)
            if (r.http == 401 || m_error.isEmpty())
                setError(r.http == 401 ? qtTrId("sync.error.access_denied") : r.error);
            return;
        }
        m_folderExists = *r.exists;
        m_folderOrigins = r.origins;
        saveSettings();
        emit folderExistsChanged();
    }, [this, stop] {
        stop();
        if (m_key.isEmpty())
            checkFolder();   // for the data open now (not in the test mode)
    });
    if (!started) {
        stop();
        if (m_error.isEmpty())
            setError(qtTrId("work.no_thread"));
    }
}

void SyncController::setPassword(const QString &password, JoinMode joinMode)
{
    if (!connected() || password.isEmpty() || m_busy || m_app->testMode())
        return;
    const Account account { m_server, m_loginName, m_userId, m_appPassword };
    struct Result { QByteArray key; FolderSync::Status status = FolderSync::Status::Failed; QString error; bool unknown = false; bool other = false; QStringList origins; QString keptAs; bool startedOver = false; int http = 0; FolderSync::Loaded loaded; };
    // Replacing by the folder's (review round 15): first the whole folder is loaded into a new
    // database, then – only when that is complete – it takes the place of the data. Not when
    // the data are already waiting for the folder's (nothing of this device to keep)
    const bool replace = joinMode == ReplaceLocal && !m_app->awaitingSync();
    // A password for a new folder: the page asked nothing about the data, there was none. One that
    // is there after all (renamed back, set up by another device) is not joined unasked
    const bool forNew = joinMode == Merge && !m_folderExists;
    // The same data as here: the page asked nothing about them. Looked at again before joining,
    // another device may have started over meanwhile
    const bool unasked = joinMode == Merge && m_folderExists && sharesData();
    const QStringList known = m_app->syncHistory();
    const FolderSync::Want want = forNew ? FolderSync::Want::New : FolderSync::Want::Existing;
    const QString loadedPath = QFileInfo(m_app->databasePath()).dir().filePath(u"work/from-folder.db"_s);
    const QString deviceName = m_deviceName;
    const QString appVersion = m_app->versionText();
    m_app->cancelReplace(AppController::ReplaceBy::Wifi);   // the newer decision about the data counts
    const AppController::ReplaceTicket ticket = m_app->beginReplace(AppController::ReplaceBy::Nextcloud);
    const quint64 generation = m_accountGeneration;
    setBusy(true);
    setError(QString());
    if (replace)
        emit message(qtTrId("sync.replace_loading"));   // open windows close with the swap (OP-75)
    // Held until it is done (review round 14): unlocking may create the folder, starting over
    // replaces it on the server – dropping the answer after a switch would leave the server
    // changed and the next default ("replace by the folder's") could empty this device's data.
    // So no switch of the data while it runs; it replaces them itself (replaceWithLoadedFromHeldWork)
    const bool started = inWorker<Result>(m_app, this, [account, password, joinMode, replace, forNew, want, unasked, known, loadedPath, deviceName, appVersion] {
        WebDavFolder folder(account.server, account.loginName, account.userId, account.password);
        FolderSync sync(nullptr, &folder);
        Result r;
        const std::optional<bool> setUp = sync.isSetUp();
        r.unknown = !setUp;
        if ((replace || forNew) && r.unknown) {
            // Not known whether there is a folder: "replace" must not become "merge" (OP-72), nor
            // a new folder joining an old one
            r.error = sync.error();
            r.http = folder.lastStatus();
            return r;
        }
        // What the page asked about, and nothing else, also when the folder comes or goes this
        // moment (review rounds 2 and 3)
        r.key = joinMode == StartOver ? sync.startOver(password, &r.status) : sync.unlock(password, &r.status, want);
        r.error = sync.error();
        r.http = folder.lastStatus();
        r.keptAs = sync.keptAs();
        r.startedOver = sync.keptByStartingOver();
        if (!r.key.isEmpty() && unasked) {
            const std::optional<QStringList> origins = sync.origins();
            r.origins = origins.value_or(QStringList());
            r.other = origins && !anyKnown(*origins, known);
            if (!origins || r.other) {   // not known: not joined either
                Qupil::Crypto::wipe(r.key);
                r.key.clear();
                r.error = sync.error();
                r.http = folder.lastStatus();
            }
        }
        if (!r.key.isEmpty() && replace)
            r.loaded = FolderSync::loadInto(loadedPath, &folder, r.key, deviceName, appVersion);
        return r;
    }, [this, replace, loadedPath, ticket, generation](const Result &r) {
        setBusy(false);
        if (generation != m_accountGeneration) {
            // Disconnected meanwhile: nothing was joined, the question stays, no key is kept
            Qupil::TakeOver::removeDatabaseFiles(loadedPath);
            return;
        }
        // The technical reason beside the plain one, for a question to the administrator
        const auto unreadable = [](const QString &reason) {
            return reason.isEmpty() ? QString() : u" ("_s + reason + u')';
        };
        if (replace && r.unknown && r.http != 401) {
            setError(qtTrId("sync.replace_unreadable") + unreadable(r.error));
            emit message(qtTrId("sync.replace_unreadable"));
            return;
        }
        // Said together with what came of it: the screen shows one message at a time
        const QString kept = r.keptAs.isEmpty() ? QString() : (r.startedOver ? qtTrId("sync.folder_put_aside") : qtTrId("sync.folder_kept")).arg(r.keptAs) + u' ';
        if (r.other) {
            m_folderOrigins = r.origins;
            emit folderExistsChanged();   // the page asks now
            emit message(qtTrId("sync.folder_other"));
            return;
        }
        if (r.status == FolderSync::Status::AlreadyThere) {
            m_folderExists = true;
            m_folderOrigins.clear();   // what was known is about another folder
            saveSettings();
            emit folderExistsChanged();
            emit message(kept + qtTrId("sync.folder_there"));
            checkFolder();   // whether it is the same data; else the page asks
            return;
        }
        if (r.status == FolderSync::Status::NoPassword) {
            // Removed or renamed since it was seen: nothing replaced, joined or uploaded. The page
            // now offers to set one up, which is a decision of its own
            m_folderExists = false;
            m_folderOrigins.clear();
            saveSettings();
            setError(qtTrId("sync.replace_gone"));
            emit folderExistsChanged();
            emit message(qtTrId("sync.replace_gone"));
            return;
        }
        if (r.status == FolderSync::Status::WrongPassword) {
            emit message(qtTrId("sync.wrong_password"));
            return;
        }
        if (r.key.isEmpty()) {
            const QString text = r.http == 401 ? qtTrId("sync.error.access_denied") : r.error;
            setError(text);
            emit message(kept + qtTrId("sync.failed").arg(text));
            return;
        }
        if (!kept.isEmpty())
            emit message(kept.trimmed());
        if (replace && !r.loaded.complete()) {
            // The folder could not be loaded completely, or holds no data: nothing is replaced,
            // nothing joined, the question stays (loadInto removed what it had loaded)
            const QString text = r.loaded.status == FolderSync::Status::Ok ? qtTrId("sync.replace_empty")
                : r.loaded.status == FolderSync::Status::Outdated ? qtTrId("sync.error.newer_version")
                : qtTrId("sync.replace_unreadable");
            setError(r.loaded.status == FolderSync::Status::Failed ? text + unreadable(r.loaded.error) : text);
            emit message(text);
            return;
        }
        m_key = r.key;
        m_folderExists = true;
        saveSettings();
        if (replace) {
            m_replacingData = true;
            const AppController::Replaced replaced = m_app->replaceWithLoaded(loadedPath, ticket);
            m_replacingData = false;
            if (replaced != AppController::Replaced::Yes) {
                forgetKey(QString());
                // Failed: the reason is on the screen already (takeOverFailed)
                if (replaced == AppController::Replaced::Changed)
                    emit message(qtTrId("sync.replace_changed"));
                return;   // still asked before joining next time (the decision did not happen)
            }
        }
        m_app->joinDecided();
        emit accountChanged();
        emit folderExistsChanged();
        syncNow();   // holds the data itself, nested in this hold
    });
    if (!started) {
        setBusy(false);
        emit message(qtTrId("work.no_thread"));
    }
}

void SyncController::syncNow()
{
    // Test mode: sample data, never into the Nextcloud folder
    if (!connected() || m_key.isEmpty() || m_app->phase() != AppController::Ready || m_app->testMode())
        return;
    if (m_busy || m_app->busy()) {
        m_syncAgain = true;   // after the running sync or the import
        return;
    }
    m_soon.stop();
    const Account account { m_server, m_loginName, m_userId, m_appPassword };
    const QByteArray key = m_key;
    const QString databasePath = m_app->databasePath();
    const QString deviceName = m_deviceName;
    const QString appVersion = m_app->versionText();
    // Device files to delete: this device's earlier ids, devices taken out of the list
    const QStringList removeDevices = QSettings().value(u"device/remove"_s).toStringList();
    struct Result { FolderSync::Status status = FolderSync::Status::Failed; FolderSync::Stats stats; QString error; int http = 0; };
    setBusy(true);
    const auto work = [account, key, databasePath, deviceName, appVersion, removeDevices] {
        Result r;
        // Own connection: the GUI keeps working while the sync runs
        Qupil::Database db;
        QString error;
        if (!db.open(databasePath, &error)) {
            r.status = FolderSync::Status::Failed;
            r.error = error;
            return r;
        }
        Qupil::Store store(&db);
        WebDavFolder folder(account.server, account.loginName, account.userId, account.password);
        FolderSync sync(&store, &folder);
        sync.setAppVersion(appVersion);
        sync.setDevicesToRemove(removeDevices);
        r.status = sync.run(key, deviceName, &r.stats);
        r.error = sync.error();
        r.http = folder.lastStatus();
        db.close();
        return r;
    };
    const quint64 generation = m_accountGeneration;
    const auto done = [this, generation](const Result &r) {
        setBusy(false);
        const auto told = qScopeGuard([this] { m_app->tellStudentsBack(); });   // whatever became of the sync
        const bool sameAccount = generation == m_accountGeneration;
        if (!sameAccount && r.status != FolderSync::Status::Ok) {
            // Disconnected meanwhile: an error of the account before is no news any more
        } else if (r.status == FolderSync::Status::Ok) {
            m_lastSync = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
            if (!r.stats.removedDevices.isEmpty()) {
                QSettings s;
                QStringList remove = s.value(u"device/remove"_s).toStringList();
                for (const QString &id : r.stats.removedDevices)
                    remove.removeAll(id);
                s.setValue(u"device/remove"_s, remove);
            }
            m_devices.clear();
            for (const FolderSync::Device &d : r.stats.devices) {
                m_devices << QVariantMap { { u"id"_s, d.id }, { u"name"_s, d.name }, { u"platform"_s, d.platform },
                                           { u"app"_s, d.app }, { u"lastSync"_s, d.lastSync }, { u"schema"_s, d.schema } };
            }
            if (!sameAccount) {   // what arrived is in the data and shown, the account is gone
                m_lastSync.clear();
                m_devices.clear();
            }
            m_error.clear();
            saveSettings();
            if (r.stats.applied > 0) {
                // Our clock must not fall behind what other devices wrote
                m_app->database()->clock().observe(r.stats.maxTime);
                m_applyingRemote = true;   // no new sync because of these changes
                m_app->store()->notifyReset();
                m_applyingRemote = false;
            }
            if (m_app->awaitingSync()) {
                m_app->syncArrived();
                emit firstSyncDone();
            }
            // Changes only a newer Qupil can show change nothing here, but their number
            if (r.stats.downloaded > r.stats.applied)
                m_app->refreshInfo();
            emit statusChanged();
        } else if (r.status == FolderSync::Status::WrongPassword) {
            // Another device started over with a new password
            forgetKey(qtTrId("sync.password_changed"));
            checkFolder();   // which devices the new folder has
        } else if (r.status == FolderSync::Status::NoPassword) {
            // The folder was removed on the server
            m_folderExists = false;
            m_folderOrigins.clear();
            emit folderExistsChanged();
            forgetKey(qtTrId("sync.folder_missing"));
        } else if (r.status == FolderSync::Status::Outdated) {
            setError(qtTrId("sync.error.newer_version"));
        } else {
            setError(r.http == 401 ? qtTrId("sync.error.access_denied") : r.error);
        }
        if (m_syncAgain) {
            m_syncAgain = false;
            QTimer::singleShot(500, this, &SyncController::syncNow);
        }
    };
    // Held by inWorker (after done() it lets go: that may finish an import that waited)
    if (!inWorker<Result>(m_app, this, work, done)) {
        setBusy(false);
        setError(qtTrId("work.no_thread"));
    }
}
