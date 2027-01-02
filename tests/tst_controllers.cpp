// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The controllers for the Nextcloud and the Wi-Fi with the real app controller: a small WebDAV
// server and a second device in this process, whose answers the test can hold back – what
// happens when the user decides otherwise while something is still loading (OP-70, OP-79, OP-80).

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QPointer>
#include <QScopeGuard>
#include <QSemaphore>
#include <QSet>
#include <QSettings>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <functional>
#include <memory>

#include "AppController.h"
#include "BackgroundWork.h"
#include "Booklet.h"
#include "BookletService.h"
#include "Clock.h"
#include "OldAppName.h"
#include "Crypto.h"
#include "DataService.h"
#include "Database.h"
#include "DeviceMark.h"
#include "Discovery.h"
#include "FolderSync.h"
#include "Practice.h"
#include "Schema.h"
#include "SocketChannel.h"
#include "Store.h"
#include "SyncController.h"
#include "WebDavFolder.h"
#include "WifiController.h"

using namespace Qt::StringLiterals;

namespace Qupil {
//! Test access to the guarded schema-9 path, exactly as test mode opens it
class DatabaseTestAccess
{
public:
    static bool openTestMode(Database &db, const QString &path, QString *error) { return db.openInternal(path, 9, true, error); }
};
} // namespace Qupil

using namespace Qupil;

namespace {

//! No device discovery in a test: nothing is announced in the network it runs in
class NoDiscovery : public Discovery
{
public:
    using Discovery::Discovery;
    void announce(const QString &, const QString &, quint16, bool) override { }
    void withdraw() override { }
    void browse() override { }
    void stopBrowsing() override { }
};

bool waitUntil(const std::function<bool()> &condition, int timeoutMs = 20000)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition()) {
        if (timer.elapsed() > timeoutMs)
            return false;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
    return true;
}

/*!
    As much of a Nextcloud as Qupil uses, in memory. holdNext() keeps the next request that
    contains a text waiting until release().
*/
class FakeCloud : public QObject
{
public:
    FakeCloud()
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    QUrl url() const { return QUrl(u"http://127.0.0.1:%1"_s.arg(m_server.serverPort())); }
    void holdNext(const QByteArray &text) { m_holdText = text; }
    void failNext(const QByteArray &text) { m_failText = text; }
    //! The next request that contains the text is carried out, but its answer gets lost
    void loseAnswer(const QByteArray &text) { m_loseText = text; }
    //! The answer to the next request that contains the text breaks off: all of it announced,
    //! nothing of the content sent
    void cutNext(const QByteArray &text) { m_cutText = text; }
    bool holding() const { return m_held != nullptr; }
    void release()
    {
        const auto answer = std::move(m_held);
        m_held = nullptr;
        if (answer)
            answer();
    }

    QMap<QString, QByteArray> files;
    QSet<QString> folders;
    QSet<QString> links;   // shares by link that work: the token, here the share id too
    int made = 0;
    int requests = 0;

private:
    void read(QTcpSocket *socket)
    {
        QByteArray &buffer = m_buffers[socket];
        buffer += socket->readAll();
        const qsizetype end = buffer.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        qsizetype length = 0;
        QByteArray destination;
        bool onlyNew = false;
        const QList<QByteArray> lines = buffer.left(end).split('\n');
        for (const QByteArray &line : lines) {
            const qsizetype colon = line.indexOf(':');
            const QByteArray name = line.left(colon).toLower();
            if (name == "content-length")
                length = line.mid(colon + 1).trimmed().toLongLong();
            else if (name == "destination")
                destination = line.mid(colon + 1).trimmed();
            else if (name == "if-none-match")
                onlyNew = line.mid(colon + 1).trimmed() == "*";
        }
        if (buffer.size() < end + 4 + length)
            return;
        const QByteArray body = buffer.mid(end + 4, length);
        const QByteArray first = lines.first().trimmed();
        m_buffers.remove(socket);
        ++requests;
        const auto answer = [this, socket = QPointer<QTcpSocket>(socket), first, destination, body, onlyNew] {
            if (socket)
                handle(socket, first, destination, body, onlyNew);
        };
        if (!m_failText.isEmpty() && first.contains(m_failText)) {
            m_failText.clear();
            reply(socket, 503);
            return;
        }
        if (!m_holdText.isEmpty() && first.contains(m_holdText)) {
            m_holdText.clear();
            m_held = answer;
            return;
        }
        answer();
    }

    static QString filePath(const QByteArray &target)
    {
        QString path = QUrl(QString::fromLatin1(target)).path(QUrl::FullyDecoded);
        path = path.section(u"/remote.php/dav/files/"_s, 1).section(u'/', 1);   // without the user
        while (path.endsWith(u'/'))
            path.chop(1);
        return path;
    }

    static void reply(QTcpSocket *socket, int status, const QByteArray &body = {})
    {
        socket->write("HTTP/1.1 " + QByteArray::number(status) + " X\r\nConnection: close\r\nContent-Length: "
                      + QByteArray::number(body.size()) + "\r\n\r\n" + body);
        socket->disconnectFromHost();
    }

    void handle(QTcpSocket *socket, const QByteArray &first, const QByteArray &destination, const QByteArray &body, bool onlyNew)
    {
        const QList<QByteArray> words = first.split(' ');
        const QByteArray verb = words.value(0);
        const QByteArray target = words.value(1);
        if (target.contains("/index.php/login/v2/poll")) {
            reply(socket, 200, QJsonDocument(QJsonObject { { u"server"_s, url().toString() }, { u"loginName"_s, u"neu"_s },
                                                           { u"appPassword"_s, u"geheim"_s } }).toJson());
        } else if (target.contains("/index.php/login/v2")) {
            reply(socket, 200, QJsonDocument(QJsonObject {
                { u"login"_s, url().toString() + u"/anmelden"_s },
                { u"poll"_s, QJsonObject { { u"token"_s, u"t"_s }, { u"endpoint"_s, url().toString() + u"/index.php/login/v2/poll"_s } } } }).toJson());
        } else if (target.contains("/ocs/v1.php/cloud/user")) {
            reply(socket, 200, R"({"ocs":{"data":{"id":"neu"}}})");
        } else if (target.contains("/capabilities")) {
            reply(socket, 200, R"({"ocs":{"meta":{"statuscode":200},"data":{"capabilities":{"files_sharing":{"api_enabled":true,"public":{"enabled":true,"upload":true}}}}}})");
        } else if (verb == "POST" && target.contains("/shares")) {
            const QString link = u"link%1"_s.arg(++made);
            links.insert(link);
            reply(socket, 200, QJsonDocument(QJsonObject { { u"ocs"_s, QJsonObject { { u"meta"_s, QJsonObject { { u"statuscode"_s, 200 } } },
                { u"data"_s, QJsonObject { { u"id"_s, link }, { u"token"_s, link }, { u"permissions"_s, 5 } } } } } }).toJson());
        } else if (verb == "DELETE" && target.contains("/shares/")) {
            links.remove(QString::fromUtf8(target.mid(target.lastIndexOf('/') + 1).split('?').first()));
            reply(socket, 200, R"({"ocs":{"meta":{"statuscode":200},"data":[]}})");
        } else if (target.contains("/public.php/dav/files/")) {
            reply(socket, links.contains(QString::fromUtf8(target).section(u"/files/"_s, 1).section(u'/', 0, 0)) ? 207 : 404);
        } else if (target.contains("/public.php/webdav")) {
            reply(socket, 401);
        } else {
            dav(socket, verb, filePath(target), filePath(destination), body, onlyNew);
        }
    }

    void dav(QTcpSocket *socket, const QByteArray &verb, const QString &path, const QString &to, const QByteArray &body, bool onlyNew)
    {
        if (verb == "MKCOL") {
            const bool known = folders.contains(path);
            folders.insert(path);
            reply(socket, known ? 405 : 201);
        } else if (verb == "PUT" && onlyNew && files.contains(path)) {
            reply(socket, 412);   // If-None-Match: * – never over a file that is there
        } else if (verb == "PUT") {
            files.insert(path, body);
            const bool lost = !m_loseText.isEmpty() && path.endsWith(QString::fromUtf8(m_loseText));
            if (lost)
                m_loseText.clear();
            reply(socket, lost ? 504 : 201);
        } else if (verb == "GET") {
            if (!m_cutText.isEmpty() && path.endsWith(QString::fromUtf8(m_cutText)) && files.contains(path)) {
                m_cutText.clear();
                socket->write("HTTP/1.1 200 X\r\nConnection: close\r\nContent-Length: " + QByteArray::number(files.value(path).size()) + "\r\n\r\n");
                socket->disconnectFromHost();
                return;
            }
            files.contains(path) ? reply(socket, 200, files.value(path)) : reply(socket, 404);
        } else if (verb == "DELETE") {
            reply(socket, files.remove(path) ? 204 : 404);
        } else if (verb == "MOVE") {
            const auto renamed = [&](const QString &p) { return to + p.mid(path.size()); };
            QMap<QString, QByteArray> f;
            for (auto it = files.cbegin(); it != files.cend(); ++it)
                f.insert(it.key().startsWith(path + u'/') ? renamed(it.key()) : it.key(), it.value());
            QSet<QString> d;
            for (const QString &p : std::as_const(folders))
                d.insert(p == path || p.startsWith(path + u'/') ? renamed(p) : p);
            files = f;
            folders = d;
            reply(socket, 201);
        } else if (verb == "PROPFIND") {
            if (!folders.contains(path)) {
                reply(socket, 404);
                return;
            }
            QByteArray xml = "<?xml version=\"1.0\"?><d:multistatus xmlns:d=\"DAV:\">";
            const auto entry = [&](const QString &p, bool folder) {
                xml += "<d:response><d:href>/remote.php/dav/files/lehrkraft/" + QUrl::toPercentEncoding(p, "/")
                    + (folder ? "/" : "") + "</d:href><d:propstat><d:prop><d:resourcetype>"
                    + (folder ? "<d:collection/>" : "") + "</d:resourcetype></d:prop></d:propstat></d:response>";
            };
            const auto inside = [&](const QString &p) {
                return p.startsWith(path + u'/') && !p.mid(path.size() + 1).contains(u'/');
            };
            entry(path, true);
            for (const QString &p : std::as_const(folders))
                if (inside(p))
                    entry(p, true);
            for (auto it = files.cbegin(); it != files.cend(); ++it)
                if (inside(it.key()))
                    entry(it.key(), false);
            reply(socket, 207, xml + "</d:multistatus>");
        } else {
            reply(socket, 405);
        }
    }

    QByteArray m_loseText;
    QByteArray m_cutText;
    QTcpServer m_server;
    QHash<QTcpSocket *, QByteArray> m_buffers;
    QByteArray m_holdText, m_failText;
    std::function<void()> m_held;
};

//! Breaks off after some frames
class CutChannel : public SocketChannel
{
public:
    CutChannel(QTcpSocket *socket, int frames)
        : SocketChannel(socket)
        , m_left(frames)
    {
    }
    bool send(const QByteArray &frame) override { return m_left-- > 0 && SocketChannel::send(frame); }

private:
    int m_left;
};

//! Another device in the same Wi-Fi: answers one connection, but only after letGo()
class OtherDevice
{
public:
    OtherDevice(const QString &database, const WifiSync::Identity &me, const WifiSync::ServerState &state,
                int frames = 1000000)
    {
        m_thread.reset(QThread::create([this, database, me, state, frames] {
            QTcpServer server;
            server.listen(QHostAddress::LocalHost, 0);
            port = server.serverPort();
            m_listening.release();
            if (!server.waitForNewConnection(20000))
                return;
            std::unique_ptr<QTcpSocket> socket(server.nextPendingConnection());
            m_connected.release();
            if (!m_go.tryAcquire(1, 20000))
                return;
            Database db;
            if (!db.open(database))
                return;
            Store store(&db);
            CutChannel channel(socket.get(), frames);
            WifiSync::serve(&channel, &store, me, state);
            socket->disconnectFromHost();
            if (socket->state() != QAbstractSocket::UnconnectedState)
                socket->waitForDisconnected(1000);
        }));
        m_thread->start();
        m_listening.acquire();
    }
    ~OtherDevice()
    {
        m_go.release();
        if (!m_connected.available()) {   // nobody came: do not wait for the timeout
            QTcpSocket s;
            s.connectToHost(QHostAddress::LocalHost, port);
            s.waitForConnected(1000);
        }
        m_thread->wait();
    }
    bool connected() { return m_connected.available() > 0; }
    void letGo() { m_go.release(); }

    quint16 port = 0;

private:
    std::unique_ptr<QThread> m_thread;
    QSemaphore m_listening, m_connected, m_go;
};

bool addStudent(const QString &path, const QString &forename)
{
    QDir().mkpath(QFileInfo(path).path());
    Database db;
    if (!db.open(path))
        return false;
    Store store(&db);
    return !store.create(u"student"_s, { { u"forename"_s, forename }, { u"surname"_s, u"Beispiel"_s } }).isEmpty();
}

int studentsIn(const QString &path, const QString &forename)
{
    const QString name = u"count-"_s + forename;
    int n = -1;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(u"QSQLITE"_s, name);
        db.setDatabaseName(path);
        db.setConnectOptions(u"QSQLITE_OPEN_READONLY"_s);
        if (db.open()) {
            QSqlQuery q(db);
            q.prepare(u"SELECT COUNT(*) FROM student WHERE forename = ? AND deleted = 0"_s);
            q.addBindValue(forename);
            if (q.exec() && q.next())
                n = q.value(0).toInt();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return n;
}

const QString kPassword = u"Geige 3/4"_s;

} // namespace

Discovery *Discovery::create(QObject *parent)
{
    return new NoDiscovery(parent);
}

class TestControllers : public QObject
{
    Q_OBJECT

private:
    //! This device: a student of its own, the account of the fake Nextcloud, two controllers
    struct Device
    {
        QTemporaryDir temp;
        std::unique_ptr<AppController> app;
        std::unique_ptr<SyncController> sync;
        std::unique_ptr<WifiController> wifi;

        QString live() const { return QDir(temp.path()).filePath(u"qupil.db"_s); }
        QString work(const QString &name) const { return QDir(temp.path()).filePath(u"work/"_s + name); }
        bool asks() const { return app->database()->meta(u"ask_before_joining"_s) == u"1"_s; }

        bool start(bool withWifi = false)
        {
            if (!temp.isValid() || !addStudent(live(), u"Hier"_s))
                return false;
            app = std::make_unique<AppController>(temp.path(), nullptr);
            if (app->phase() != AppController::Ready)
                return false;
            app->database()->setMeta(u"ask_before_joining"_s, u"1"_s);   // as after a restore
            sync = std::make_unique<SyncController>(app.get(), nullptr);
            if (withWifi)
                wifi = std::make_unique<WifiController>(app.get(), sync.get(), nullptr);
            return true;
        }
        ~Device()
        {
            wifi.reset();
            sync.reset();
            app.reset();
        }
    };

    static void signIn(const FakeCloud &cloud)
    {
        QSettings s;
        s.beginGroup(u"sync"_s);
        s.setValue(u"server"_s, cloud.url().toString());
        s.setValue(u"loginName"_s, u"lehrkraft"_s);
        s.setValue(u"userId"_s, u"lehrkraft"_s);
        s.setValue(u"appPassword"_s, u"geheim"_s);
        s.setValue(u"auto"_s, false);
        s.setValue(u"folderExists"_s, true);
    }

    //! One sync of a closed database with the folder
    static bool syncFolder(const FakeCloud &cloud, const QString &path)
    {
        Database db;
        if (!db.open(path))
            return false;
        Store store(&db);
        WebDavFolder folder(cloud.url(), u"lehrkraft"_s, u"lehrkraft"_s, u"geheim"_s);
        FolderSync sync(&store, &folder);
        FolderSync::Status status;
        const QByteArray key = sync.unlock(kPassword, &status);
        return status == FolderSync::Status::Ok && sync.run(key, u"Testgerät"_s, nullptr) == FolderSync::Status::Ok;
    }

    //! Another device's data in the folder
    static bool fillFolder(const FakeCloud &cloud, const QString &dir)
    {
        const QString path = QDir(dir).filePath(u"other.db"_s);
        if (!addStudent(path, u"Woanders"_s))
            return false;
        Database db;
        if (!db.open(path))
            return false;
        Store store(&db);
        WebDavFolder folder(cloud.url(), u"lehrkraft"_s, u"lehrkraft"_s, u"geheim"_s);
        FolderSync sync(&store, &folder);
        FolderSync::Status status;
        const QByteArray key = sync.unlock(kPassword, &status);
        return status == FolderSync::Status::Ok && sync.run(key, u"iPad"_s, nullptr) == FolderSync::Status::Ok;
    }

    WifiSync::Identity m_ipad;     // the other device
    WifiSync::Identity m_phone;    // a third one
    WifiSync::Identity m_laptop;   // this one

    //! \a phonePort: a third device, in sync with this one until now, or waiting for an answer too
    void pairedWith(quint16 port, quint16 phonePort = 0, bool phoneWaits = false)
    {
        QSettings s;
        s.beginGroup(u"wifi"_s);
        s.setValue(u"enabled"_s, true);
        s.setValue(u"id"_s, m_laptop.id);
        s.setValue(u"secret"_s, m_laptop.secretKey.toBase64());
        const auto entry = [](const WifiSync::Identity &other, quint16 at, bool waits) {
            return QJsonObject { { u"id"_s, other.id }, { u"name"_s, other.name },
                                 { u"key"_s, QString::fromLatin1(other.publicKey.toBase64()) },
                                 { u"host"_s, u"127.0.0.1"_s }, { u"port"_s, at }, { u"paused"_s, waits } };
        };
        QJsonArray peers { entry(m_ipad, port, true) };
        if (phonePort != 0)
            peers << entry(m_phone, phonePort, phoneWaits);
        s.setValue(u"peers"_s, QJsonDocument(peers).toJson());
    }

    WifiSync::ServerState knowsLaptop() const
    {
        WifiSync::ServerState state;
        WifiSync::Peer laptop;
        laptop.id = m_laptop.id;
        laptop.name = m_laptop.name;
        laptop.publicKey = m_laptop.publicKey;
        state.peers << laptop;
        state.hasData = true;
        return state;
    }

    static bool paused(const WifiController &wifi)
    {
        return !wifi.peers().isEmpty() && wifi.peers().first().toMap().value(u"paused"_s).toBool();
    }

    QTemporaryDir m_settings;

private slots:
    void whoWasBroughtBackIsInTheListAtOnce()
    {
        // The sync brought them back on its own connection and had nothing else, or failed after it:
        // the views load anew with the window (review round 1 of PR #33)
        Device d;
        QVERIFY(d.start());
        QStringList told;
        int loaded = 0;
        connect(d.app.get(), &AppController::studentsCameBack, this, [&](const QStringList &names) { told = names; });
        connect(d.app->store(), &Store::dataChanged, this, [&] { ++loaded; });
        d.app->tellStudentsBack();
        QCOMPARE(loaded, 0);
        QVERIFY(d.app->database()->setMeta(u"brought_back"_s, u"Lena Muster"_s) && d.app->database()->setMeta(u"views_outdated"_s, u"1"_s));
        d.app->tellStudentsBack();
        QCOMPARE(told, QStringList { u"Lena Muster"_s });
        QCOMPARE(loaded, 1);
        // An event is told as one, not as a student (round 3)
        QStringList events;
        connect(d.app.get(), &AppController::eventsCameBack, this, [&](const QStringList &titles) { events = titles; });
        told.clear();
        QVERIFY(d.app->database()->setMeta(u"events_back"_s, u"Vorspiel"_s) && d.app->database()->setMeta(u"views_outdated"_s, u"1"_s));
        d.app->tellStudentsBack();
        d.app->tellStudentsBack();   // once
        QCOMPARE(events, QStringList { u"Vorspiel"_s });
        QCOMPARE(told, QStringList());
        QCOMPARE(loaded, 2);
        // Something of theirs alone, a plan: nobody is told, and it is there at once (round 4)
        QVERIFY(d.app->database()->setMeta(u"views_outdated"_s, u"1"_s));
        d.app->tellStudentsBack();
        d.app->tellStudentsBack();
        QCOMPARE(loaded, 3);
    }

    void initTestCase()
    {
        QVERIFY(m_settings.isValid());
        QCoreApplication::setOrganizationName(u"QupilControllersTest"_s);
        QCoreApplication::setApplicationName(u"QupilControllersTest"_s);
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
        const auto identity = [](const QString &id, const QString &name) {
            const Crypto::KeyPair keys = Crypto::x25519KeyPair();
            return WifiSync::Identity { id, name, keys.secretKey, keys.publicKey, u"2.0.0 (test)"_s };
        };
        m_ipad = identity(u"ipad-id"_s, u"iPad"_s);
        m_phone = identity(u"phone-id"_s, u"iPhone"_s);
        m_laptop = identity(u"laptop-id"_s, u"Laptop"_s);
    }

    void cleanup()
    {
        QVERIFY(waitUntil([] { return runningWorkers() == 0; }));   // also after a failed case (OP-69)
        QCoreApplication::processEvents();
        QSettings().clear();
    }

    //! Set up from the system's backup of another device (a new iPhone, a new Mac) or of its own: the data
    //! come along with the id of the device they are of. What is written there has to reach the others, and
    //! what was written on the old one after the backup has to come (OP-117)
    void aDeviceSetUpFromABackupIsAnotherOne_data()
    {
        QTest::addColumn<bool>("goesOn");
        QTest::newRow("the old one goes on") << true;
        QTest::newRow("the same one, an older state") << false;
    }

    void aDeviceSetUpFromABackupIsAnotherOne()
    {
        QFETCH(bool, goesOn);
        FakeCloud cloud;
        QTemporaryDir old, fresh, laptop;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        const auto start = [](const QTemporaryDir &d) { return AppController(d.path(), nullptr).phase() == AppController::Ready; };
        QVERIFY(addStudent(data(old), u"Vorher"_s));
        QVERIFY(start(old));
        QVERIFY(syncFolder(cloud, data(old)));
        QVERIFY(QFile::copy(data(old), data(fresh)));   // the backup, with the settings as they were
        QVariantMap settings;
        for (const QString &key : QSettings().allKeys())
            settings.insert(key, QSettings().value(key));
        QVERIFY(addStudent(data(old), u"Alt"_s));       // after it, and in the folder
        QVERIFY(syncFolder(cloud, data(old)));

        QSettings().clear();
        for (auto it = settings.cbegin(); it != settings.cend(); ++it)
            QSettings().setValue(it.key(), it.value());
        QVERIFY(start(fresh));
        QVERIFY(addStudent(data(fresh), u"Neu"_s));     // before the first sync
        if (goesOn)
            QVERIFY(start(old) && addStudent(data(old), u"Danach"_s));
        QVERIFY(syncFolder(cloud, data(fresh)));
        QVERIFY(syncFolder(cloud, data(old)));
        QVERIFY(syncFolder(cloud, data(fresh)));
        QVERIFY(addStudent(data(laptop), u"Laptop"_s));
        QVERIFY(syncFolder(cloud, data(laptop)));
        for (const QTemporaryDir *d : { &old, &fresh, &laptop }) {
            for (const QString &name : QStringList { u"Vorher"_s, u"Alt"_s, u"Neu"_s } + (goesOn ? QStringList { u"Danach"_s } : QStringList()))
                QVERIFY2(studentsIn(data(*d), name) == 1, qPrintable(name + (d == &old ? u" on the old one"_s : d == &fresh ? u" on the new one"_s : u" on the laptop"_s)));
        }
    }

    void theMarkOfThisDevice()
    {
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath(u"device-mark"_s);
        QString device;
        QStringList kept;
        DeviceMark::setPlatform({ [&device] { return device; }, [&kept](const QString &p) { kept << p; } });
        const auto reset = qScopeGuard([] { DeviceMark::setPlatform({}); });
        const QString first = DeviceMark::of(dir.path());
        QVERIFY(!first.isEmpty());
        QCOMPARE(DeviceMark::of(dir.path()), first);
        QCOMPARE(kept, QStringList(2, path));          // said again at every start
        device = u"iphone-1"_s;                        // not known until now: no other device for that
        QCOMPARE(DeviceMark::of(dir.path()), first);
        device.clear();                                // this one cannot say what it is, the mark is of one that could
        const QString unknown = DeviceMark::of(dir.path());
        QVERIFY(!unknown.isEmpty() && unknown != first);
        QCOMPARE(DeviceMark::of(dir.path()), unknown);
        device = u"iphone-1"_s;
        QCOMPARE(DeviceMark::of(dir.path()), unknown);
        device = u"iphone-2"_s;                        // moved with everything, the mark too
        const QString second = DeviceMark::of(dir.path());
        QVERIFY(!second.isEmpty() && second != unknown);
        QCOMPARE(DeviceMark::of(dir.path()), second);
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(!f.readAll().contains("iphone"));      // only a hash of it
        f.close();
        QVERIFY(QFile::remove(path));                  // what a backup leaves out
        QVERIFY(DeviceMark::of(dir.path()) != second);
        QVERIFY(QFile::remove(path) && QDir().mkpath(path));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"could not be written"_s));
        QVERIFY(DeviceMark::of(dir.path()).isEmpty()); // no mark is no reason for another id
    }

    //! Every start keeps the id; data from a Qupil that noted no mark get one of their own once, and what
    //! was written and not synced before still goes to the others
    void dataWithoutAMarkGetAnIdOfTheirOwnOnce()
    {
        FakeCloud cloud;
        QTemporaryDir phone, laptop;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        const auto start = [](const QTemporaryDir &d) {
            AppController app(d.path(), nullptr);
            return app.phase() == AppController::Ready ? app.database()->deviceId() : QString();
        };
        const auto removed = [] { return QSettings().value(u"device/remove"_s).toStringList(); };
        QVERIFY(addStudent(data(phone), u"Hier"_s));
        QString fresh;
        {
            Database db;
            QVERIFY(db.open(data(phone)));
            fresh = db.deviceId();
        }
        const QString id = start(phone);
        QVERIFY(!id.isEmpty());
        QCOMPARE(id, fresh);   // a new database has one of its own already
        QCOMPARE(start(phone), id);
        QVERIFY(removed().isEmpty());
        QVERIFY(syncFolder(cloud, data(phone)) && addStudent(data(phone), u"Offen"_s));
        {
            Database db;
            QVERIFY(db.open(data(phone)) && db.setMeta(u"device_mark"_s, QString()));   // as from an older Qupil
        }
        const QString own = start(phone);
        QVERIFY(!own.isEmpty() && own != id);
        QCOMPARE(start(phone), own);
        QCOMPARE(removed(), QStringList { id });   // it is this device, its old entry goes
        QVERIFY(syncFolder(cloud, data(phone)) && addStudent(data(laptop), u"Laptop"_s) && syncFolder(cloud, data(laptop)));
        QCOMPARE(studentsIn(data(laptop), u"Offen"_s), 1);
        // From elsewhere: the other device goes on with its id, it stays in the list
        QSettings().remove(u"device/remove"_s);
        QVERIFY(QFile::remove(QDir(phone.path()).filePath(u"device-mark"_s)));
        QVERIFY(start(phone) != own);
        QVERIFY(removed().isEmpty());
    }

    //! The data file alone is put back from an older day (File History, Time Machine), the mark stays. What
    //! the others had from here since has to come, and what is written now has to reach them
    void anOlderDataFileOfThisDevice()
    {
        FakeCloud cloud;
        QTemporaryDir phone, laptop;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        QVERIFY(addStudent(data(phone), u"Vorher"_s));
        QVERIFY(AppController(phone.path(), nullptr).phase() == AppController::Ready);
        QVERIFY(syncFolder(cloud, data(phone)));
        const QString older = QDir(phone.path()).filePath(u"older.db"_s);
        QVERIFY(QFile::copy(data(phone), older));
        QString id;
        {
            AppController app(phone.path(), nullptr);
            id = app.database()->deviceId();
            QVERIFY(addStudent(data(phone), u"Danach"_s));
        }
        QVERIFY(syncFolder(cloud, data(phone)));
        // The first one was of the wrong day: put back again, it is as old as before
        for (int i = 0; i < 2; ++i) {
            QVERIFY(QFile::remove(data(phone)) && QFile::copy(older, data(phone)));
            QVERIFY2(AppController(phone.path(), nullptr).database()->deviceId() != id, qPrintable(u"put back %1"_s.arg(i + 1)));
            QVERIFY(addStudent(data(phone), u"Zwischendurch"_s));
            QVERIFY(syncFolder(cloud, data(phone)));   // noted under the new id, beside the old one
        }
        QVERIFY(QFile::remove(data(phone)) && QFile::rename(older, data(phone)));
        {
            AppController app(phone.path(), nullptr);
            QVERIFY(app.phase() == AppController::Ready && app.database()->deviceId() != id);
            const QStringList removed = QSettings().value(u"device/remove"_s).toStringList();
            QVERIFY(removed.contains(id));   // it is this device, its old entries go
            id = app.database()->deviceId();
            QVERIFY(!removed.contains(id));
        }
        QVERIFY(AppController(phone.path(), nullptr).database()->deviceId() == id);   // once
        QVERIFY(addStudent(data(phone), u"Neu"_s) && syncFolder(cloud, data(phone)));
        QVERIFY(addStudent(data(laptop), u"Laptop"_s) && syncFolder(cloud, data(laptop)));
        for (const QTemporaryDir *d : { &phone, &laptop })
            for (const QString &name : { u"Vorher"_s, u"Danach"_s, u"Neu"_s })
                QVERIFY2(studentsIn(data(*d), name) == 1, qPrintable(name + (d == &phone ? u" on the phone"_s : u" on the laptop"_s)));
    }

    //! A change that was taken back used up no number, and what could not be noted is asked for again
    void theLastChangeIsTheOneInTheLog()
    {
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath(u"qupil.db"_s);
        QVERIFY(addStudent(path, u"Hier"_s));
        QString id;
        {
            AppController app(dir.path(), nullptr);
            id = app.database()->deviceId();
            Store store(app.database());
            store.beginBatch();
            QVERIFY(!store.create(u"student"_s, { { u"forename"_s, u"Doch nicht"_s } }).isEmpty());
            store.endBatch(false);
            QVERIFY(!store.changesSince({}).isEmpty());
        }
        QCOMPARE(AppController(dir.path(), nullptr).database()->deviceId(), id);
        const QString older = QDir(dir.path()).filePath(u"older.db"_s);
        QVERIFY(QFile::copy(path, older) && addStudent(path, u"Danach"_s));
        {
            AppController app(dir.path(), nullptr);
            QCOMPARE(app.database()->deviceId(), id);
            QVERIFY(!Store(app.database()).changesSince({}).isEmpty());   // it goes out
        }
        QVERIFY(QFile::remove(path) && QFile::rename(older, path));
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"CREATE TRIGGER no_mark BEFORE UPDATE ON meta WHEN NEW.key = 'device_id' BEGIN SELECT RAISE(ABORT, 'no'); END"_s));
        }
        QCOMPARE(AppController(dir.path(), nullptr).database()->deviceId(), id);   // not possible this time
        {
            Database db;
            QVERIFY(db.open(path));
            QSqlQuery q(db.connection());
            QVERIFY(q.exec(u"DROP TRIGGER no_mark"_s));
        }
        QVERIFY(AppController(dir.path(), nullptr).database()->deviceId() != id);
    }

    void noRoomForTheMark_data()
    {
        QTest::addColumn<bool>("noted");
        QTest::newRow("data of another device") << true;
        QTest::newRow("data of an older Qupil") << false;
    }
    //! The new device has no room for the mark: its own id is not put off for that (and is given once)
    void noRoomForTheMark()
    {
        QFETCH(bool, noted);
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath(u"qupil.db"_s), mark = QDir(dir.path()).filePath(u"device-mark"_s);
        QVERIFY(addStudent(path, u"Hier"_s));
        const auto start = [&dir] { return AppController(dir.path(), nullptr).database()->deviceId(); };
        const QString old = start();
        QVERIFY(QFile::remove(mark) && QDir().mkpath(mark + u"/in the way"_s));
        if (!noted) {
            Database db;
            QVERIFY(db.open(path) && db.setMeta(u"device_mark"_s, QString()));
        }
        const QString own = start();
        QVERIFY(own != old);
        QCOMPARE(start(), own);
        QVERIFY(QDir(mark).removeRecursively());
        QCOMPARE(start(), own);
        QVERIFY(QFileInfo(mark).isFile());
        QVERIFY(QFile::remove(mark));
        QVERIFY(start() != own);   // noted by then
    }

    //! A backup of Qupil is loaded, its question is still open: the data are this device's by then
    void aLoadedBackupBelongsToThisDeviceAtOnce()
    {
        QTemporaryDir dir, other;
        const QString backup = QDir(other.path()).filePath(u"Sicherung.db"_s);
        QVERIFY(addStudent(backup, u"Gesichert"_s));
        AppController app(dir.path(), nullptr);
        QCOMPARE(app.phase(), AppController::Setup);
        QSignalSpy replaced(&app, &AppController::dataReplaced);
        app.takeOver(QUrl::fromLocalFile(backup));
        QVERIFY(waitUntil([&] { return replaced.count() == 1; }));
        QCOMPARE(app.phase(), AppController::Setup);
        const QString mark = app.database()->meta(u"device_mark"_s);
        QVERIFY(!mark.isEmpty() && !mark.startsWith(u"new"_s));
        const QString id = app.database()->deviceId();
        app.finishSetup();
        QCOMPARE(app.database()->deviceId(), id);
        QVERIFY(QSettings().value(u"device/remove"_s).toStringList().isEmpty());
    }

    //! The data are another device's, and the new id cannot be written just now: nothing is written and
    //! nothing goes out under the old one. It is tried again before every save and every sync
    void aFailedDeviceIdChangeDoesNotAllowWritingOrSyncing_data()
    {
        QTest::addColumn<bool>("saveFirst");
        QTest::newRow("then a save") << true;
        QTest::newRow("then a sync") << false;
    }
    void aFailedDeviceIdChangeDoesNotAllowWritingOrSyncing()
    {
        QFETCH(bool, saveFirst);
        FakeCloud cloud;
        QTemporaryDir old, fresh;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        QVERIFY(addStudent(data(old), u"Vorher"_s));
        const QString id = AppController(old.path(), nullptr).database()->deviceId();
        QVERIFY(syncFolder(cloud, data(old)) && QFile::copy(data(old), data(fresh)));
        const auto inTheWay = [&](bool on) {
            Database db;
            if (!db.open(data(fresh)))
                return false;
            QSqlQuery q(db.connection());
            return q.exec(on ? u"CREATE TRIGGER no_id BEFORE UPDATE ON meta WHEN NEW.key = 'device_id' BEGIN SELECT RAISE(ABORT, 'no'); END"_s
                             : u"DROP TRIGGER no_id"_s);
        };
        QVERIFY(inTheWay(true));
        {
            AppController app(fresh.path(), nullptr);
            QCOMPARE(app.phase(), AppController::Ready);   // everything can be read
            Store store(app.database());
            QCOMPARE(app.database()->deviceId(), id);
            QVERIFY(store.create(u"student"_s, { { u"forename"_s, u"Nicht jetzt"_s } }).isEmpty());
            app.beginSync();
            QVERIFY(!syncFolder(cloud, data(fresh)));      // also over a connection of its own
            {
                Database other;
                QVERIFY(other.open(data(fresh)) && !other.isSettled());
                Store theirs(&other);
                QVERIFY(theirs.create(u"student"_s, { { u"forename"_s, u"Nicht jetzt"_s } }).isEmpty());
                // (refused before anything is said: no channel is needed)
                QCOMPARE(WifiSync::sync(nullptr, &theirs, m_ipad, {}, nullptr, nullptr), WifiSync::Status::Failed);
                QVERIFY(!WifiSync::serve(nullptr, &theirs, m_ipad, {}).error.isEmpty());
            }
            app.endSync();
            // A sync that has opened the data already, still under the old id
            Database late;
            QVERIFY(late.open(data(fresh)) && late.deviceId() == id);
            Store lateStore(&late);
            QVERIFY(inTheWay(false));
            if (saveFirst) {
                QVERIFY(!store.create(u"student"_s, { { u"forename"_s, u"Neu"_s } }).isEmpty());
            } else {
                app.beginSync();
                QVERIFY(syncFolder(cloud, data(fresh)));
                app.endSync();
                QVERIFY(!store.create(u"student"_s, { { u"forename"_s, u"Neu"_s } }).isEmpty());
            }
            QVERIFY(app.database()->deviceId() != id);
            QVERIFY(!late.isSettled());                    // its id is no longer that of the data
            QVERIFY(lateStore.create(u"student"_s, { { u"forename"_s, u"Nicht jetzt"_s } }).isEmpty());
            QVERIFY(lateStore.changesOf(id, 0).isEmpty());
            QVERIFY(!QSettings().value(u"device/remove"_s).toStringList().contains(id));   // the old one goes on
            QCOMPARE(QSettings().value(u"device/id"_s).toString(), app.database()->deviceId());
        }
        QVERIFY(addStudent(data(old), u"Alt"_s));
        QVERIFY(syncFolder(cloud, data(old)) && syncFolder(cloud, data(fresh)) && syncFolder(cloud, data(old)));
        for (const QTemporaryDir *d : { &old, &fresh }) {
            for (const QString &name : { u"Vorher"_s, u"Alt"_s, u"Neu"_s })
                QVERIFY2(studentsIn(data(*d), name) == 1, qPrintable(name + (d == &old ? u" on the old one"_s : u" on the new one"_s)));
            QCOMPARE(studentsIn(data(*d), u"Nicht jetzt"_s), 0);
        }
    }

    //! The mark could never be written on the old device. It was used all the same, and a system backup of
    //! that is set up on a new one: the id is not the new one's
    void aBackupMadeWithoutADeviceMarkGetsAnotherId()
    {
        FakeCloud cloud;
        QTemporaryDir old, fresh;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        const auto start = [](const QTemporaryDir &d) {
            Database::startAgainForTests();
            return AppController(d.path(), nullptr).database()->deviceId();
        };
        QVERIFY(QDir(old.path()).mkpath(u"device-mark/in the way"_s));
        QVERIFY(addStudent(data(old), u"Vorher"_s));
        const QString id = start(old);
        QVERIFY(addStudent(data(old), u"Mehr"_s) && syncFolder(cloud, data(old)));
        QVERIFY(QFile::copy(data(old), data(fresh)));
        QVERIFY(addStudent(data(old), u"Alt"_s));   // it is still open, nothing starts anew there
        QVERIFY(start(fresh) != id);
        QVERIFY(addStudent(data(fresh), u"Neu"_s));
        QVERIFY(syncFolder(cloud, data(old)) && syncFolder(cloud, data(fresh)) && syncFolder(cloud, data(old)));
        for (const QTemporaryDir *d : { &old, &fresh })
            for (const QString &name : { u"Vorher"_s, u"Mehr"_s, u"Alt"_s, u"Neu"_s })
                QVERIFY2(studentsIn(data(*d), name) == 1, qPrintable(name + (d == &old ? u" on the old one"_s : u" on the new one"_s)));
        // A new id that was never used is nobody else's: no other one for that
        QTemporaryDir empty;
        QVERIFY(QDir(empty.path()).mkpath(u"device-mark/in the way"_s));
        QVERIFY(Database().open(data(empty)));
        const QString unused = start(empty);
        QCOMPARE(start(empty), unused);
    }

    //! Written while a sync is going on, and sent by it; the app is closed before that ends. Then an older
    //! data file is put back: the number is taken, whatever was noted before the sync
    void aChangeSentDuringAnInterruptedSyncIsNeverNumberedAgain()
    {
        FakeCloud cloud;
        QTemporaryDir phone, laptop;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        QVERIFY(addStudent(data(phone), u"Vorher"_s));
        QVERIFY(AppController(phone.path(), nullptr).phase() == AppController::Ready);
        QVERIFY(syncFolder(cloud, data(phone)));
        const QString older = QDir(phone.path()).filePath(u"older.db"_s);
        QVERIFY(QFile::copy(data(phone), older));
        {
            AppController app(phone.path(), nullptr);
            app.beginSync();
            QVERIFY(addStudent(data(phone), u"Mittendrin"_s));
            QVERIFY(syncFolder(cloud, data(phone)));
        }   // no endSync()
        QVERIFY(QFile::remove(data(phone)) && QFile::rename(older, data(phone)));
        QVERIFY(AppController(phone.path(), nullptr).phase() == AppController::Ready);
        QVERIFY(addStudent(data(phone), u"Neu"_s) && syncFolder(cloud, data(phone)));
        QVERIFY(addStudent(data(laptop), u"Laptop"_s) && syncFolder(cloud, data(laptop)));
        for (const QTemporaryDir *d : { &phone, &laptop })
            for (const QString &name : { u"Vorher"_s, u"Mittendrin"_s, u"Neu"_s })
                QVERIFY2(studentsIn(data(*d), name) == 1, qPrintable(name + (d == &phone ? u" on the phone"_s : u" on the laptop"_s)));
    }

    //! An older file is put back, written and synced; it was the wrong one, and the file from before that is
    //! put back, with changes that never went out. Both have a change of the same number, and both count
    void twoFilesOfOneIdThatWentApart()
    {
        FakeCloud cloud;
        QTemporaryDir phone, laptop;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        const auto start = [&] { return AppController(phone.path(), nullptr).phase() == AppController::Ready; };
        QVERIFY(addStudent(data(phone), u"Vorher"_s) && start() && syncFolder(cloud, data(phone)));
        const QString older = QDir(phone.path()).filePath(u"older.db"_s), newer = QDir(phone.path()).filePath(u"newer.db"_s);
        QVERIFY(QFile::copy(data(phone), older));
        QVERIFY(addStudent(data(phone), u"Ohne Netz 1"_s) && addStudent(data(phone), u"Ohne Netz 2"_s));
        QVERIFY(QFile::rename(data(phone), newer) && QFile::rename(older, data(phone)));
        QVERIFY(start() && addStudent(data(phone), u"Falscher Tag"_s) && syncFolder(cloud, data(phone)));
        QVERIFY(QFile::remove(data(phone)) && QFile::rename(newer, data(phone)));
        QVERIFY(start() && addStudent(data(phone), u"Neu"_s) && syncFolder(cloud, data(phone)));
        QVERIFY(addStudent(data(laptop), u"Laptop"_s) && syncFolder(cloud, data(laptop)));
        for (const QTemporaryDir *d : { &phone, &laptop })
            for (const QString &name : { u"Vorher"_s, u"Ohne Netz 1"_s, u"Ohne Netz 2"_s, u"Falscher Tag"_s, u"Neu"_s })
                QVERIFY2(studentsIn(data(*d), name) == 1, qPrintable(name + (d == &phone ? u" on the phone"_s : u" on the laptop"_s)));
    }

    //! Nothing was ever synced: all changes go with the new id. The data are still those of the old device, and
    //! the two are not asked whether one replaces the other
    void dataFromABackupAreNoForeignData()
    {
        QTemporaryDir old, fresh;
        const auto data = [](const QTemporaryDir &d) { return QDir(d.path()).filePath(u"qupil.db"_s); };
        QVERIFY(addStudent(data(old), u"Nur hier"_s));
        QStringList there;
        QString id;
        {
            AppController app(old.path(), nullptr);
            id = app.database()->deviceId();
            there = app.syncHistory();
        }
        QVERIFY(QFile::copy(data(old), data(fresh)));
        QSettings().clear();
        AppController app(fresh.path(), nullptr);
        QVERIFY(app.database()->deviceId() != id);
        QVERIFY(there.contains(id) && app.syncHistory().contains(id));
    }

    //! The system's own settings keep what was sent, and say so (a wrong "no" would stop every sync)
    void theSystemKeepsWhatWasSent()
    {
        QSettings::setDefaultFormat(QSettings::NativeFormat);
        const auto reset = qScopeGuard([] {
            QSettings().remove(u"device"_s);
            QSettings::setDefaultFormat(QSettings::IniFormat);
        });
        const QString id = newId();
        QVERIFY(DeviceMark::noteSent(id, 7, 70) && DeviceMark::noteSent(id, 9, 90) && DeviceMark::noteSent(id, 8, 80));
        QCOMPARE(DeviceMark::sent(id).seq, 9);
        QCOMPARE(DeviceMark::sent(id).time, 90);
        QCOMPARE(DeviceMark::sent(newId()).seq, 0);
    }

    //! When it cannot be noted whose the data are, nothing is changed
    void aMarkThatIsNotNotedChangesNothing()
    {
        QTemporaryDir dir;
        const QString path = QDir(dir.path()).filePath(u"qupil.db"_s);
        QVERIFY(addStudent(path, u"Hier"_s));
        Database db;
        QVERIFY(db.open(path) && db.belongTo(u"one"_s) == Database::Belongs::Already);
        const QString id = db.deviceId();
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"CREATE TRIGGER no_mark BEFORE UPDATE ON meta WHEN NEW.key = 'device_mark' AND NEW.value = 'two' BEGIN SELECT RAISE(ABORT, 'no'); END"_s));
        QCOMPARE(db.belongTo(u"two"_s), Database::Belongs::Failed);
        QCOMPARE(db.deviceId(), id);
        QCOMPARE(db.meta(u"device_id"_s), id);
        QVERIFY(db.meta(u"device_ids_before"_s).isEmpty());
        Store store(&db);
        QVERIFY(!db.isSettled());
        QVERIFY(store.create(u"student"_s, { { u"forename"_s, u"Nicht jetzt"_s } }).isEmpty());
        QVERIFY(q.exec(u"DROP TRIGGER no_mark"_s));
        QSignalSpy settled(&db, &Database::settled);
        QVERIFY(!store.create(u"student"_s, { { u"forename"_s, u"Danach"_s } }).isEmpty());   // tried again by itself
        QCOMPARE(settled.count(), 1);
        QVERIFY(db.isSettled() && db.deviceId() != id);
        QCOMPARE(store.changesOf(db.deviceId(), 0).size(), 2);   // with what was never sent before
        QCOMPARE(db.belongTo(u"two"_s), Database::Belongs::Already);
    }

    void nextcloudReplaces()
    {
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        // This device was in the folder's list before: with the replaced data it is a new one
        const QString oldId = device.app->database()->deviceId();
        const auto listed = [&](const QString &id) { return cloud.files.contains(u"Qupil/devices/%1.bin"_s.arg(id)); };
        cloud.files.insert(u"Qupil/devices/%1.bin"_s.arg(oldId), QByteArray("old"));
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        // Said at once: an open window closes with the swap, what is typed there is not saved (OP-75)
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.replace_loading"_s);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 1);
        const QString newId = device.app->database()->deviceId();
        QVERIFY(newId != oldId);
        QVERIFY(!listed(oldId));   // the first sync after the swap took the old one out (OP-77)
        QVERIFY(listed(newId));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 0);
        QVERIFY(!device.sync->needsPassword());
        QVERIFY(!device.asks());
        QVERIFY(!device.sync->lastSync().isEmpty());   // the first sync ran after the swap
    }

    void nextcloudDisconnectedWhileReplacing()
    {
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/changes");
        device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        device.sync->disconnectNextcloud();
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
        QVERIFY(device.asks());
        QVERIFY(!device.sync->connected());
        QVERIFY(!QFileInfo::exists(device.work(u"from-folder.db"_s)));
    }

    void nextcloudReplaceGoesOnBesideWifi_data()
    {
        QTest::addColumn<QString>("what");
        QTest::newRow("Wi-Fi off") << u"off"_s;
        QTest::newRow("a device removed") << u"forget"_s;
    }

    void nextcloudReplaceGoesOnBesideWifi()
    {
        // Something decided about Wi-Fi does not take back what was decided about the Nextcloud:
        // else the password had to be typed again, for nothing (OP-80)
        QFETCH(QString, what);
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        pairedWith(9);   // nobody answers there
        QVERIFY(device.start(true));
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/changes");
        device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        if (what == u"off"_s)
            device.wifi->setEnabled(false);
        else
            device.wifi->forget(m_ipad.id);
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 0);
        QVERIFY(!device.sync->needsPassword());
    }

    void wifiReplaceGoesOnBesideTheNextcloud()
    {
        // … and the other way round: the account removed while the iPad's data load
        FakeCloud cloud;
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        OtherDevice ipad(other, m_ipad, knowsLaptop());
        signIn(cloud);
        pairedWith(ipad.port);
        QVERIFY(device.start(true));
        device.wifi->resolveJoin(m_ipad.id, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return ipad.connected(); }));
        device.sync->disconnectNextcloud();
        ipad.letGo();
        QVERIFY(waitUntil([&] { return studentsIn(device.live(), u"Woanders"_s) == 1; }));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 0);
        QVERIFY(waitUntil([&] { return !device.wifi->busy() && !device.app->syncRunning(); }, 40000));
    }

    void nextcloudDisconnectedWhileJoining()
    {
        // Disconnected before the answer: nothing was joined, so the question stays, and the
        // key of the account that is gone is not kept
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/key.json");
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        device.sync->disconnectNextcloud();
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(device.asks());
        QVERIFY(QSettings().value(u"sync/key"_s).toByteArray().isEmpty());
        QVERIFY(!device.sync->folderExists());
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
    }

    void disconnectedWhileSyncing()
    {
        // What arrived stays, but the account that is gone shows no last sync and no devices
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(!device.sync->lastSync().isEmpty());
        cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/key.json");
        device.sync->syncNow();
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        device.sync->disconnectNextcloud();
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(device.sync->lastSync().isEmpty());
        QVERIFY(device.sync->devices().isEmpty());
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
    }

    void folderCheckDoesNotEndTheSetup()
    {
        // The check three seconds after the start comes while the password is set up: busy stays
        // until the setup is done (otherwise "disconnect" and a second setup were possible)
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/changes");
        device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        QVERIFY(!waitUntil([&] { return !device.sync->busy(); }, 4500));
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 1);
    }

    void replacingNeedsAFolderThatAnswers_data()
    {
        QTest::addColumn<QString>("what");
        QTest::addColumn<QString>("says");
        QTest::newRow("empty folder") << u"empty"_s << u"sync.replace_empty"_s;
        QTest::newRow("first question fails") << u"first"_s << u"sync.replace_unreadable"_s;   // OP-72
        QTest::newRow("loading fails") << u"loading"_s << u"sync.replace_unreadable"_s;
        QTest::newRow("only changes of a newer Qupil") << u"newer"_s << u"sync.error.newer_version"_s;   // OP-75
        // Removed or renamed since it was seen: "replace" must not set up a new one and fill it
        // with the data here (review round 2)
        QTest::newRow("the folder is gone") << u"gone"_s << u"sync.replace_gone"_s;
        QTest::newRow("its key file is gone") << u"key"_s << u"sync.replace_gone"_s;
        QTest::newRow("its key file goes meanwhile") << u"key meanwhile"_s << u"sync.replace_gone"_s;
    }

    void replacingNeedsAFolderThatAnswers()
    {
        // "Replace" never becomes anything else: nothing replaced, nothing joined or uploaded,
        // the question stays and the reason is told
        QFETCH(QString, what);
        QFETCH(QString, says);
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        if (what == u"empty"_s || what == u"newer"_s) {
            for (const QString &f : cloud.files.keys())
                if (f.startsWith(u"Qupil/changes/"_s))
                    cloud.files.remove(f);
        }
        if (what == u"newer"_s) {
            WebDavFolder folder(cloud.url(), u"lehrkraft"_s, u"lehrkraft"_s, u"geheim"_s);
            FolderSync sync(nullptr, &folder);
            FolderSync::Status status;
            const QByteArray key = sync.unlock(kPassword, &status);
            Change c;
            c.origin = u"zukunft"_s;
            c.seq = 1;
            c.time = 1;
            c.entity = u"noch_unbekannt"_s;
            c.rowId = u"x"_s;
            c.fields = { { u"text"_s, u"neu"_s } };
            c.schema = Schema::Version + 1;
            const QString batch = u"zukunft/000000000001-000000000001.bin"_s;
            cloud.folders.insert(u"Qupil/changes/zukunft"_s);
            cloud.files.insert(u"Qupil/changes/"_s + batch, Crypto::seal(key, SyncFormat::encode({ c }), batch.toUtf8()));
        }
        if (what == u"gone"_s) {
            cloud.files.clear();
            for (const QString &f : QStringList(cloud.folders.begin(), cloud.folders.end()))
                if (f.startsWith(u"Qupil"_s))
                    cloud.folders.remove(f);
        } else if (what == u"key"_s) {
            cloud.files.remove(u"Qupil/key.json"_s);
        }
        QMap<QString, QByteArray> before = cloud.files;
        const auto folders = cloud.folders;
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        if (what == u"key meanwhile"_s) {
            before.remove(u"Qupil/key.json"_s);
            cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/key.json");
            device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
            QVERIFY(waitUntil([&] { return cloud.holding(); }));
            cloud.files.remove(u"Qupil/key.json"_s);
            cloud.release();
        }
        if (what == u"first"_s)
            cloud.failNext("PROPFIND /remote.php/dav/files/lehrkraft/Qupil ");
        else if (what == u"loading"_s)
            cloud.failNext("GET /remote.php/dav/files/lehrkraft/Qupil/changes");
        if (what != u"key meanwhile"_s)
            device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(cloud.folders, folders);
        QVERIFY(device.asks());
        QVERIFY(device.sync->needsPassword());
        QCOMPARE(cloud.files, before);
        QCOMPARE(messages.count(), 2);   // "loading …", then the reason
        QCOMPARE(messages.last().first().toString(), says);
    }

    void aFolderThatIsThereAgainIsAskedAbout()
    {
        // "Replace" found no folder, so the page offers to set one up. Renamed back meanwhile (or
        // set up by another device): a password for a new folder must not join the old one
        // unasked, the question comes again (fresh check of round 2)
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        const auto files = cloud.files;
        const auto folders = cloud.folders;
        cloud.files.clear();
        cloud.folders.clear();
        device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(!device.sync->folderExists());
        cloud.files = files;
        cloud.folders = folders;
        // Not known whether there is one: not joined either
        cloud.failNext("PROPFIND /remote.php/dav/files/lehrkraft/Qupil ");
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(cloud.files, files);
        QVERIFY(device.asks() && device.sync->needsPassword());
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(cloud.files, files);
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
        QVERIFY(device.sync->folderExists());
        QVERIFY(device.sync->needsPassword());
        QVERIFY(device.asks());
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.folder_there"_s);
        // Answered now: together, as chosen
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning() && studentsIn(device.live(), u"Woanders"_s) == 1; }));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
    }

    void aFolderThatAppearsWhileSettingUp_data()
    {
        QTest::addColumn<QByteArray>("before");
        QTest::addColumn<bool>("startOver");
        QTest::newRow("after it was looked for") << QByteArray("MKCOL /remote.php/dav/files/lehrkraft/Qupil ") << false;
        QTest::newRow("after its key was looked for") << QByteArray("PUT /remote.php/dav/files/lehrkraft/Qupil/key.json") << false;
        QTest::newRow("starting over, after the old one was put aside") << QByteArray("MKCOL /remote.php/dav/files/lehrkraft/Qupil ") << true;
        QTest::newRow("starting over, another device was faster") << QByteArray("PUT /remote.php/dav/files/lehrkraft/Qupil/key.json") << true;
    }

    void aFolderThatAppearsWhileSettingUp()
    {
        // While a new folder is set up here, another one takes its place (renamed back, another
        // device): not joined unasked, its key file not overwritten – else its data could not be
        // read any more – and nothing uploaded (review round 3)
        QFETCH(QByteArray, before);
        QFETCH(bool, startOver);
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        const auto files = cloud.files;
        const auto folders = cloud.folders;
        if (!startOver) {
            cloud.files.clear();
            cloud.folders.clear();
            device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
            QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
            QVERIFY(!device.sync->folderExists());
        }
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        cloud.holdNext(before);
        device.sync->setPassword(kPassword, startOver ? SyncController::StartOver : SyncController::Merge);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        cloud.files.insert(files);
        cloud.folders.unite(folders);
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QMap<QString, QByteArray> there;
        for (auto it = cloud.files.cbegin(); it != cloud.files.cend(); ++it)
            if (it.key().startsWith(u"Qupil/"_s))
                there.insert(it.key(), it.value());
        QCOMPARE(there, files);
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
        QVERIFY(device.sync->folderExists());
        QVERIFY(device.sync->needsPassword());
        QVERIFY(device.asks());
        QCOMPARE(messages.count(), 1);
        // Starting over: also where the old one is now
        QCOMPARE(messages.first().first().toString(), startOver ? u"sync.folder_put_aside sync.folder_there"_s : u"sync.folder_there"_s);
    }

    void theAnswerToTheKeyFileGetsLost()
    {
        // The key file was written, the server's answer did not arrive: it is this device's own,
        // so the folder is set up – not "there is one already" at the next try
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QSettings().setValue(u"sync/folderExists"_s, false);
        QVERIFY(device.start());
        cloud.loseAnswer("Qupil/key.json");
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(!device.sync->needsPassword());
        QVERIFY(waitUntil([&] { return cloud.files.size() > 1; }));   // and the data go up
    }

    void anotherFolderIsNotTheSameData()
    {
        // The folder shared until now is gone and another one there: what was known about the old
        // one says nothing about it, also when it cannot be looked at just now
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.folders.insert(u"Qupil/changes/"_s + device.app->database()->deviceId());
        QVERIFY(device.app->database()->setMeta(u"ask_before_joining"_s, QString()));
        QVERIFY(waitUntil([&] { return device.sync->sharesData() && !device.sync->busy(); }));   // the look after the start
        cloud.files.clear();
        cloud.folders.clear();
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(!device.sync->folderExists());
        QVERIFY(!device.sync->sharesData());
    }

    void sameDataThatAreNoLongerThere_data()
    {
        QTest::addColumn<bool>("stillThere");
        QTest::newRow("another device started over") << false;
        QTest::newRow("still the same data") << true;
    }

    void sameDataThatAreNoLongerThere()
    {
        // The folder had this device's data, so the page asks only for the password. Another
        // device starts over with data of its own; its password must not mix the two unasked. The
        // same data are joined without a question as before (fresh check of round 3)
        QFETCH(bool, stillThere);
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        const QString mine = u"Qupil/changes/"_s + device.app->database()->deviceId();
        cloud.folders.insert(mine);
        QVERIFY(device.app->database()->setMeta(u"ask_before_joining"_s, QString()));
        QVERIFY(waitUntil([&] { return device.sync->sharesData() && !device.sync->busy(); }));   // the look after the start
        if (!stillThere)
            cloud.folders.remove(mine);
        const auto files = cloud.files;
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        if (stillThere) {
            QVERIFY(waitUntil([&] { return studentsIn(device.live(), u"Woanders"_s) == 1; }));
            // Removed on the server later on: what was known goes with it (review round 4)
            QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning() && !device.sync->needsPassword(); }));
            QVERIFY(device.sync->sharesData());
            cloud.files.clear();
            cloud.folders.clear();
            device.sync->syncNow();
            QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning() && device.sync->needsPassword(); }));
            QVERIFY(!device.sync->folderExists());
            QVERIFY(!device.sync->sharesData());
            return;
        }
        QCOMPARE(cloud.files, files);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
        QVERIFY(device.sync->needsPassword());
        QVERIFY(device.sync->folderExists());
        QVERIFY(!device.sync->sharesData());   // so the page asks now
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.folder_other"_s);
        // Answered: together
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && studentsIn(device.live(), u"Woanders"_s) == 1; }));
    }

    void aFolderWithoutItsKeyFile_data()
    {
        QTest::addColumn<bool>("startOver");
        QTest::addColumn<bool>("there");
        QTest::addColumn<QByteArray>("keyFile");
        QTest::addColumn<bool>("fails");
        QTest::newRow("a password for a new folder") << false << false << QByteArray() << false;
        QTest::newRow("starting over") << true << false << QByteArray() << false;
        // An empty key file opens for no password either (fresh check of round 4)
        QTest::newRow("the key file is empty") << false << true << QByteArray() << false;
        // … nor one that lost a part: no password is ever right (OP-85)
        QTest::newRow("the key file is incomplete") << false << true << QByteArray("{\"v\":1}") << false;
        QTest::newRow("no salt in the key file") << false << true << QByteArray("{\"v\":1,\"check\":\"QUJD\"}") << false;
        // … also when the parts are there but far too short (review round 1 of phase 4)
        QTest::newRow("the parts of the key file are too short") << false << true << QByteArray("{\"v\":1,\"salt\":\"YQ==\",\"check\":\"YQ==\"}") << false;
        // "Start over" says too where the old folder is (OP-86)
        QTest::newRow("starting over, the key file is empty") << true << true << QByteArray() << false;
        QTest::newRow("starting over, the first try fails") << true << true << QByteArray() << true;
        // Put aside, but the new one could not be set up: the user still learns where it is
        QTest::newRow("the first try fails") << false << false << QByteArray() << true;
    }

    void aFolderWithoutItsKeyFile()
    {
        // Only key.json was deleted on the server: "replace" finds no folder, and the page offers
        // to set up a new one. What is still in the old one was encrypted with another key: it is
        // kept as it is under a new name, never mixed with the new data (review round 4)
        QFETCH(bool, startOver);
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        QFETCH(bool, there);
        QFETCH(QByteArray, keyFile);
        QFETCH(bool, fails);
        cloud.files.remove(u"Qupil/key.json"_s);
        const auto data = cloud.files;
        QVERIFY(!data.isEmpty());
        if (there)
            cloud.files.insert(u"Qupil/key.json"_s, keyFile);
        const auto old = cloud.files;
        if (!startOver) {
            device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
            QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
            QVERIFY(!device.sync->folderExists());
        }
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        if (fails) {
            cloud.failNext("PUT /remote.php/dav/files/lehrkraft/Qupil/key.json");
            device.sync->setPassword(u"Neu 7/8"_s, startOver ? SyncController::StartOver : SyncController::Merge);
            QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
            QVERIFY(device.sync->needsPassword());
            QCOMPARE(messages.count(), 1);
            QVERIFY(messages.first().first().toString().contains(startOver ? u"sync.folder_put_aside"_s : u"sync.folder_kept"_s));
        }
        device.sync->setPassword(u"Neu 7/8"_s, startOver ? SyncController::StartOver : SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(waitUntil([&] { return !device.sync->needsPassword() && !device.sync->busy() && !device.app->syncRunning(); }));
        QMap<QString, QByteArray> kept;
        for (auto it = cloud.files.cbegin(); it != cloud.files.cend(); ++it)
            if (it.key().startsWith(u"Qupil-"_s))
                kept.insert(u"Qupil/"_s + it.key().section(u'/', 1), it.value());
        QCOMPARE(kept, old);
        QVERIFY(cloud.files.contains(u"Qupil/key.json"_s));
        for (auto it = data.cbegin(); it != data.cend(); ++it)
            QVERIFY2(!cloud.files.contains(it.key()), qPrintable(it.key()));
        QCOMPARE(device.sync->error(), QString());
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
        QCOMPARE(messages.count(), 1);   // once, also when it took two tries
        // "Without a usable key file" only where Qupil found it so by itself
        QVERIFY(messages.first().first().toString().startsWith(startOver && there ? u"sync.folder_put_aside"_s : u"sync.folder_kept"_s));
    }

    void startingOverSaysWhereTheOldFolderIs()
    {
        // The usual case: the folder is fine, the password forgotten (fresh check of phase 4)
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        device.sync->setPassword(u"Neu 7/8"_s, SyncController::StartOver);
        QVERIFY(waitUntil([&] { return !device.sync->needsPassword() && !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.folder_put_aside"_s);
    }

    void aNewerKeyFileIsNotBroken()
    {
        // A key file of a format to come may hold other fields: this Qupil cannot open it, but it
        // never puts the folder aside for that (OP-85)
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.files.insert(u"Qupil/key.json"_s, "{\"v\":2,\"key\":\"other\"}");
        const auto old = cloud.files;
        device.sync->setPassword(u"Neu 7/8"_s, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(cloud.files, old);
        QVERIFY(device.sync->folderExists());
        QVERIFY(device.sync->needsPassword());
    }

    void anAnswerThatBreaksOffIsNoEmptyFile()
    {
        // The folder is as it should be, this device just does not know of it; the answer with its
        // key file breaks off. That is no empty key file: the folder stays where it is
        // (fresh check of round 4)
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QSettings().setValue(u"sync/folderExists"_s, false);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        const auto files = cloud.files;
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        cloud.cutNext("Qupil/key.json");
        device.sync->setPassword(u"Neu 7/8"_s, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(cloud.files, files);
        QVERIFY(device.sync->needsPassword());
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.failed"_s);
    }

    void aWaitingDeviceSeesTheFolderToo()
    {
        // A device that waits for the first data and saw no folder: "choose a password". One is
        // there after all, with another password: the page has to ask for that one, or every new
        // password is "wrong" for ever (review round 3)
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QSettings().setValue(u"sync/folderExists"_s, false);
        QVERIFY(device.start());
        QVERIFY(device.app->database()->setMeta(u"awaiting_sync"_s, u"1"_s));
        QVERIFY(waitUntil([&] { return !device.sync->busy(); }));
        QVERIFY(!device.sync->folderExists());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        const auto files = cloud.files;
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        device.sync->setPassword(u"ein ganz neues"_s, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(device.sync->folderExists());
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.folder_there"_s);
        QCOMPARE(cloud.files, files);
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning() && studentsIn(device.live(), u"Woanders"_s) == 1; }));
    }

    void togetherNeedsTheFolderItWasAskedAbout()
    {
        // "Together with the data of the Nextcloud", and the folder is gone meanwhile: no new one
        // with a password typed only once, the user is told
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(fillFolder(cloud, device.temp.path()));
        QVERIFY(device.start());
        QVERIFY(waitUntil([&] { return device.sync->folderExists() && !device.sync->busy(); }));
        cloud.files.clear();
        cloud.folders.clear();
        QSignalSpy messages(device.sync.get(), &SyncController::message);
        device.sync->setPassword(kPassword, SyncController::Merge);
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QVERIFY(cloud.files.isEmpty() && cloud.folders.isEmpty());
        QVERIFY(!device.sync->folderExists());
        QVERIFY(device.sync->needsPassword());
        QVERIFY(device.asks());
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"sync.replace_gone"_s);
    }

    void aFailedTakeOverLeavesTheLoadingAlone()
    {
        // OP-76: a take-over that fails meanwhile tidies up its own files only
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/changes");
        device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        QSignalSpy failed(device.app.get(), &AppController::takeOverFailed);
        device.app->takeOver(QUrl::fromLocalFile(device.work(u"gibt-es-nicht.db"_s)));
        QVERIFY(waitUntil([&] { return failed.count() == 1; }));
        QVERIFY(QFileInfo::exists(device.work(u"from-folder.db"_s)));
        cloud.release();
        QVERIFY(waitUntil([&] { return !device.sync->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 1);
        QCOMPARE(failed.count(), 1);
    }

    void folderCheckedAgainForReplacedData()
    {
        // OP-65: whether the folder shares the data is asked anew when the data are others
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        QVERIFY(waitUntil([&] { return device.sync->checking(); }));   // three seconds after the start
        QVERIFY(waitUntil([&] { return !device.sync->busy(); }));
        const int before = cloud.requests;
        emit device.app->dataReplaced();
        QVERIFY(waitUntil([&] { return cloud.requests > before && !device.sync->busy(); }, 3000));
    }

    void aFailedCheckKeepsTheReasonOfThePause()
    {
        // A backup restored without a network: why the sync pauses matters more than that the
        // folder could not be asked just now
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QSettings().setValue(u"sync/key"_s, QByteArray(Crypto::KeySize, 'k').toBase64());
        QVERIFY(device.start());
        cloud.failNext("PROPFIND");
        const int before = cloud.requests;
        QSignalSpy asked(device.sync.get(), &SyncController::folderExistsChanged);
        emit device.app->dataReplaced();
        QVERIFY(waitUntil([&] { return cloud.requests > before && !device.sync->busy(); }, 3000));
        QCOMPARE(device.sync->error(), u"sync.paused_after_replace"_s);
        // Whether the folder has the same data is about other data now: an open page asks at once
        QCOMPARE(asked.count(), 1);
        // The same when no thread starts for the question
        hangWorkerStartForTests() = true;
        emit device.app->dataReplaced();
        hangWorkerStartForTests() = false;
        QVERIFY(!device.sync->busy());
        QCOMPARE(device.sync->error(), u"sync.paused_after_replace"_s);
    }

    void folderCheckedAgainAfterAShortTestMode()
    {
        // Test mode on and off again while the folder is being asked: that answer is dropped, so
        // the folder is asked once more
        FakeCloud cloud;
        Device device;
        signIn(cloud);
        QSettings().setValue(u"sync/folderExists"_s, false);   // not known yet
        QVERIFY(device.start());
        QVERIFY(fillFolder(cloud, device.temp.path()));
        cloud.holdNext("PROPFIND");
        QVERIFY(waitUntil([&] { return cloud.holding(); }));   // the check after the start
        QSignalSpy closing(device.app.get(), &AppController::dataClosing);
        QVERIFY(device.app->setTestMode(true));
        QVERIFY(waitUntil([&] { return closing.count() > 0 && !device.app->busy(); }, 40000));
        QVERIFY(device.app->setTestMode(false));
        QVERIFY(!device.app->testMode());
        QVERIFY(!device.sync->folderExists());
        cloud.release();
        QVERIFY(waitUntil([&] { return device.sync->folderExists(); }, 5000));
    }

    void lateAnswerOfASignInAfterAReset()
    {
        // Signed in in the browser, then Qupil was reset before the server told the user id:
        // the late answer must not bring the account back
        FakeCloud cloud;
        Device device;
        QVERIFY(device.start());
        QDesktopServices::setUrlHandler(u"http"_s, this, "ignoreUrl");
        cloud.holdNext("/ocs/v1.php/cloud/user");
        device.sync->connectNextcloud(cloud.url().toString());
        const bool held = waitUntil([&] { return cloud.holding(); });
        QDesktopServices::unsetUrlHandler(u"http"_s);
        QVERIFY(held);
        emit device.app->deviceReset();
        cloud.release();
        QVERIFY(!waitUntil([&] { return device.sync->connected(); }, 1500));
        QVERIFY(QSettings().value(u"sync/appPassword"_s).toString().isEmpty());
    }

    void wifiReplaces()
    {
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        OtherDevice ipad(other, m_ipad, knowsLaptop());
        pairedWith(ipad.port);
        QVERIFY(device.start(true));
        device.wifi->resolveJoin(m_ipad.id, SyncController::ReplaceLocal);
        ipad.letGo();
        QVERIFY(waitUntil([&] { return studentsIn(device.live(), u"Woanders"_s) == 1; }));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 0);
        QVERIFY(!device.asks());
        QVERIFY(!paused(*device.wifi));
        QVERIFY(waitUntil([&] { return !device.wifi->busy(); }, 40000));
    }

    void wifiReplaceKeepsAThirdDeviceWaiting()
    {
        // Laptop and phone share the data that go; the laptop takes the iPad's. The phone still
        // has the old ones: it must not bring them back by itself, it is asked about (OP-79)
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        const QString old = QDir(device.temp.path()).filePath(u"phone/old.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        QVERIFY(addStudent(old, u"Hier"_s));
        OtherDevice ipad(other, m_ipad, knowsLaptop());
        OtherDevice phone(old, m_phone, knowsLaptop());
        pairedWith(ipad.port, phone.port);
        QVERIFY(device.start(true));
        device.wifi->resolveJoin(m_ipad.id, SyncController::ReplaceLocal);
        ipad.letGo();
        phone.letGo();
        QVERIFY(waitUntil([&] { return studentsIn(device.live(), u"Woanders"_s) == 1; }));
        QVERIFY(waitUntil([&] { return !device.wifi->busy() && !device.app->syncRunning(); }, 40000));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 0);
        QVERIFY(!phone.connected());
        QVERIFY(!paused(*device.wifi));
        QVERIFY(device.wifi->peers().at(1).toMap().value(u"paused"_s).toBool());
        QVERIFY(!device.asks());   // answered for the iPad; the phone's row asks for itself
    }

    void wifiMergeCountsForItsDevice()
    {
        // The answer is about the iPad. The phone waits for its own: it may still have what a
        // replace put away here, and would bring it back unasked (OP-79, fresh check of round 1)
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        OtherDevice ipad(other, m_ipad, knowsLaptop());
        const QString old = QDir(device.temp.path()).filePath(u"phone/old.db"_s);
        QVERIFY(addStudent(old, u"Früher"_s));
        OtherDevice phone(old, m_phone, knowsLaptop());
        pairedWith(ipad.port, phone.port, true);
        QVERIFY(device.start(true));
        device.wifi->resolveJoin(m_ipad.id, SyncController::Merge);
        ipad.letGo();
        phone.letGo();
        QVERIFY(waitUntil([&] { return !device.wifi->busy() && !device.app->syncRunning(); }, 40000));
        QVERIFY(!paused(*device.wifi));
        QVERIFY(device.wifi->peers().at(1).toMap().value(u"paused"_s).toBool());
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Früher"_s), 0);
    }

    void aWaitingDeviceCanBeDecided()
    {
        // Waiting, and at the last try it needed an update: the question can still be answered,
        // or the device could never sync again. Not known there any more: only pairing helps
        const auto decidable = [&](const QString &problem) {
            pairedWith(9);
            QSettings s;
            QJsonArray peers = QJsonDocument::fromJson(s.value(u"wifi/peers"_s).toByteArray()).array();
            QJsonObject o = peers.first().toObject();
            o.insert(u"problem"_s, problem);
            peers.replace(0, o);
            s.setValue(u"wifi/peers"_s, QJsonDocument(peers).toJson());
            Device device;
            return device.start(true) && device.wifi->peers().first().toMap().value(u"decidable"_s).toBool();
        };
        QVERIFY(decidable(QString()));
        QVERIFY(decidable(u"version"_s));
        QVERIFY(!decidable(u"unknown"_s));
    }

    void theLatestDecisionCounts_data()
    {
        QTest::addColumn<bool>("wifiFirst");
        QTest::newRow("Wi-Fi replaces, then the Nextcloud is to") << true;
        QTest::newRow("the Nextcloud replaces, then together over Wi-Fi") << false;
    }

    void theLatestDecisionCounts()
    {
        // Two decisions about the same data: the one before does not swap any more, whichever
        // way of syncing it was about (fresh check of round 1)
        QFETCH(bool, wifiFirst);
        FakeCloud cloud;
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        OtherDevice ipad(other, m_ipad, knowsLaptop());
        signIn(cloud);
        pairedWith(wifiFirst ? ipad.port : quint16(9));
        QVERIFY(device.start(true));
        QVERIFY(fillFolder(cloud, device.temp.path()));
        if (wifiFirst) {
            device.wifi->resolveJoin(m_ipad.id, SyncController::ReplaceLocal);
            QVERIFY(waitUntil([&] { return ipad.connected(); }));
            device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
            QVERIFY(waitUntil([&] { return !device.sync->busy(); }));
            ipad.letGo();
        } else {
            cloud.holdNext("GET /remote.php/dav/files/lehrkraft/Qupil/changes");
            device.sync->setPassword(kPassword, SyncController::ReplaceLocal);
            QVERIFY(waitUntil([&] { return cloud.holding(); }));
            device.wifi->resolveJoin(m_ipad.id, SyncController::Merge);
            // Its try is over (nobody there): only the decision keeps the swap away
            QVERIFY(waitUntil([&] { return !device.wifi->peers().first().toMap().value(u"syncing"_s).toBool(); }, 40000));
            cloud.release();
        }
        QVERIFY(waitUntil([&] { return !device.wifi->busy() && !device.sync->busy() && !device.app->syncRunning(); }, 40000));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
    }

    void wifiReplaceThatFails_data()
    {
        QTest::addColumn<QString>("what");
        QTest::addColumn<QString>("says");
        QTest::addColumn<QString>("problem");
        QTest::newRow("paused there") << u"paused"_s << u"wifi.error.refused"_s << QString();
        QTest::newRow("not known there") << u"unknown"_s << u"wifi.problem.unknown"_s << u"unknown"_s;
        QTest::newRow("breaks off") << u"cut"_s << u"wifi.replace_failed"_s << QString();
        QTest::newRow("no data there") << u"empty"_s << u"wifi.replace_empty"_s << QString();
    }

    void wifiReplaceThatFails()
    {
        // OP-79: the reason is told, the data here and there stay, the question stays
        QFETCH(QString, what);
        QFETCH(QString, says);
        QFETCH(QString, problem);
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        if (what == u"empty"_s) {
            QDir().mkpath(QFileInfo(other).path());
            Database db;
            QVERIFY(db.open(other));
        } else {
            QVERIFY(addStudent(other, u"Woanders"_s));
        }
        WifiSync::ServerState state = knowsLaptop();
        if (what == u"paused"_s)
            state.paused << m_laptop.id;
        else if (what == u"unknown"_s)
            state.peers.clear();
        pairedWith(1);
        QVERIFY(device.start(true));
        QVERIFY(addStudent(device.work(u"from-peer.db"_s), u"Rest"_s));   // of an earlier attempt
        const auto ipad = std::make_unique<OtherDevice>(other, m_ipad, state, what == u"cut"_s ? 2 : 1000000);
        device.wifi.reset();
        pairedWith(ipad->port);
        device.wifi = std::make_unique<WifiController>(device.app.get(), device.sync.get(), nullptr);
        QSignalSpy messages(device.wifi.get(), &WifiController::message);
        ipad->letGo();
        device.wifi->resolveJoin(m_ipad.id, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return !device.wifi->busy() && !device.app->syncRunning(); }, 40000));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(other, u"Hier"_s), 0);
        QVERIFY(device.asks());
        QVERIFY(paused(*device.wifi));
        QVERIFY(!QFileInfo::exists(device.work(u"from-peer.db"_s)));
        QCOMPARE(messages.count(), 2);   // "loading …", then the reason
        QCOMPARE(messages.first().first().toString(), u"sync.replace_loading"_s);
        QCOMPARE(messages.last().first().toString(), says);
        QCOMPARE(device.wifi->peers().first().toMap().value(u"problem"_s).toString(), problem);
    }

    void wifiDecidedOtherwiseWhileReplacing_data()
    {
        QTest::addColumn<QString>("what");
        QTest::newRow("forgotten") << u"forget"_s;
        QTest::newRow("merge chosen") << u"merge"_s;
        QTest::newRow("Wi-Fi off") << u"off"_s;
        QTest::newRow("paired again") << u"pair"_s;
    }

    void wifiDecidedOtherwiseWhileReplacing()
    {
        QFETCH(QString, what);
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        OtherDevice ipad(other, m_ipad, knowsLaptop());
        WifiSync::ServerState pairing = knowsLaptop();
        pairing.pairingCode = u"482913"_s;
        OtherDevice ipadPairing(other, m_ipad, pairing);
        pairedWith(ipad.port);
        QVERIFY(device.start(true));
        device.wifi->resolveJoin(m_ipad.id, SyncController::ReplaceLocal);
        QVERIFY(waitUntil([&] { return ipad.connected(); }));

        if (what == u"forget"_s) {
            device.wifi->forget(m_ipad.id);
        } else if (what == u"merge"_s) {
            device.wifi->resolveJoin(m_ipad.id, SyncController::Merge);
        } else if (what == u"off"_s) {
            device.wifi->setEnabled(false);
        } else {
            QSignalSpy asked(device.wifi.get(), &WifiController::joinChoiceNeeded);
            ipadPairing.letGo();
            device.wifi->pairWithAddress(u"127.0.0.1:%1"_s.arg(ipadPairing.port), u"482913"_s);
            QVERIFY(waitUntil([&] { return asked.count() == 1; }));
        }
        ipad.letGo();
        QVERIFY(waitUntil([&] { return !device.wifi->busy() && !device.app->syncRunning(); }));
        QCOMPARE(studentsIn(device.live(), u"Hier"_s), 1);
        QCOMPARE(studentsIn(device.live(), u"Woanders"_s), 0);
        QVERIFY(device.asks());   // still to be decided
        QVERIFY(!QFileInfo::exists(device.work(u"from-peer.db"_s)));
        if (what != u"forget"_s)
            QVERIFY(paused(*device.wifi));
    }

    void pairingWhileOtherDataOpens()
    {
        // OP-68: the data changed while the devices were pairing: no device is entered, and the
        // message says that the pairing does not count and must be done again
        Device device;
        const QString other = QDir(device.temp.path()).filePath(u"ipad/other.db"_s);
        QVERIFY(addStudent(other, u"Woanders"_s));
        WifiSync::ServerState pairing;
        pairing.hasData = true;
        pairing.pairingCode = u"482913"_s;
        OtherDevice ipad(other, m_ipad, pairing);
        QVERIFY(device.start(true));
        QSignalSpy messages(device.wifi.get(), &WifiController::message);
        device.wifi->pairWithAddress(u"127.0.0.1:%1"_s.arg(ipad.port), u"482913"_s);
        QVERIFY(waitUntil([&] { return ipad.connected(); }));
        // The first time the sample data are made first, the real data stay open until then
        QSignalSpy closing(device.app.get(), &AppController::dataClosing);
        QVERIFY(device.app->setTestMode(true));
        QVERIFY(waitUntil([&] { return closing.count() > 0 && !device.app->busy(); }, 40000));
        ipad.letGo();
        QVERIFY(waitUntil([&] { return messages.count() > 0; }));
        QCOMPARE(messages.count(), 1);
        QCOMPARE(messages.first().first().toString(), u"wifi.error.pair_dropped"_s);
        QVERIFY(device.wifi->peers().isEmpty());
        QVERIFY(!device.wifi->busy());
    }

    void theStudentsFolderWithTheTaskModel()
    {
        // The practice book in the Nextcloud: both files, the answers of the student's app taken
        // in once, and a card whose state cannot be told leaves the files alone (OP-10)
        FakeCloud cloud;
        signIn(cloud);
        Clock::pretend(QDate(2026, 11, 20), QTime(12, 0));
        const auto now = qScopeGuard([] { Clock::pretend({}); });
        Device device;
        QVERIFY(device.start());
        Database db;
        QString error;
        QVERIFY2(DatabaseTestAccess::openTestMode(db, QDir(device.temp.path()).filePath(u"model.db"_s), &error), qPrintable(error));
        Store store(&db);
        DataService data(&store, nullptr);
        Practice practice(&data);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        const QString lesson = store.create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"15:30"_s } });
        const QString card = practice.ensureCard(store.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student },
                                                                                 { u"start_date"_s, u"2026-09-01"_s } }));
        const QString task = practice.addTask(card, student, u"Bourrée"_s);
        const QString second = practice.addTask(card, student, u"Gigue"_s);
        const auto hold = [&](const QString &day) {
            return practice.closeLesson(practice.addLesson(card, day), QDateTime(QDate::fromString(day, Qt::ISODate), QTime(16, 0))).value(0);
        };
        const QString first = hold(u"2026-11-10"_s);
        const QString round = hold(u"2026-11-17"_s);
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QString folder = u"Qupil Übeheft/abc"_s;
        cloud.folders.insert(folder);
        QVERIFY(!store.create(u"coupling"_s, { { u"student_id"_s, student }, { u"server"_s, cloud.url().toString() }, { u"token"_s, u"tok"_s },
                                               { u"password"_s, u"pw"_s }, { u"folder"_s, folder }, { u"created"_s, u"2026-11-01"_s },
                                               { u"key"_s, QString::fromLatin1(key.toBase64()) } }).isEmpty());
        const auto put = [&](qint64 at, int practised) {
            const QJsonObject answer { { u"task"_s, task }, { u"round"_s, round }, { u"practised"_s, practised }, { u"works"_s, 2 }, { u"at"_s, double(at) } };
            cloud.files.insert(folder + u'/' + Booklet::feedbackFileName(u"phone"_s, at),
                               Booklet::seal(key, Booklet::Purpose::Feedback, { { u"answers"_s, QJsonArray { answer } } }));
        };
        const auto book = [&](const QString &name) {
            return Booklet::open(key, Booklet::Purpose::Booklet, cloud.files.value(folder + u'/' + name)).value_or(QJsonObject());
        };
        const qint64 at = QDateTime(QDate(2026, 11, 18), QTime(18, 0)).toMSecsSinceEpoch();
        put(at, 1);
        put(at + 1000, 3);

        BookletService service(device.app.get(), &data, device.sync.get(), nullptr);
        QSignalSpy arrived(&service, &BookletService::answersArrived);
        const auto look = [&] {
            service.publishAll();
            return waitUntil([&] { return !service.busy(); });
        };
        QVERIFY(service.available());
        QVERIFY(look());
        QCOMPARE(book(u"heft2.qupil"_s).value(u"format"_s).toInt(), 2);
        QCOMPARE(book(u"heft.qupil"_s).value(u"format"_s).toInt(), 1);
        QCOMPARE(arrived.count(), 1);
        QCOMPARE(practice.feedback(task, student).value(0).toMap().value(u"practised"_s).toInt(), 3);
        QCOMPARE(cloud.files.size(), 3);   // the older answer file is gone
        QVERIFY(look());
        QCOMPARE(arrived.count(), 1);   // nothing new
        QCOMPARE(book(u"heft2.qupil"_s).value(u"answers"_s).toArray().size(), 1);

        // What came in is in the student's book soon, also when it is no news for the teacher: an old
        // app's "nothing chosen" with its clock ahead beside "not at all". Without being asked again,
        // else what the student taps meanwhile is older than it (review round 5)
        cloud.files.insert(folder + u'/' + Booklet::feedbackFileName(u"phone"_s, at + 1100), Booklet::seal(key, Booklet::Purpose::Feedback,
            { { u"answers"_s, QJsonArray { QJsonObject { { u"task"_s, second }, { u"round"_s, round }, { u"practised"_s, 4 }, { u"at"_s, double(at) } } } } }));
        QVERIFY(look());
        QVERIFY(waitUntil([&] { return book(u"heft2.qupil"_s).value(u"answers"_s).toArray().size() == 2 && !service.busy(); }));
        const double ahead = double(at) + 5.0 * 24 * 3600 * 1000;
        const QString old = folder + u'/' + Booklet::feedbackFileName(u"tablet"_s, qint64(ahead));
        cloud.files.insert(old, Booklet::seal(key, Booklet::Purpose::Feedback,
            { { u"feedback"_s, QJsonObject { { Booklet::oldAppName(second, round), QJsonObject { { u"practiced"_s, 0 }, { u"at"_s, ahead } } } } } }));
        const int news = arrived.count();
        QVERIFY(look());
        QCOMPARE(arrived.count(), news);
        const auto seen = [&] {
            for (const QJsonValue &v : book(u"heft2.qupil"_s).value(u"answers"_s).toArray())
                if (v.toObject().value(u"task"_s).toString() == second)
                    return v.toObject().value(u"seen"_s).toObject().value(u"practised"_s).toDouble();
            return 0.0;
        };
        QVERIFY(waitUntil([&] { return seen() == ahead; }));
        QVERIFY(waitUntil([&] { return !service.busy(); }));
        // … and then it is quiet: nothing came in, nothing is written again
        const QByteArray written = cloud.files.value(folder + u"/heft2.qupil"_s);
        QTest::qWait(3500);
        QCOMPARE(cloud.files.value(folder + u"/heft2.qupil"_s), written);
        cloud.files.remove(old);
        arrived.removeLast();

        // The newest file is damaged: the answer before it counts and stays there (S5, review round 2)
        put(at + 1500, 1);
        const QString good = folder + u'/' + Booklet::feedbackFileName(u"phone"_s, at + 1500);
        const QString damaged = folder + u'/' + Booklet::feedbackFileName(u"phone"_s, at + 1700);
        cloud.files.insert(damaged, cloud.files.value(good).chopped(3));
        QVERIFY(look());
        QVERIFY(cloud.files.contains(good) && cloud.files.contains(damaged));
        QCOMPARE(cloud.files.size(), 4);
        QCOMPARE(practice.feedback(task, student).value(0).toMap().value(u"practised"_s).toInt(), 1);
        QCOMPARE(arrived.count(), 2);

        // The answer cannot be stored here: no file goes, the next look tries again (S5)
        cloud.files.remove(damaged);
        put(at + 1800, 4);
        QSqlQuery full(db.connection());
        QVERIFY(full.exec(u"CREATE TRIGGER full BEFORE INSERT ON task_feedback BEGIN SELECT RAISE(ABORT, 'full'); END"_s));
        QVERIFY(look());
        QVERIFY(cloud.files.contains(good));
        QCOMPARE(arrived.count(), 2);
        QVERIFY(full.exec(u"DROP TRIGGER full"_s));
        QVERIFY(look());
        QVERIFY(!cloud.files.contains(good));
        QCOMPARE(arrived.count(), 3);

        // Closings in a circle: nothing written, the student's next answer still comes in
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(u"UPDATE lesson_close SET predecessor = '%1' WHERE id = '%2'"_s.arg(round, first)));
        const QByteArray two = cloud.files.value(folder + u"/heft2.qupil"_s);
        const QByteArray one = cloud.files.value(folder + u"/heft.qupil"_s);
        put(at + 2000, 2);
        QVERIFY(look());
        QCOMPARE(cloud.files.value(folder + u"/heft2.qupil"_s), two);
        QCOMPARE(cloud.files.value(folder + u"/heft.qupil"_s), one);
        QCOMPARE(cloud.files.size(), 3);   // a good file again: the damaged one is gone too
        QCOMPARE(arrived.count(), 4);
    }

    void twoCouplingsOfOneStudent()
    {
        // Coupled on two devices of the teacher before they knew of each other: two folders, both
        // kept. Each has its own devices, and a look at them ends – what comes in is written once
        // more, then it is quiet (review round 6)
        FakeCloud cloud;
        signIn(cloud);
        Device device;
        QVERIFY(device.start());
        Database db;
        QVERIFY(db.open(QDir(device.temp.path()).filePath(u"two.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        const QString lesson = store.create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"15:30"_s } });
        const QString membership = store.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student }, { u"start_date"_s, u"2026-09-01"_s } });
        QVERIFY(data.saveTasks(membership, u"2026-11-17"_s, { QVariantMap { { u"title"_s, u"Tonleiter"_s } } }, false));
        const QString task = data.tasksOn(membership, u"2026-11-17"_s).value(0).toMap().value(u"id"_s).toString();
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QString used = u"Qupil Übeheft/abc"_s, other = u"Qupil Übeheft/def"_s;
        for (const auto &[folder, day] : { std::pair(used, u"2026-11-01"_s), std::pair(other, u"2026-11-02"_s) }) {
            cloud.folders.insert(folder);
            QVERIFY(!store.create(u"coupling"_s, { { u"student_id"_s, student }, { u"server"_s, cloud.url().toString() }, { u"token"_s, folder.right(3) },
                                                   { u"password"_s, u"pw"_s }, { u"folder"_s, folder }, { u"created"_s, day },
                                                   { u"key"_s, QString::fromLatin1(key.toBase64()) } }).isEmpty());
        }
        const qint64 start = Clock::now().addDays(-1).toMSecsSinceEpoch();
        // The newer one takes no uploads, and has a question the teacher has read there
        const QJsonObject question { { u"id"_s, u"q1"_s }, { u"text"_s, u"Welcher Fingersatz?"_s }, { u"at"_s, double(start) } };
        QJsonObject readOne = question;
        readOne.insert(u"read"_s, true);
        const QVariantList both = data.couplings();
        QCOMPARE(both.size(), 2);
        QVERIFY(store.update(u"coupling"_s, both.at(1).toMap().value(u"id"_s).toString(),
                             { { u"receives"_s, 0 }, { u"questions"_s, QString::fromUtf8(QJsonDocument(QJsonArray { readOne }).toJson(QJsonDocument::Compact)) } }));
        const auto put = [&](const QString &folder, const QString &name, qint64 ms, int works, bool left = false) {
            QJsonObject content { { u"since"_s, double(start) } };
            if (folder == used)
                content.insert(u"questions"_s, QJsonArray { question });
            if (works > 0)
                content.insert(u"feedback"_s, QJsonObject { { task, QJsonObject { { u"works"_s, works }, { u"at"_s, double(start + ms) } } } });
            if (left)
                content.insert(u"left"_s, double(start + ms));
            const QString path = folder + u'/' + Booklet::feedbackFileName(name, start + ms);
            cloud.files.insert(path, Booklet::seal(key, Booklet::Purpose::Feedback, content));
            return path;
        };
        const auto echo = [&](const QString &folder) {
            return Booklet::open(key, Booklet::Purpose::Booklet, cloud.files.value(folder + u"/heft.qupil"_s)).value_or(QJsonObject())
                .value(u"feedback"_s).toObject().value(task).toObject().value(u"works"_s).toInt();
        };
        // Quiet: no request for longer than a round after a round takes to begin
        const auto quiet = [&](const BookletService &service) {
            return waitUntil([&] {
                const int before = cloud.requests;
                QTest::qWait(2600);
                return cloud.requests == before && !service.busy();
            }, 15000);
        };
        put(used, u"phone"_s, 1000, 0);
        BookletService service(device.app.get(), &data, device.sync.get(), nullptr);
        QSignalSpy arrived(&service, &BookletService::answersArrived);
        service.publishAll();
        QVERIFY(waitUntil([&] { return !service.busy(); }));
        QVERIFY2(quiet(service), "goes on for ever");
        // Its questions are the student's, whichever coupling had them: once, and still read
        QCOMPARE(arrived.count(), 0);
        QCOMPARE(data.questions(student).size(), 1);
        QVERIFY(data.openQuestions(student).isEmpty());
        // Whether a folder takes uploads is its own matter
        const auto uploads = [&](const QString &folder) {
            const QJsonObject b = Booklet::open(key, Booklet::Purpose::Booklet, cloud.files.value(folder + u"/heft.qupil"_s)).value_or(QJsonObject());
            return u"%1 %2"_s.arg(b.value(u"uploads"_s).toBool()).arg(b.value(u"allow"_s).toObject().value(u"feedback"_s).toBool());
        };
        QCOMPARE(uploads(used), u"1 1"_s);
        QCOMPARE(uploads(other), u"0 0"_s);
        QCOMPARE(data.couplingDevices(student).value(u"connected"_s).toInt(), 1);   // whichever folder it uses

        // An answer: in both books after the round that follows, then quiet again
        const QString first = put(used, u"phone"_s, 2000, 2);
        service.publishAll();
        QVERIFY(waitUntil([&] { return echo(used) == 2 && echo(other) == 2; }));
        QVERIFY2(quiet(service), "goes on for ever after an answer");

        // Another device in the other folder; what a newer file replaces goes from its own folder
        const QString old = put(other, u"tablet"_s, 3000, 1);
        const QString now = put(other, u"tablet"_s, 4000, 3);
        service.publishAll();
        QVERIFY(waitUntil([&] { return echo(used) == 3 && echo(other) == 3; }));
        QVERIFY(quiet(service));
        QVERIFY(!cloud.files.contains(old));
        QVERIFY(cloud.files.contains(now) && cloud.files.contains(first));
        QCOMPARE(data.couplingDevices(student).value(u"connected"_s).toInt(), 2);
        // The phone left the one folder and has the other: it is here
        put(used, u"phone"_s, 5000, 0, true);
        put(other, u"phone"_s, 5001, 0);
        service.publishAll();
        QVERIFY(waitUntil([&] { return !service.busy(); }));
        QVERIFY(quiet(service));
        QCOMPARE(data.couplingDevices(student).value(u"connected"_s).toInt(), 2);
        QCOMPARE(data.couplingDevices(student).value(u"left"_s).toInt(), 0);
        // Gone from both: since the later one
        put(other, u"phone"_s, 5002 + 2 * 24 * 3600 * 1000, 0, true);
        service.publishAll();
        QVERIFY(waitUntil([&] { return !service.busy(); }));
        QVERIFY(quiet(service));
        QCOMPARE(data.couplingDevices(student).value(u"left"_s).toInt(), 1);
        QCOMPARE(data.couplingDevices(student).value(u"leftDate"_s).toString(), QDateTime::fromMSecsSinceEpoch(start + 5002 + 2 * 24 * 3600 * 1000).date().toString(Qt::ISODate));
        // Read again on the sheet: also what only the coupling has that takes no uploads
        QVERIFY(store.update(u"coupling"_s, both.at(1).toMap().value(u"id"_s).toString(),
                             { { u"questions"_s, QString::fromUtf8(QJsonDocument(QJsonArray { readOne, QJsonObject { { u"id"_s, u"q2"_s }, { u"text"_s, u"Wann?"_s }, { u"at"_s, double(start) + 1 } } }).toJson(QJsonDocument::Compact)) } }));
        QCOMPARE(data.openQuestions(student).size(), 1);
        QVERIFY(data.markQuestionsRead(student));
        QVERIFY(data.openQuestions(student).isEmpty());
        QCOMPARE(data.questions(student).size(), 2);
        // Read on one device of the teacher, new on the other
        // (as an earlier version left it: today nothing is taken out of the field)
        QSqlQuery left(db.connection());
        left.prepare(u"UPDATE coupling SET questions = ? WHERE id = ?"_s);
        left.addBindValue(QString::fromUtf8(QJsonDocument(QJsonArray { question }).toJson(QJsonDocument::Compact)));
        left.addBindValue(both.at(0).toMap().value(u"id"_s).toString());
        QVERIFY(left.exec());
        QCOMPARE(data.questions(student).size(), 2);
        QCOMPARE(data.openQuestions(student).size(), 1);   // the second one, which only the other one has, that takes no uploads
    }

    void oneOfTwoCouplingsEnds()
    {
        // Two couplings, one of them made from another Nextcloud, whose link cannot be ended from
        // here: it stays, with what the teacher allows and the questions (review round 7)
        FakeCloud cloud;
        signIn(cloud);
        Device device;
        QVERIFY(device.start());
        Database db;
        QVERIFY(db.open(QDir(device.temp.path()).filePath(u"end.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        cloud.links = { u"stays"_s, u"goes"_s };
        const auto couple = [&](const QString &link, const QString &server, const QString &day) {
            return store.create(u"coupling"_s, { { u"student_id"_s, student }, { u"server"_s, server }, { u"token"_s, link }, { u"share_id"_s, link },
                                                 { u"password"_s, u"pw"_s }, { u"folder"_s, u"Qupil Übeheft/"_s + link }, { u"created"_s, day },
                                                 { u"key"_s, QString::fromLatin1(Crypto::randomBytes(Crypto::KeySize).toBase64()) } });
        };
        const QString stays = couple(u"stays"_s, cloud.url().toString() + u"/other"_s, u"2026-11-01"_s);
        const QString goes = couple(u"goes"_s, cloud.url().toString(), u"2026-11-02"_s);
        // As another device of the teacher left them: off, and a question, only in the one that goes
        QVERIFY(store.update(u"coupling"_s, goes, { { u"allow_feedback"_s, 0 }, { u"questions"_s, u"[{\"id\":\"q1\",\"text\":\"Wann?\",\"at\":1763600000000}]"_s } }));
        BookletService service(device.app.get(), &data, device.sync.get(), nullptr);
        QSignalSpy ended(&service, &BookletService::ended);
        service.endCoupling(student);
        QVERIFY(waitUntil([&] { return ended.count() == 1; }));
        QCOMPARE(ended.at(0).at(1).toString(), u"link-works"_s);
        QVERIFY(!store.get(u"coupling"_s, goes).value(u"ended"_s).toString().isEmpty());
        QCOMPARE(store.get(u"coupling"_s, goes).value(u"share_id"_s).toString(), QString());
        const QVariantMap left = data.coupling(student);
        QCOMPARE(left.value(u"id"_s).toString(), stays);
        QCOMPARE(left.value(u"share_id"_s).toString(), u"stays"_s);
        QCOMPARE(left.value(u"allow_feedback"_s).toInt(), 0);
        QCOMPARE(left.value(u"allow_questions"_s).toInt(), 1);
        QCOMPARE(data.openQuestions(student).size(), 1);
        QVERIFY(waitUntil([&] { return !service.busy(); }));
        // The link is gone, but that cannot be kept: said, not "ended" (fresh check of round 7)
        QVERIFY(store.update(u"coupling"_s, stays, { { u"server"_s, cloud.url().toString() } }));
        QVERIFY(QSqlQuery(db.connection()).exec(u"CREATE TRIGGER refuse BEFORE UPDATE ON coupling BEGIN SELECT RAISE(ABORT, 'no'); END"_s));
        service.endCoupling(student);
        QVERIFY(waitUntil([&] { return ended.count() == 2; }));
        QCOMPARE(ended.at(1).at(1).toString(), u"save"_s);
        QVERIFY(data.isCoupled(student));
        QVERIFY(QSqlQuery(db.connection()).exec(u"DROP TRIGGER refuse"_s));
        service.endCoupling(student);
        QVERIFY(waitUntil([&] { return ended.count() == 3; }));
        QCOMPARE(ended.at(2).at(1).toString(), QString());
        QVERIFY(!data.isCoupled(student) && !data.linkMayRemain(student));
    }

    void aCouplingThatIsNotSavedLeavesNoLink()
    {
        // The link is made first, then the entry here. When the entry is refused (here: the student
        // was deleted meanwhile), the app knows nothing of the link: it goes again (OP-112)
        FakeCloud cloud;
        signIn(cloud);
        Device device;
        QVERIFY(device.start());
        Database db;
        QVERIFY(db.open(QDir(device.temp.path()).filePath(u"unsaved.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        BookletService service(device.app.get(), &data, device.sync.get(), nullptr);
        QSignalSpy coupled(&service, &BookletService::coupled);
        cloud.holdNext("/shares");
        service.couple(student);
        QVERIFY(waitUntil([&] { return cloud.holding(); }));
        QVERIFY(store.remove(u"student"_s, student));
        cloud.release();
        QVERIFY(waitUntil([&] { return coupled.count() == 1; }));
        QCOMPARE(coupled.at(0).at(1).toString(), u"save"_s);
        QVERIFY(waitUntil([&] { return cloud.links.isEmpty(); }, 5000));
        QCOMPARE(cloud.made, 1);
        QVERIFY(waitUntil([&] { return !service.busy(); }));
    }

    void coupledAnewNotesWhatHadEnded()
    {
        // The way of the page: couple, end, couple again. The new one says which one had ended, so it
        // is a new start on every device (review round 9)
        FakeCloud cloud;
        signIn(cloud);
        Device device;
        QVERIFY(device.start());
        Database db;
        QVERIFY(db.open(QDir(device.temp.path()).filePath(u"anew.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        BookletService service(device.app.get(), &data, device.sync.get(), nullptr);
        QSignalSpy coupled(&service, &BookletService::coupled), ended(&service, &BookletService::ended);
        service.couple(student);
        QVERIFY(waitUntil([&] { return coupled.count() == 1; }));
        QCOMPARE(coupled.at(0).at(1).toString(), QString());
        const QString first = data.coupling(student).value(u"id"_s).toString();
        QVERIFY(!first.isEmpty());
        QCOMPARE(store.get(u"coupling"_s, first).value(u"written"_s).toString(), u"{\"after\":{}}"_s);
        QVERIFY(data.allowInBooklet(student, u"allow_questions"_s, false));
        QVERIFY(waitUntil([&] { return !service.busy(); }));
        service.endCoupling(student);
        QVERIFY(waitUntil([&] { return ended.count() == 1; }));
        QCOMPARE(ended.at(0).at(1).toString(), QString());
        QVERIFY(!data.isCoupled(student));
        service.couple(student);
        QVERIFY(waitUntil([&] { return coupled.count() == 2; }));
        const QVariantMap now = data.coupling(student);
        QVERIFY(!now.isEmpty() && now.value(u"id"_s).toString() != first);
        QCOMPARE(now.value(u"written"_s).toString(), u"{\"after\":{\"%1\":{\"off\":[\"allow_questions\"]}}}"_s.arg(first));
        QCOMPARE(now.value(u"allow_questions"_s).toInt(), 1);
        QVERIFY(waitUntil([&] { return !service.busy(); }));
    }

    void anAnswerWaitsForTheOtherFile()
    {
        // The book of today, real data's way (schema 8), with a Nextcloud: the phone's late answer
        // cannot be weighed while the tablet's file cannot be fetched. Nothing may delete it
        // meanwhile, although the phone's newest file does not hold it any more (review round 3)
        FakeCloud cloud;
        signIn(cloud);
        Device device;
        QVERIFY(device.start());
        Database db;
        QVERIFY(db.open(QDir(device.temp.path()).filePath(u"today.db"_s)));
        Store store(&db);
        DataService data(&store, nullptr);
        const QString student = store.create(u"student"_s, { { u"forename"_s, u"Lena"_s } });
        const QString lesson = store.create(u"lesson"_s, { { u"kind"_s, 1 }, { u"weekday"_s, 1 }, { u"start_time"_s, u"15:30"_s } });
        const QString membership = store.create(u"membership"_s, { { u"lesson_id"_s, lesson }, { u"student_id"_s, student }, { u"start_date"_s, u"2026-09-01"_s } });
        QVERIFY(data.saveTasks(membership, u"2026-11-17"_s, { QVariantMap { { u"title"_s, u"Tonleiter"_s } } }, false));
        const QString task = data.tasksOn(membership, u"2026-11-17"_s).value(0).toMap().value(u"id"_s).toString();
        QVERIFY(!task.isEmpty());
        const QByteArray key = Crypto::randomBytes(Crypto::KeySize);
        const QString folder = u"Qupil Übeheft/abc"_s;
        cloud.folders.insert(folder);
        QVERIFY(!store.create(u"coupling"_s, { { u"student_id"_s, student }, { u"server"_s, cloud.url().toString() }, { u"token"_s, u"tok"_s },
                                               { u"password"_s, u"pw"_s }, { u"folder"_s, folder }, { u"created"_s, u"2026-11-01"_s },
                                               { u"key"_s, QString::fromLatin1(key.toBase64()) } }).isEmpty());
        // (times count from yesterday: what was said long ago keeps no file)
        const qint64 start = Clock::now().addDays(-1).toMSecsSinceEpoch();
        const auto put = [&](const QString &name, qint64 ms, QJsonObject answer) {
            const QString path = folder + u'/' + Booklet::feedbackFileName(name, start + ms);
            if (!answer.isEmpty())
                answer.insert(u"at"_s, answer.value(u"at"_s).toDouble() + double(start));
            if (QJsonObject times = answer.value(u"times"_s).toObject(); !times.isEmpty()) {
                for (const QString &part : times.keys())
                    times.insert(part, times.value(part).toDouble() + double(start));
                answer.insert(u"times"_s, times);
            }
            cloud.files.insert(path, Booklet::seal(key, Booklet::Purpose::Feedback,
                                                   { { u"feedback"_s, answer.isEmpty() ? QJsonObject {} : QJsonObject { { task, answer } } } }));
            return path;
        };
        const auto words = [&] {
            const QVariantMap f = data.tasksOn(membership, u"2026-11-17"_s).value(0).toMap().value(u"feedback"_s).toMap();
            return u"%1 %2"_s.arg(f.value(u"practiced"_s).toInt()).arg(f.value(u"works"_s).toInt());
        };
        BookletService service(device.app.get(), &data, device.sync.get(), nullptr);
        const auto look = [&] {
            service.publishAll();
            return waitUntil([&] { return !service.busy(); });
        };
        QVERIFY(service.available());
        put(u"phone"_s, 1000, { { u"practiced"_s, 1 }, { u"at"_s, 1000.0 } });
        put(u"tablet"_s, 3000, { { u"works"_s, 2 }, { u"at"_s, 3000.0 } });
        QVERIFY(look());
        QCOMPARE(words(), u"1 2"_s);
        QCOMPARE(data.couplingDevices(student).value(u"connected"_s).toInt(), 2);
        // Offline at 2000, sent later; then the teacher removed on the phone and coupled again
        const QString late = put(u"phone"_s, 4000, { { u"practiced"_s, 3 }, { u"at"_s, 2000.0 } });
        put(u"phone"_s, 5000, {});
        cloud.failNext("fb-tablet");
        QVERIFY(look());
        // Newer than what the phone said before, that is known without the tablet's file too
        QCOMPARE(words(), u"3 2"_s);
        QVERIFY2(cloud.files.contains(late), "deleted while a file was missing");
        QVERIFY(look());
        QCOMPARE(words(), u"3 2"_s);
        // Taken in, and the only file that says how old it is: it stays (fresh check of round 3)
        QVERIFY(look());
        QVERIFY(cloud.files.contains(late));
        QCOMPARE(words(), u"3 2"_s);
        // A Qupil of before on the teacher's other device deletes it, and the tablet's next file
        // repeats an older word: what is stored knows its age (review round 4)
        const QByteArray kept = cloud.files.take(late);
        QSignalSpy arrived(&service, &BookletService::answersArrived);
        const QString again = put(u"tablet"_s, 3500, { { u"practiced"_s, 1 }, { u"works"_s, 2 }, { u"at"_s, 3000.0 },
                                                       { u"times"_s, QJsonObject { { u"practised"_s, 500.0 }, { u"works"_s, 3000.0 } } } });
        QVERIFY(look());
        QCOMPARE(words(), u"3 2"_s);
        QCOMPARE(arrived.size(), 0);
        QVERIFY(!data.bookletContent(student).value(u"feedback"_s).toObject().value(task).toObject().contains(u"partTimes"_s));
        cloud.files.insert(late, kept);
        cloud.files.remove(again);
        put(u"tablet"_s, 3000, { { u"works"_s, 2 }, { u"at"_s, 3000.0 } });

        // The tablet's file cannot be opened for a while: the tablet is still there (review round 3)
        const QString tablet = folder + u'/' + Booklet::feedbackFileName(u"tablet"_s, start + 3000);
        const QByteArray good = cloud.files.value(tablet);
        cloud.files.insert(tablet, good.chopped(2));
        QVERIFY(look());
        QCOMPARE(data.couplingDevices(student).value(u"connected"_s).toInt(), 2);
        cloud.files.insert(tablet, good);
        QVERIFY(look());
        QCOMPARE(data.couplingDevices(student).value(u"connected"_s).toInt(), 2);
        QCOMPARE(words(), u"3 2"_s);

        // The tablet coupled again too: nothing changes by that. A newer word ends the waiting
        put(u"tablet"_s, 6000, {});
        QVERIFY(look());
        QVERIFY(look());
        QCOMPARE(words(), u"3 2"_s);
        put(u"tablet"_s, 7000, { { u"practiced"_s, 2 }, { u"works"_s, 1 }, { u"at"_s, 7000.0 } });
        QVERIFY(look());
        QCOMPARE(words(), u"2 1"_s);
        QVERIFY(!cloud.files.contains(late));
        QCOMPARE(cloud.files.keys().filter(u"fb-"_s).size(), 2);   // one per device
    }

public slots:
    void ignoreUrl(const QUrl &) { }
};

QTEST_MAIN(TestControllers)
#include "tst_controllers.moc"
