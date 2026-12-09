// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QHash>
#include <QHostAddress>
#include <QNetworkProxy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QTimer>
#include <QUrl>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

#include "CutoverManifestCodec.h"
#include "CutoverManifestCoordinator.h"
#include "CutoverManifestTransport.h"
#include "WebDavCutoverManifestTransport.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace {

using Headers = QList<QPair<QByteArray, QByteArray>>;

//! Minimal HTTP/1.1 test server on the loopback interface only.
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
                QObject::connect(socket, &QTcpSocket::disconnected, socket,
                                 [this, socket] {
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

    QUrl url(const QString &path = u"/manifest.json"_s) const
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
                        const QByteArray &body = {},
                        std::optional<qint64> contentLength = std::nullopt,
                        bool omitContentLength = false)
    {
        QByteArray response = "HTTP/1.1 " + QByteArray::number(status) + " "
                              + reasonPhrase(status) + "\r\n";
        for (const auto &header : headers)
            response += header.first + ": " + header.second + "\r\n";
        if (!omitContentLength) {
            const qint64 length = contentLength.value_or(body.size());
            response += "Content-Length: " + QByteArray::number(length) + "\r\n";
        }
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
        case 200:
            return "OK";
        case 201:
            return "Created";
        case 204:
            return "No Content";
        case 302:
            return "Found";
        case 400:
            return "Bad Request";
        case 401:
            return "Unauthorized";
        case 403:
            return "Forbidden";
        case 404:
            return "Not Found";
        case 409:
            return "Conflict";
        case 412:
            return "Precondition Failed";
        case 423:
            return "Locked";
        case 429:
            return "Too Many Requests";
        case 500:
            return "Internal Server Error";
        default:
            return "Status";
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

struct ManifestState
{
    bool present = false;
    QByteArray data;
    QByteArray etag;
    int etagCounter = 0;

    QByteArray nextEtag()
    {
        return "\"etag-" + QByteArray::number(++etagCounter) + "\"";
    }

    void seed(const QByteArray &bytes)
    {
        present = true;
        data = bytes;
        etag = nextEtag();
    }
};

//! Temporarily sets an unusable application proxy and restores it on scope exit.
class ProxyGuard
{
public:
    ProxyGuard()
        : m_previous(QNetworkProxy::applicationProxy())
    {
        QNetworkProxy::setApplicationProxy(
            QNetworkProxy(QNetworkProxy::Socks5Proxy, u"127.0.0.1"_s, 1));
    }

    ~ProxyGuard() { QNetworkProxy::setApplicationProxy(m_previous); }

private:
    QNetworkProxy m_previous;
};

void serveManifestState(TestHttpServer &server, ManifestState &state)
{
    server.setHandler([&state](const TestHttpServer::Request &request, QTcpSocket *socket) {
        if (request.method == "GET") {
            if (!state.present) {
                TestHttpServer::respond(socket, 404);
                return;
            }
            TestHttpServer::respond(socket, 200, { { "ETag", state.etag } }, state.data);
            return;
        }
        if (request.method != "PUT") {
            TestHttpServer::respond(socket, 500);
            return;
        }

        if (request.headers.contains("if-none-match")) {
            if (request.headers.value("if-none-match") != "*") {
                TestHttpServer::respond(socket, 400);
                return;
            }
            if (state.present) {
                TestHttpServer::respond(socket, 412);
                return;
            }
            state.seed(request.body);
            TestHttpServer::respond(socket, 201, { { "ETag", state.etag } });
            return;
        }

        if (request.headers.contains("if-match")) {
            if (!state.present) {
                TestHttpServer::respond(socket, 404);
                return;
            }
            if (request.headers.value("if-match") != state.etag) {
                TestHttpServer::respond(socket, 412);
                return;
            }
            state.data = request.body;
            state.etag = state.nextEtag();
            TestHttpServer::respond(socket, 200, { { "ETag", state.etag } });
            return;
        }

        TestHttpServer::respond(socket, 400);
    });
}

} // namespace

class TestWebDavCutover : public QObject
{
    Q_OBJECT

private:
    static CutoverSpec spec(int sourceSchema = 8, int targetSchema = 9,
                            int sourceFormat = 2, int targetFormat = 3,
                            const QString &id = u"cutover-1"_s,
                            const QStringList &devices = { u"dev-a"_s, u"dev-b"_s,
                                                           u"dev-c"_s })
    {
        CutoverSpec result;
        result.id = id;
        result.sourceSchema = sourceSchema;
        result.targetSchema = targetSchema;
        result.sourceFormat = sourceFormat;
        result.targetFormat = targetFormat;
        result.coordinatorDevice = devices.isEmpty() ? QString() : devices.first();
        result.allowedDevices = devices;
        return result;
    }

    static CutoverPolicy policy()
    {
        CutoverPolicy result;
        result.supportedTransitions = {
            { 8, 9, 2, 3 },
            { 9, 10, 3, 3 },
            { 10, 11, 3, 3 },
            { 11, 12, 3, 3 },
            { 12, 13, 3, 4 },
        };
        return result;
    }

    static QByteArray encoded(const CutoverSpec &cutoverSpec, Cutover::State state)
    {
        return CutoverManifestCodec::encode(Cutover::Manifest { cutoverSpec, state });
    }

    static WebDavCutoverManifestTransport makeTransport(TestHttpServer &server,
                                                        int timeoutMs = 5000)
    {
        return WebDavCutoverManifestTransport(server.url(), u"tester"_s,
                                              u"app-password"_s, timeoutMs);
    }

private slots:
    void readsStrongEtag()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        const QByteArray body = R"({"manifest_version":1})";
        const QByteArray etag = "\"strong-etag-1\"";
        server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
            TestHttpServer::respond(socket, 200, { { "ETag", etag } }, body);
        });

        WebDavCutoverManifestTransport transport = makeTransport(server);
        const auto result = transport.read();
        QCOMPARE(result.state, CutoverManifestTransport::ReadState::Found);
        QCOMPARE(result.data, body);
        QCOMPARE(result.revision, etag);
        QCOMPARE(server.requests().size(), 1);
        QCOMPARE(server.requests().first().method, QByteArray("GET"));
        QVERIFY(server.requests().first().headers.value("authorization").startsWith("Basic "));
    }

    void getUsesIdentityEncoding()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
            TestHttpServer::respond(socket, 200, { { "ETag", "\"identity-etag\"" } }, "{}");
        });

        WebDavCutoverManifestTransport transport = makeTransport(server);
        QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Found);
        QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Found);
        QCOMPARE(server.requests().size(), 2);
        for (const auto &request : server.requests()) {
            QCOMPARE(request.method, QByteArray("GET"));
            QCOMPARE(request.headers.value("accept-encoding"), QByteArray("identity"));
        }
    }

    void contentEncodingHandling()
    {
        const auto expect = [&](const QList<QPair<QByteArray, QByteArray>> &headers,
                                CutoverManifestTransport::ReadState expected) {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, 200, headers, "{}");
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.read().state, expected);
        };

        expect({ { "ETag", "\"identity-etag\"" }, { "Content-Encoding", "identity" } },
               CutoverManifestTransport::ReadState::Found);
        expect({ { "ETag", "\"gzip-etag\"" }, { "Content-Encoding", "gzip" } },
               CutoverManifestTransport::ReadState::Unavailable);
        expect({ { "ETag", "\"br-etag\"" }, { "Content-Encoding", "br" } },
               CutoverManifestTransport::ReadState::Unavailable);
        expect({ { "ETag", "\"combined-etag\"" }, { "Content-Encoding", "identity, gzip" } },
               CutoverManifestTransport::ReadState::Unavailable);
        expect({ { "ETag", "\"empty-etag\"" }, { "Content-Encoding", QByteArray() } },
               CutoverManifestTransport::ReadState::Unavailable);
        expect({ { "ETag", "\"double-etag\"" }, { "Content-Encoding", "identity" },
                 { "Content-Encoding", "identity" } },
               CutoverManifestTransport::ReadState::Unavailable);
    }

    void loopbackHttpUsesNoProxy()
    {
        const QNetworkProxy previous = QNetworkProxy::applicationProxy();
        {
            ProxyGuard guard;
            QVERIFY(QNetworkProxy::applicationProxy().type() == QNetworkProxy::Socks5Proxy);

            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, 200, { { "ETag", "\"proxy-etag\"" } }, "{}");
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.proxy().type(), QNetworkProxy::NoProxy);
            const auto result = transport.read();
            QCOMPARE(result.state, CutoverManifestTransport::ReadState::Found);
            QCOMPARE(result.revision, QByteArray("\"proxy-etag\""));

            WebDavCutoverManifestTransport secure(
                QUrl(u"https://example.org/manifest.json"_s), u"tester"_s,
                u"app-password"_s, 50);
            QCOMPARE(secure.proxy().type(), QNetworkProxy::DefaultProxy);
        }

        QVERIFY(QNetworkProxy::applicationProxy().type() == previous.type());
        QCOMPARE(QNetworkProxy::applicationProxy().hostName(), previous.hostName());
        QCOMPARE(QNetworkProxy::applicationProxy().port(), previous.port());
    }

    void rejectsMissingWeakAndInvalidEtags()
    {
        const auto expectUnavailable = [&](const QByteArray &etag, bool includeEtag) {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
                Headers headers;
                if (includeEtag)
                    headers.append({ "ETag", etag });
                TestHttpServer::respond(socket, 200, headers, "{}");
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            const auto result = transport.read();
            QCOMPARE(result.state, CutoverManifestTransport::ReadState::Unavailable);
        };

        expectUnavailable({}, false);
        expectUnavailable("W/\"weak\"", true);
        expectUnavailable("w/\"weak\"", true);
        expectUnavailable("not-an-etag", true);
        expectUnavailable("\"\"", true);
        expectUnavailable("\"etag-gzip\"", true);
    }

    void distinguishesMissingFromHttpFailures()
    {
        for (const int status : { 404, 401, 403, 500 }) {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([status](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, status);
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            const auto result = transport.read();
            if (status == 404)
                QCOMPARE(result.state, CutoverManifestTransport::ReadState::Missing);
            else
                QCOMPARE(result.state, CutoverManifestTransport::ReadState::Unavailable);
            QVERIFY(!result.error.contains(u"app-password"_s));
            QCOMPARE(server.requests().size(), 1);
        }
    }

    void capsGetResponseBody()
    {
        const QByteArray etag = "\"etag-big\"";
        const QByteArray oversized(CutoverManifestCodec::MaxBytes + 1, 'x');

        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, 200, { { "ETag", etag } }, oversized);
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
        }
        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, 200, { { "ETag", etag } }, {},
                                         qint64(CutoverManifestCodec::MaxBytes + 1));
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
        }
    }

    void handlesContentLengthEdgeCases()
    {
        const QByteArray etag = "\"etag-length\"";

        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, 200, { { "ETag", etag } }, "{}",
                                        std::nullopt, true);
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            const auto result = transport.read();
            QCOMPARE(result.state, CutoverManifestTransport::ReadState::Found);
            QCOMPARE(result.data, QByteArray("{}"));
        }
        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, 200, { { "ETag", etag } }, "{}", qint64(100));
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
        }
        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([](const TestHttpServer::Request &, QTcpSocket *socket) {
                socket->write("HTTP/1.1 200 OK\r\nETag: \"etag-length\"\r\n"
                              "Content-Length: abc\r\nConnection: close\r\n\r\n{}");
                socket->disconnectFromHost();
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
        }
        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([](const TestHttpServer::Request &, QTcpSocket *socket) {
                socket->write("HTTP/1.1 200 OK\r\nETag: \"etag-partial\"\r\n"
                              "Connection: close\r\n\r\n{\"a\":");
                socket->abort();
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
        }
    }

    void createsOnlyIfAbsent()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        serveManifestState(server, state);

        WebDavCutoverManifestTransport transport = makeTransport(server);
        const QByteArray first = encoded(spec(), Cutover::State::Prepared);
        QCOMPARE(transport.createIfAbsent(first).state,
                 CutoverManifestTransport::WriteState::Written);
        QCOMPARE(server.requests().size(), 1);
        const auto &request = server.requests().first();
        QCOMPARE(request.method, QByteArray("PUT"));
        QCOMPARE(request.headers.value("if-none-match"), QByteArray("*"));
        QVERIFY(!request.headers.contains("if-match"));
        QCOMPARE(request.body, first);
        QCOMPARE(state.data, first);

        const QByteArray second = encoded(spec(9, 10, 3, 3, u"cutover-2"_s),
                                          Cutover::State::Prepared);
        QCOMPARE(transport.createIfAbsent(second).state,
                 CutoverManifestTransport::WriteState::Conflict);
        QCOMPARE(server.requests().size(), 2);
        QCOMPARE(state.data, first);
    }

    void createStatusMapping()
    {
        const auto expect = [&](int status, CutoverManifestTransport::WriteState expected) {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([status](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, status);
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.createIfAbsent("{}").state, expected);
            QCOMPARE(server.requests().size(), 1);
        };

        expect(200, CutoverManifestTransport::WriteState::Written);
        expect(201, CutoverManifestTransport::WriteState::Written);
        expect(204, CutoverManifestTransport::WriteState::Written);
        expect(412, CutoverManifestTransport::WriteState::Conflict);
        for (const int status : { 202, 302, 401, 403, 404, 409, 423, 429, 500 })
            expect(status, CutoverManifestTransport::WriteState::Unavailable);
    }

    void replacesWithExactRevision()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        serveManifestState(server, state);
        const CutoverSpec candidate = spec();
        state.seed(encoded(candidate, Cutover::State::Prepared));
        const QByteArray revision = state.etag;

        WebDavCutoverManifestTransport transport = makeTransport(server);
        const QByteArray committed = encoded(candidate, Cutover::State::Committed);
        QCOMPARE(transport.replaceIfRevision(committed, revision).state,
                 CutoverManifestTransport::WriteState::Written);
        QCOMPARE(server.requests().size(), 1);
        const auto &request = server.requests().first();
        QCOMPARE(request.method, QByteArray("PUT"));
        QCOMPARE(request.headers.value("if-match"), revision);
        QVERIFY(!request.headers.contains("if-none-match"));
        QCOMPARE(request.body, committed);
        QCOMPARE(state.data, committed);

        QCOMPARE(transport.replaceIfRevision(committed, revision).state,
                 CutoverManifestTransport::WriteState::Conflict);
        QCOMPARE(server.requests().size(), 2);
        QCOMPARE(state.data, committed);
    }

    void replaceRejectsInvalidRevisionBeforeNetwork()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        WebDavCutoverManifestTransport transport = makeTransport(server);
        const QByteArray data = "{}";

        for (const QByteArray &revision :
             { QByteArray(), QByteArray("W/\"weak\""), QByteArray("not-an-etag"),
               QByteArray("\"\"") }) {
            QCOMPARE(transport.replaceIfRevision(data, revision).state,
                     CutoverManifestTransport::WriteState::Unavailable);
        }
        QVERIFY(server.requests().isEmpty());

        QCOMPARE(transport.replaceIfRevision(QByteArray(CutoverManifestCodec::MaxBytes + 1, 'x'),
                                             "\"valid-etag\"")
                     .state,
                 CutoverManifestTransport::WriteState::Unavailable);
        QVERIFY(server.requests().isEmpty());
    }

    void rejectsOversizedUploadsBeforeNetwork()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        WebDavCutoverManifestTransport transport = makeTransport(server);
        const QByteArray oversized(CutoverManifestCodec::MaxBytes + 1, 'x');

        QCOMPARE(transport.createIfAbsent(oversized).state,
                 CutoverManifestTransport::WriteState::Unavailable);
        QCOMPARE(transport.replaceIfRevision(oversized, "\"valid-etag\"").state,
                 CutoverManifestTransport::WriteState::Unavailable);
        QVERIFY(server.requests().isEmpty());
    }

    void replaceStatusMapping()
    {
        const auto expect = [&](int status, CutoverManifestTransport::WriteState expected) {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([status](const TestHttpServer::Request &, QTcpSocket *socket) {
                TestHttpServer::respond(socket, status);
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.replaceIfRevision("{}", "\"rev-1\"").state, expected);
            QCOMPARE(server.requests().size(), 1);
        };

        expect(200, CutoverManifestTransport::WriteState::Written);
        expect(204, CutoverManifestTransport::WriteState::Written);
        expect(412, CutoverManifestTransport::WriteState::Conflict);
        expect(404, CutoverManifestTransport::WriteState::Conflict);
        for (const int status : { 201, 202, 302, 401, 403, 409, 423, 429, 500 })
            expect(status, CutoverManifestTransport::WriteState::Unavailable);
    }

    void timeoutsAndConnectionAborts()
    {
        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([](const TestHttpServer::Request &, QTcpSocket *) {});
            WebDavCutoverManifestTransport transport = makeTransport(server, 1000);
            QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
            QCOMPARE(server.requests().size(), 1);
        }
        {
            TestHttpServer server;
            QVERIFY(server.isListening());
            server.setHandler([](const TestHttpServer::Request &, QTcpSocket *socket) {
                socket->abort();
            });
            WebDavCutoverManifestTransport transport = makeTransport(server);
            QCOMPARE(transport.createIfAbsent("{}").state,
                     CutoverManifestTransport::WriteState::Unavailable);
            QCOMPARE(server.requests().size(), 1);
        }
    }

    void absoluteTimeoutCoversWholeRequest()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        server.setHandler([](const TestHttpServer::Request &, QTcpSocket *socket) {
            socket->write("HTTP/1.1 200 OK\r\nETag: \"slow-etag\"\r\n"
                          "Content-Length: 2000\r\nConnection: close\r\n\r\n");
            auto sent = std::make_shared<int>(0);
            auto *timer = new QTimer(socket);
            timer->setInterval(20);
            QObject::connect(timer, &QTimer::timeout, socket, [socket, timer, sent] {
                if (*sent >= 100) {
                    timer->stop();
                    socket->disconnectFromHost();
                    return;
                }
                socket->write(QByteArray(20, 'x'));
                ++*sent;
            });
            timer->start();
        });

        // The server keeps sending small chunks for about two seconds. The
        // transfer timeout alone would keep being reset; the absolute deadline
        // must abort the whole request.
        WebDavCutoverManifestTransport transport = makeTransport(server, 500);
        QCOMPARE(transport.read().state, CutoverManifestTransport::ReadState::Unavailable);
        QCOMPARE(server.requests().size(), 1);
    }

    void lostWriteResponseAfterApply()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        server.setHandler([&](const TestHttpServer::Request &request, QTcpSocket *socket) {
            if (request.method == "PUT" && request.headers.value("if-none-match") == "*") {
                state.seed(request.body);
                socket->abort();
                return;
            }
            if (request.method == "GET" && state.present) {
                TestHttpServer::respond(socket, 200, { { "ETag", state.etag } }, state.data);
                return;
            }
            TestHttpServer::respond(socket, 500);
        });

        WebDavCutoverManifestTransport transport = makeTransport(server);
        const QByteArray data = encoded(spec(), Cutover::State::Prepared);
        QCOMPARE(transport.createIfAbsent(data).state,
                 CutoverManifestTransport::WriteState::Unavailable);
        QCOMPARE(server.requests().size(), 1);
        QVERIFY(state.present);
        QCOMPARE(state.data, data);

        const auto read = transport.read();
        QCOMPARE(read.state, CutoverManifestTransport::ReadState::Found);
        QCOMPARE(read.data, data);
    }

    void doesNotFollowRedirectsOrLeakCredentials()
    {
        TestHttpServer target;
        QVERIFY(target.isListening());
        target.setHandler([](const TestHttpServer::Request &, QTcpSocket *socket) {
            TestHttpServer::respond(socket, 500);
        });

        TestHttpServer redirecting;
        QVERIFY(redirecting.isListening());
        redirecting.setHandler([&](const TestHttpServer::Request &, QTcpSocket *socket) {
            TestHttpServer::respond(socket, 302,
                                    { { "Location", target.url().toString().toUtf8() } });
        });

        WebDavCutoverManifestTransport transport = makeTransport(redirecting);
        QCOMPARE(transport.createIfAbsent("{}").state,
                 CutoverManifestTransport::WriteState::Unavailable);
        QCOMPARE(redirecting.requests().size(), 1);
        QVERIFY(target.requests().isEmpty());
    }

    void refusesPlainHttpOutsideLoopback()
    {
        WebDavCutoverManifestTransport transport(QUrl(u"http://192.0.2.1/manifest.json"_s),
                                                 u"tester"_s, u"app-password"_s, 50);
        const auto plain = transport.read();
        QCOMPARE(plain.state, CutoverManifestTransport::ReadState::Unavailable);
        QVERIFY(plain.error.contains(u"loopback"_s, Qt::CaseInsensitive));
        QCOMPARE(transport.createIfAbsent("{}").state,
                 CutoverManifestTransport::WriteState::Unavailable);
        QCOMPARE(transport.replaceIfRevision("{}", "\"rev-1\"").state,
                 CutoverManifestTransport::WriteState::Unavailable);

        WebDavCutoverManifestTransport hostname(QUrl(u"http://localhost/manifest.json"_s),
                                                u"tester"_s, u"app-password"_s, 50);
        const auto hostnameResult = hostname.read();
        QCOMPARE(hostnameResult.state, CutoverManifestTransport::ReadState::Unavailable);
        QVERIFY(hostnameResult.error.contains(u"loopback"_s, Qt::CaseInsensitive));

        WebDavCutoverManifestTransport userInfo(
            QUrl(u"http://tester:app-password@127.0.0.1/manifest.json"_s),
            u"tester"_s, u"app-password"_s, 50);
        const auto credentialsInUrl = userInfo.read();
        QCOMPARE(credentialsInUrl.state, CutoverManifestTransport::ReadState::Unavailable);
        QVERIFY(credentialsInUrl.error.contains(u"invalid"_s, Qt::CaseInsensitive));
    }

    void everyPutCarriesAPrecondition()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        serveManifestState(server, state);
        WebDavCutoverManifestTransport transport = makeTransport(server);
        const CutoverSpec candidate = spec();

        QCOMPARE(transport.createIfAbsent(encoded(candidate, Cutover::State::Prepared)).state,
                 CutoverManifestTransport::WriteState::Written);
        const auto read = transport.read();
        QCOMPARE(read.state, CutoverManifestTransport::ReadState::Found);
        QCOMPARE(transport.replaceIfRevision(encoded(candidate, Cutover::State::Committed),
                                             read.revision)
                     .state,
                 CutoverManifestTransport::WriteState::Written);

        for (const auto &request : server.requests()) {
            if (request.method != "PUT")
                continue;
            const bool hasCreate = request.headers.contains("if-none-match");
            const bool hasReplace = request.headers.contains("if-match");
            QVERIFY(hasCreate != hasReplace);
            if (hasCreate)
                QCOMPARE(request.headers.value("if-none-match"), QByteArray("*"));
        }
    }

    void integrationCreatesAndCommits()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        serveManifestState(server, state);
        WebDavCutoverManifestTransport transport = makeTransport(server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const CutoverSpec candidate = spec();

        const auto prepared = coordinator.prepare(candidate);
        QCOMPARE(prepared.outcome, CutoverManifestCoordinator::Outcome::Prepared);
        QVERIFY(prepared.wrote);
        const auto committed = coordinator.commit(candidate);
        QCOMPARE(committed.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(committed.wrote);

        const auto decoded = CutoverManifestCodec::decode(state.data, policy());
        QVERIFY(decoded.loaded());
        QCOMPARE(decoded.manifest.state, Cutover::State::Committed);

        const int requestsAfterCommit = server.requests().size();
        QCOMPARE(coordinator.prepare(candidate).outcome,
                 CutoverManifestCoordinator::Outcome::Committed);
        QCOMPARE(coordinator.commit(candidate).outcome,
                 CutoverManifestCoordinator::Outcome::Committed);
        QCOMPARE(server.requests().size(), requestsAfterCommit + 2);
        for (int i = requestsAfterCommit; i < server.requests().size(); ++i)
            QCOMPARE(server.requests().at(i).method, QByteArray("GET"));
    }

    void integrationCreateRaceKeepsSingleWinner()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        const CutoverSpec otherSpec =
            spec(8, 9, 2, 3, u"cutover-other"_s, { u"dev-a"_s, u"dev-b"_s });
        const QByteArray other = encoded(otherSpec, Cutover::State::Prepared);
        server.setHandler([&](const TestHttpServer::Request &request, QTcpSocket *socket) {
            if (request.method == "GET") {
                if (!state.present) {
                    TestHttpServer::respond(socket, 404);
                    return;
                }
                TestHttpServer::respond(socket, 200, { { "ETag", state.etag } }, state.data);
                return;
            }
            if (request.method == "PUT" && request.headers.value("if-none-match") == "*") {
                state.seed(other);
                TestHttpServer::respond(socket, 412);
                return;
            }
            TestHttpServer::respond(socket, 500);
        });

        WebDavCutoverManifestTransport transport = makeTransport(server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const auto result = coordinator.prepare(spec());
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Conflict);
        QVERIFY(!result.wrote);
        QCOMPARE(state.data, other);
        QCOMPARE(server.requests().size(), 3);
        QCOMPARE(server.requests().at(1).method, QByteArray("PUT"));
        QCOMPARE(server.requests().at(1).headers.value("if-none-match"), QByteArray("*"));
    }

    void integrationCommitRaceUsesReadBack()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        const CutoverSpec candidate = spec();
        state.seed(encoded(candidate, Cutover::State::Prepared));
        const QByteArray committed = encoded(candidate, Cutover::State::Committed);
        server.setHandler([&](const TestHttpServer::Request &request, QTcpSocket *socket) {
            if (request.method == "GET") {
                if (!state.present) {
                    TestHttpServer::respond(socket, 404);
                    return;
                }
                TestHttpServer::respond(socket, 200, { { "ETag", state.etag } }, state.data);
                return;
            }
            if (request.method == "PUT" && request.headers.contains("if-match")) {
                state.data = committed;
                state.etag = state.nextEtag();
                TestHttpServer::respond(socket, 412);
                return;
            }
            TestHttpServer::respond(socket, 500);
        });

        WebDavCutoverManifestTransport transport = makeTransport(server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!result.wrote);
        QCOMPARE(state.data, committed);
        QCOMPARE(server.requests().size(), 3);
        QCOMPARE(server.requests().at(1).method, QByteArray("PUT"));
        QVERIFY(server.requests().at(1).headers.contains("if-match"));
    }

    void integrationLostCommitResponseUsesReadBack()
    {
        TestHttpServer server;
        QVERIFY(server.isListening());
        ManifestState state;
        const CutoverSpec candidate = spec();
        state.seed(encoded(candidate, Cutover::State::Prepared));
        const QByteArray committed = encoded(candidate, Cutover::State::Committed);
        server.setHandler([&](const TestHttpServer::Request &request, QTcpSocket *socket) {
            if (request.method == "GET") {
                if (!state.present) {
                    TestHttpServer::respond(socket, 404);
                    return;
                }
                TestHttpServer::respond(socket, 200, { { "ETag", state.etag } }, state.data);
                return;
            }
            if (request.method == "PUT" && request.headers.contains("if-match")) {
                state.data = committed;
                state.etag = state.nextEtag();
                socket->abort();
                return;
            }
            TestHttpServer::respond(socket, 500);
        });

        WebDavCutoverManifestTransport transport = makeTransport(server);
        CutoverManifestCoordinator coordinator(&transport, policy());
        const auto result = coordinator.commit(candidate);
        QCOMPARE(result.outcome, CutoverManifestCoordinator::Outcome::Committed);
        QVERIFY(!result.wrote);
        QCOMPARE(state.data, committed);
        QCOMPARE(server.requests().size(), 3);
        int putCount = 0;
        for (const auto &request : server.requests())
            if (request.method == "PUT")
                ++putCount;
        QCOMPARE(putCount, 1);
    }
};

QTEST_GUILESS_MAIN(TestWebDavCutover)

#include "tst_webdav_cutover.moc"
