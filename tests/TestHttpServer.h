// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QPair>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

#include <functional>
#include <optional>
#include <utility>

namespace QupilTest {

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

    QUrl url(const QString &path = QStringLiteral("/manifest.json")) const
    {
        QUrl result;
        result.setScheme(QStringLiteral("http"));
        result.setHost(QStringLiteral("127.0.0.1"));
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
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 207: return "Multi-Status";
        case 302: return "Found";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 412: return "Precondition Failed";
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

} // namespace QupilTest
