// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QHash>
#include <QHostAddress>
#include <QNetworkProxy>
#include <QRegularExpression>
#include <QSet>
#include <QSqlQuery>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

#include "Crypto.h"
#include "Database.h"
#include "Ids.h"
#include "Store.h"
#include "V9BatchFileAdapter.h"
#include "V9HistoryContextProvider.h"
#include "V9SyncWorker.h"
#include "WebDavFolder.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace Qupil {
class DatabaseTestAccess
{
public:
    static bool openV9(Database &db, const QString &path, bool approved, QString *error)
    {
        return db.openInternal(path, 9, approved, error);
    }
};
} // namespace Qupil

namespace {

using Headers = QList<QPair<QByteArray, QByteArray>>;

class TestHttpServer
{
public:
    struct Request
    {
        QByteArray method;
        QByteArray target;
        QHash<QByteArray, QByteArray> headers;
        QByteArray body;
    };
    using Handler = std::function<void(const Request &, QTcpSocket *)>;

    TestHttpServer()
    {
        m_server.listen(QHostAddress::LocalHost, 0);
        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection()) {
                m_buffers.insert(socket, {});
                m_sockets.append(socket);
                QObject::connect(socket, &QTcpSocket::readyRead, socket,
                                 [this, socket] { onReadyRead(socket); });
                QObject::connect(socket, &QTcpSocket::disconnected, socket, [this, socket] {
                    m_buffers.remove(socket);
                    m_sockets.removeAll(socket);
                });
            }
        });
    }
    ~TestHttpServer()
    {
        m_server.close();
        for (QTcpSocket *socket : std::as_const(m_sockets))
            socket->abort();
    }
    bool isListening() const { return m_server.isListening(); }
    QUrl url(const QString &path) const
    {
        QUrl result;
        result.setScheme(u"http"_s);
        result.setHost(u"127.0.0.1"_s);
        result.setPort(m_server.serverPort());
        result.setPath(path);
        return result;
    }
    void setHandler(Handler handler) { m_handler = std::move(handler); }
    const QList<Request> &requests() const { return m_requests; }

    static void respond(QTcpSocket *socket, int status, const Headers &headers = {},
                        const QByteArray &body = {})
    {
        QByteArray response = "HTTP/1.1 " + QByteArray::number(status) + " "
                              + reasonPhrase(status) + "\r\n";
        for (const auto &header : headers)
            response += header.first + ": " + header.second + "\r\n";
        response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
        response += "Connection: close\r\n\r\n";
        if (!body.isEmpty())
            response += body;
        socket->write(response);
        socket->disconnectFromHost();
    }

private:
    static QByteArray reasonPhrase(int status)
    {
        switch (status) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 207: return "Multi-Status";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 423: return "Locked";
        case 429: return "Too Many Requests";
        case 500: return "Internal Server Error";
        case 503: return "Service Unavailable";
        default: return "Status";
        }
    }
    void onReadyRead(QTcpSocket *socket)
    {
        QByteArray &buffer = m_buffers[socket];
        buffer += socket->readAll();
        if (socket->property("handled").toBool())
            return;
        const int headerEnd = buffer.indexOf("\r\n\r\n");
        if (headerEnd < 0)
            return;
        const QList<QByteArray> lines = buffer.left(headerEnd).split('\n');
        if (lines.isEmpty()) {
            respond(socket, 400);
            return;
        }
        const QList<QByteArray> requestLine = lines.first().trimmed().split(' ');
        if (requestLine.size() < 2) {
            respond(socket, 400);
            return;
        }
        Request request;
        request.method = requestLine.at(0);
        request.target = requestLine.at(1);
        for (int i = 1; i < lines.size(); ++i) {
            const QByteArray line = lines.at(i).trimmed();
            const int colon = line.indexOf(':');
            if (colon <= 0)
                continue;
            request.headers.insert(line.left(colon).trimmed().toLower(),
                                   line.mid(colon + 1).trimmed());
        }
        qint64 contentLength = 0;
        if (request.headers.contains("content-length")) {
            bool ok = false;
            contentLength = request.headers.value("content-length").toLongLong(&ok);
            if (!ok || contentLength < 0) {
                respond(socket, 400);
                return;
            }
        }
        const qsizetype total = headerEnd + 4 + contentLength;
        if (buffer.size() < total)
            return;
        request.body = buffer.mid(headerEnd + 4, contentLength);
        buffer.clear();
        socket->setProperty("handled", true);
        m_requests.append(request);
        if (m_handler)
            m_handler(request, socket);
        else
            respond(socket, 500);
    }
    QTcpServer m_server;
    Handler m_handler;
    QList<Request> m_requests;
    QList<QTcpSocket *> m_sockets;
    QHash<QTcpSocket *, QByteArray> m_buffers;
};

class WebDavState
{
public:
    QMap<QString, QByteArray> files;
    QSet<QString> folders { QString() };
    QSet<QString> hidden;
    QSet<QString> missingGet;
    QHash<QByteArray, int> methodFailures;
    bool authReject = false;
    bool invalidXml = false;
    QList<QByteArray> methods;
    QList<int> statuses;
    bool dropPutOnce = false;

    void install(TestHttpServer &server)
    {
        server.setHandler([this](const TestHttpServer::Request &request, QTcpSocket *socket) {
            handle(request, socket);
        });
    }

    static QByteArray expectedAuth()
    {
        return "Basic " + QByteArray("tester:app-pass").toBase64();
    }

    QString relativePath(const QByteArray &target) const
    {
        QUrl url;
        url.setUrl(u"http://127.0.0.1"_s + QString::fromLatin1(target));
        QString path = url.path(QUrl::FullyDecoded);
        const QString prefix = u"/remote.php/dav/files/tester/"_s;
        if (path.startsWith(prefix))
            path = path.mid(prefix.size());
        else if (path == u"/remote.php/dav/files/tester"_s)
            path.clear();
        if (path.endsWith(u'/'))
            path.chop(1);
        return path;
    }

    QString href(const QString &path, bool folder) const
    {
        QStringList segments;
        for (const QString &segment : path.split(u'/', Qt::SkipEmptyParts))
            segments << QString::fromLatin1(QUrl::toPercentEncoding(segment));
        QString result = u"/remote.php/dav/files/tester/"_s;
        if (!segments.isEmpty())
            result += segments.join(u'/');
        if (folder && !result.endsWith(u'/'))
            result += u'/';
        return result;
    }

private:
    void reply(QTcpSocket *socket, int status, const Headers &headers = {},
               const QByteArray &body = {})
    {
        statuses.append(status);
        TestHttpServer::respond(socket, status, headers, body);
    }

    void handle(const TestHttpServer::Request &request, QTcpSocket *socket)
    {
        methods.append(request.method);
        if (authReject || request.headers.value("authorization") != expectedAuth()) {
            reply(socket, 401);
            return;
        }
        const int failure = methodFailures.value(request.method, 0);
        if (failure != 0) {
            reply(socket, failure);
            return;
        }
        const QString path = relativePath(request.target);
        if (request.method == "MKCOL") {
            if (path.isEmpty() || folders.contains(path)) {
                reply(socket, 405);
                return;
            }
            const QString parent = path.section(u'/', 0, -2);
            if (!folders.contains(parent)) {
                reply(socket, 409);
                return;
            }
            folders.insert(path);
            reply(socket, 201);
            return;
        }
        if (request.method == "PROPFIND") {
            if (!folders.contains(path)) {
                reply(socket, 404);
                return;
            }
            if (invalidXml) {
                reply(socket, 207, { { "Content-Type", "application/xml" } },
                                        "<d:multistatus xmlns:d=\"DAV:\"><d:response>");
                return;
            }
            QString body = u"<?xml version=\"1.0\"?><d:multistatus xmlns:d=\"DAV:\">"_s;
            const auto response = [&body](const QString &name, bool collection) {
                body += u"<d:response><d:href>"_s + name + u"</d:href><d:propstat><d:prop>"_s;
                body += u"<d:resourcetype>"_s;
                if (collection)
                    body += u"<d:collection/>"_s;
                body += u"</d:resourcetype></d:prop><d:status>HTTP/1.1 200 OK</d:status></d:propstat></d:response>"_s;
            };
            response(href(path, true), true);
            const QString prefix = path.isEmpty() ? QString() : path + u'/';
            for (const QString &folder : folders) {
                if (folder == path || !folder.startsWith(prefix))
                    continue;
                const QString rest = folder.mid(prefix.size());
                if (rest.isEmpty() || rest.contains(u'/'))
                    continue;
                response(href(folder, true), true);
            }
            for (auto it = files.cbegin(); it != files.cend(); ++it) {
                if (hidden.contains(it.key()) || !it.key().startsWith(prefix))
                    continue;
                const QString rest = it.key().mid(prefix.size());
                if (rest.isEmpty() || rest.contains(u'/'))
                    continue;
                response(href(it.key(), false), false);
            }
            body += u"</d:multistatus>"_s;
            reply(socket, 207, { { "Content-Type", "application/xml" } },
                                    body.toUtf8());
            return;
        }
        if (request.method == "GET") {
            if (missingGet.contains(path) || !files.contains(path)) {
                reply(socket, 404);
                return;
            }
            reply(socket, 200, { { "Content-Type", "application/octet-stream" } },
                                    files.value(path));
            return;
        }
        if (request.method == "PUT") {
            const QString parent = path.section(u'/', 0, -2);
            if (path.isEmpty() || !folders.contains(parent)) {
                reply(socket, 409);
                return;
            }
            if (dropPutOnce) {
                dropPutOnce = false;
                reply(socket, 201);
                return;
            }
            const bool existed = files.contains(path);
            files.insert(path, request.body);
            reply(socket, existed ? 204 : 201);
            return;
        }
        reply(socket, 405);
    }
};

QString writeContext(Database &db, const QStringList &active, const QString &group = u"group-e1"_s)
{
    db.setMeta(V9HistoryContextProvider::FormatVersionKey, u"3"_s);
    db.setMeta(V9HistoryContextProvider::SchemaVersionKey, u"9"_s);
    db.setMeta(V9HistoryContextProvider::GroupIdKey, group);
    db.setMeta(V9HistoryContextProvider::HistoryIdKey, u"history-1"_s);
    db.setMeta(V9HistoryContextProvider::BaselineIdKey, u"baseline-1"_s);
    db.setMeta(V9HistoryContextProvider::StateKey, u"v9_active"_s);
    db.setMeta(V9HistoryContextProvider::ActiveOriginsKey, active.join(u'\n'));
    db.setMeta(V9HistoryContextProvider::ClosedV8OriginsKey, u"v8-old"_s);
    return {};
}

QStringList fieldClockTimes(Database &db, const QString &entity, const QString &row)
{
    QStringList out;
    QSqlQuery q(db.connection());
    q.prepare(u"SELECT field, time FROM field_clock WHERE entity = ? AND row_id = ? ORDER BY field"_s);
    q.addBindValue(entity);
    q.addBindValue(row);
    if (q.exec())
        while (q.next())
            out << q.value(0).toString() + u':' + QString::number(q.value(1).toLongLong());
    return out;
}

QStringList changeHistory(Database &db)
{
    Store store(&db);
    QList<Change> changes = store.changesSince({}, 1000000);
    std::sort(changes.begin(), changes.end(), [](const Change &a, const Change &b) {
        return a.origin != b.origin ? a.origin < b.origin : a.seq < b.seq;
    });
    QStringList out;
    for (const Change &c : std::as_const(changes))
        out << c.origin + u'|' + QString::number(c.seq) + u'|' + QString::number(c.time) + u'|'
                   + c.entity + u'|' + c.rowId + u'|' + QString::number(c.schema) + u'|'
                   + Store::encodeFields(c.fields);
    return out;
}

QByteArray key()
{
    return QByteArray(32, char(0x42));
}

V9BatchTransportPayload::ExpectedContext expected()
{
    return { u"group-e1"_s, u"history-1"_s, u"baseline-1"_s };
}

} // namespace

class TestV9WebDav : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString file(const QString &name) const { return m_dir.filePath(name); }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    }

    void webDavProtocolContract()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        WebDavState state;
        state.install(server);
        WebDavFolder folder(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);

        QVERIFY(folder.makeFolder(u"Qupil HTTP Contract"_s));
        QVERIFY(folder.makeFolder(u"Qupil HTTP Contract"_s)); // already there: 405
        QVERIFY(folder.write(u"Qupil HTTP Contract/file name.bin"_s, QByteArray("one")));
        QVERIFY(folder.write(u"Qupil HTTP Contract/file name.bin"_s, QByteArray("two"))); // overwrite: 204
        const auto files = folder.list(u"Qupil HTTP Contract"_s);
        QVERIFY(files.has_value());
        QVERIFY(files->contains(u"file name.bin"_s));
        const auto content = folder.read(u"Qupil HTTP Contract/file name.bin"_s);
        QVERIFY(content.has_value());
        QCOMPARE(*content, QByteArray("two"));
        QVERIFY(!folder.read(u"Qupil HTTP Contract/missing.bin"_s));
        QVERIFY(folder.lastErrorWasNotFound());

        QVERIFY(state.statuses.contains(200));
        QVERIFY(state.statuses.contains(201));
        QVERIFY(state.statuses.contains(204));
        QVERIFY(state.statuses.contains(207));
        QVERIFY(state.statuses.contains(404));
        QVERIFY(state.statuses.contains(405));
    }

    void twoDevicesConverge()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        WebDavState state;
        state.install(server);
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"http-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"http-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QString deviceA = a.deviceId();
        const QString deviceB = b.deviceId();
        QVERIFY(deviceA != deviceB);
        const QStringList active { deviceA, deviceB };
        writeContext(a, active);
        writeContext(b, active);
        WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        V9SyncWorker wa(&sa, &fa, key(), expected());
        V9SyncWorker wb(&sb, &fb, key(), expected());

        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        const auto first = wa.sync();
        QVERIFY2(first.status == V9SyncWorker::Status::Ok, qPrintable(first.error));
        QCOMPARE(first.uploadedBatches, 1);
        QCOMPARE(state.files.size(), 1);
        QVERIFY(state.methods.contains("MKCOL"));
        QVERIFY(state.methods.contains("PROPFIND"));
        QVERIFY(state.methods.contains("PUT"));
        QVERIFY(state.methods.contains("GET"));
        QVERIFY(state.statuses.contains(201));
        QVERIFY(state.statuses.contains(404));

        const QString firstPath = state.files.firstKey();
        QVERIFY(firstPath.startsWith(u"Qupil-Sync2/changes/"_s + deviceA + u'/'));
        const QString firstName = firstPath.section(u'/', -1);
        static const QRegularExpression batchName(
            u"^([0-9]+)_([0-9]+)_([0-9a-f]{64})_([0-9a-f]{32})\\.bin$"_s);
        const QRegularExpressionMatch nameMatch = batchName.match(firstName);
        QVERIFY2(nameMatch.hasMatch(), qPrintable(firstName));
        const auto opened = V9BatchTransportPayload::open(state.files.value(firstPath), key(), expected());
        QVERIFY2(opened.ok, qPrintable(opened.error));
        QCOMPARE(nameMatch.captured(3), QString::fromLatin1(opened.contentHash.toHex()));
        QCOMPARE(opened.packet.groupId, expected().groupId);
        QCOMPARE(opened.packet.historyId, expected().historyId);
        QCOMPARE(opened.packet.baselineId, expected().baselineId);
        QCOMPARE(opened.packet.changes.size(), 1);
        QCOMPARE(opened.packet.changes.first().origin, deviceA);
        QCOMPARE(opened.packet.changes.first().seq, 1);
        QCOMPARE(opened.packet.changes.first().schema, 9);

        const auto second = wb.sync();
        QVERIFY2(second.status == V9SyncWorker::Status::Ok, qPrintable(second.error));
        QVERIFY(state.statuses.contains(207));
        QCOMPARE(second.remoteFiles, 1);
        QCOMPARE(second.appliedChanges, 1);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);
        QCOMPARE(changeHistory(a), changeHistory(b));
        QCOMPARE(fieldClockTimes(a, u"student"_s, id), fieldClockTimes(b, u"student"_s, id));
        QCOMPARE(a.deviceId(), deviceA);
        QCOMPARE(b.deviceId(), deviceB);
        QCOMPARE(sa.changesOf(deviceA, 0).size(), 1);
        QCOMPARE(sb.changesOf(deviceA, 0).size(), 1);
        QCOMPARE(sb.changesOf(deviceA, 0).first().seq, 1);

        QVERIFY(sa.update(u"student"_s, id, { { u"phone"_s, u"111"_s } }));
        QVERIFY(sb.update(u"student"_s, id, { { u"email"_s, u"b@example.invalid"_s } }));
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(sa.get(u"student"_s, id), sb.get(u"student"_s, id));
        QCOMPARE(sa.get(u"student"_s, id).value(u"email"_s).toString(), u"b@example.invalid"_s);
        QCOMPARE(changeHistory(a), changeHistory(b));
        QCOMPARE(fieldClockTimes(a, u"student"_s, id), fieldClockTimes(b, u"student"_s, id));
    }

    void repeatedSyncDoesNotPutAgain()
    {
        TestHttpServer server;
        WebDavState state;
        state.install(server);
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"repeat-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"repeat-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeContext(a, active);
        writeContext(b, active);
        const QString root = u"Qupil Sync2 Test"_s;
        {
            WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
            WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
            V9SyncWorker wa(&sa, &fa, key(), expected(), root);
            V9SyncWorker wb(&sb, &fb, key(), expected(), root);
            QVERIFY(!sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } }).isEmpty());
            QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
            QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
            QCOMPARE(state.files.size(), 1);
        }
        QVERIFY(state.files.firstKey().startsWith(root + u"/changes/"_s));
        QVERIFY(state.statuses.contains(201));
        QVERIFY(state.statuses.contains(207));
        const int filesBefore = state.files.size();
        const int putsBefore = state.methods.count("PUT");
        for (int round = 0; round < 2; ++round) {
            WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
            WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
            V9SyncWorker wa(&sa, &fa, key(), expected(), root);
            V9SyncWorker wb(&sb, &fb, key(), expected(), root);
            const auto ra = wa.sync();
            const auto rb = wb.sync();
            QVERIFY2(ra.status == V9SyncWorker::Status::Ok, qPrintable(ra.error));
            QVERIFY2(rb.status == V9SyncWorker::Status::Ok, qPrintable(rb.error));
            QCOMPARE(ra.uploadedBatches, 0);
            QCOMPARE(rb.uploadedBatches, 0);
            QCOMPARE(ra.appliedChanges, 0);
            QCOMPARE(rb.appliedChanges, 0);
            QCOMPARE(ra.remoteFiles, 1);
            QCOMPARE(rb.remoteFiles, 1);
            QCOMPARE(state.files.size(), filesBefore);
            QCOMPARE(state.methods.count("PUT"), putsBefore);
        }
    }

    void transportErrors()
    {
        TestHttpServer server;
        WebDavState state;
        state.install(server);
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"err-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"err-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeContext(a, active);
        writeContext(b, active);
        WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        V9SyncWorker wa(&sa, &fa, key(), expected());
        V9SyncWorker wb(&sb, &fb, key(), expected());
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());

        state.methodFailures.insert("PUT", 503);
        auto failed = wa.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        QVERIFY(failed.reason == V9SyncWorker::Reason::UploadFailed);
        QVERIFY(state.files.isEmpty());
        state.methodFailures.clear();
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(state.files.size(), 1);

        // The server confirms the PUT but stores nothing: the read-back check must fail.
        QVERIFY(sa.update(u"student"_s, id, { { u"phone"_s, u"111"_s } }));
        state.dropPutOnce = true;
        failed = wa.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        QVERIFY(failed.reason == V9SyncWorker::Reason::UploadFailed);
        QCOMPARE(state.files.size(), 1);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(state.files.size(), 2);

        state.methodFailures.insert("PROPFIND", 500);
        failed = wb.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        QVERIFY(failed.reason == V9SyncWorker::Reason::ReceiveFailed);
        state.methodFailures.clear();

        state.methodFailures.insert("GET", 500);
        failed = wb.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        QVERIFY(failed.reason == V9SyncWorker::Reason::ReceiveFailed);
        state.methodFailures.clear();

        state.authReject = true;
        failed = wb.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        state.authReject = false;

        state.invalidXml = true;
        failed = wb.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        state.invalidXml = false;

        const QString path = state.files.firstKey();
        state.missingGet.insert(path);
        failed = wb.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        state.missingGet.clear();

        const QByteArray original = state.files.value(path);
        QByteArray tampered = original;
        tampered[tampered.size() - 1] = char(tampered[tampered.size() - 1] ^ 0x01);
        state.files[path] = tampered;
        failed = wb.sync();
        QVERIFY(failed.status == V9SyncWorker::Status::Error);
        state.files[path] = original;
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(sb.get(u"student"_s, id).value(u"phone"_s).toString(), u"111"_s);
        QCOMPARE(state.files.size(), 2);
        QVERIFY(state.statuses.contains(401));
        QVERIFY(state.statuses.contains(500));
        QVERIFY(state.statuses.contains(503));
    }

    void lateVisibilityAndManipulatedName()
    {
        TestHttpServer server;
        WebDavState state;
        state.install(server);
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"late-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"late-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeContext(a, active);
        writeContext(b, active);
        WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        V9SyncWorker wa(&sa, &fa, key(), expected());
        V9SyncWorker wb(&sb, &fb, key(), expected());
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        const QString path = state.files.firstKey();
        state.hidden.insert(path);
        const auto hidden = wb.sync();
        QVERIFY2(hidden.status == V9SyncWorker::Status::Ok, qPrintable(hidden.error));
        QCOMPARE(hidden.remoteFiles, 0);
        QVERIFY(sb.get(u"student"_s, id).isEmpty());
        state.hidden.clear();
        QVERIFY(wb.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(sb.get(u"student"_s, id).value(u"surname"_s).toString(), u"Muster"_s);

        const QByteArray data = state.files.take(path);
        const int slash = path.lastIndexOf(u'/');
        const QString dir = path.left(slash + 1);
        QStringList parts = path.mid(slash + 1).split(u'_');
        QCOMPARE(parts.size(), 4);
        parts[2] = QString(64, QChar(u'0'));
        const QString wrong = dir + parts.join(u'_');
        state.files.insert(wrong, data);
        const auto badName = wb.sync();
        QVERIFY(badName.status == V9SyncWorker::Status::Error);
        QVERIFY(badName.reason == V9SyncWorker::Reason::ReceiveFailed);
    }

    void sameSeqConflictOverHttp()
    {
        TestHttpServer server;
        WebDavState state;
        state.install(server);
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"conf-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"conf-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        const QStringList active { a.deviceId(), b.deviceId() };
        writeContext(a, active);
        writeContext(b, active);
        WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        V9SyncWorker wa(&sa, &fa, key(), expected());
        V9SyncWorker wb(&sb, &fb, key(), expected());
        const QString row = u"row-http-conflict"_s;
        Change x = Change { a.deviceId(), 1, HybridClock::make(1'900'000'000'000, 0),
                            u"student"_s, row, { { u"surname"_s, u"X"_s } }, 9 };
        QCOMPARE(sa.applyRemote({ x }), 1);
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(state.files.size(), 1);

        Change y = x;
        y.fields = { { u"surname"_s, u"Y"_s } };
        V9BatchFileAdapter direct(&fa, &sa, key(), expected());
        const auto uploaded = direct.upload(V9HistoryGate::Packet {
            V9HistoryGate::FormatVersion, V9HistoryGate::SchemaVersion,
            expected().groupId, expected().historyId, expected().baselineId, { y } });
        QVERIFY2(uploaded.ok, qPrintable(uploaded.error));
        QCOMPARE(state.files.size(), 2);

        const auto conflict = wb.sync();
        QVERIFY(conflict.status == V9SyncWorker::Status::Conflict);
        QVERIFY(conflict.reason == V9SyncWorker::Reason::Conflict);
        QCOMPARE(conflict.uploadedBatches, 0);
        QVERIFY(sb.get(u"student"_s, row).isEmpty());
        QCOMPARE(state.files.size(), 2);
    }

    void foreignGroupOverHttp()
    {
        TestHttpServer server;
        WebDavState state;
        state.install(server);
        Database a, b;
        QString error;
        QVERIFY2(DatabaseTestAccess::openV9(a, file(u"foreign-a.db"_s), true, &error), qPrintable(error));
        QVERIFY2(DatabaseTestAccess::openV9(b, file(u"foreign-b.db"_s), true, &error), qPrintable(error));
        Store sa(&a), sb(&b);
        writeContext(a, { a.deviceId() });
        writeContext(b, { b.deviceId() }, u"group-e2"_s);
        WebDavFolder fa(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        WebDavFolder fb(server.url(u"/"_s), u"tester"_s, u"tester"_s, u"app-pass"_s);
        V9SyncWorker wa(&sa, &fa, key(), expected());
        V9BatchTransportPayload::ExpectedContext foreign = expected();
        foreign.groupId = u"group-e2"_s;
        V9SyncWorker wb(&sb, &fb, key(), foreign);
        const QString id = sa.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!id.isEmpty());
        QVERIFY(wa.sync().status == V9SyncWorker::Status::Ok);
        QCOMPARE(state.files.size(), 1);
        const auto rejected = wb.sync();
        QVERIFY(rejected.status == V9SyncWorker::Status::Rejected);
        QVERIFY(rejected.reason == V9SyncWorker::Reason::ContextMismatch);
        QVERIFY(sb.get(u"student"_s, id).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestV9WebDav)
#include "tst_v9_webdav.moc"
