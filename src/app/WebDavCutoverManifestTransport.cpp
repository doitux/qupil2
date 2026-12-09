// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "WebDavCutoverManifestTransport.h"

#include "CutoverManifestCodec.h"

#include <QEventLoop>
#include <QHostAddress>
#include <QIODevice>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QVariant>

#include <cstring>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr qint64 kMaxResponseBytes = Qupil::CutoverManifestCodec::MaxBytes;

/*!
    A sequential upload device makes the PUT body non-replayable for Qt's HTTP
    stack. Without this, QNetworkAccessManager may resend an idempotent PUT
    after a lost connection, which would violate the transport contract's
    no-automatic-retry rule. A resend attempt becomes an error instead.
*/
class OneShotUploadDevice : public QIODevice
{
public:
    explicit OneShotUploadDevice(QByteArray data)
        : m_data(std::move(data))
    {
        open(QIODevice::ReadOnly);
    }

    bool isSequential() const override { return true; }
    bool seek(qint64) override { return false; }
    qint64 size() const override { return m_data.size(); }
    qint64 bytesAvailable() const override
    {
        return m_data.size() - m_offset + QIODevice::bytesAvailable();
    }

protected:
    qint64 readData(char *data, qint64 maxSize) override
    {
        const qint64 remaining = m_data.size() - m_offset;
        if (remaining <= 0)
            return 0;
        const qint64 count = qMin(maxSize, remaining);
        std::memcpy(data, m_data.constData() + m_offset, static_cast<size_t>(count));
        m_offset += count;
        return count;
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    QByteArray m_data;
    qint64 m_offset = 0;
};

bool isStrongRevision(const QByteArray &revision)
{
    if (revision.size() < 3)
        return false;
    if (revision.startsWith("W/") || revision.startsWith("w/"))
        return false;
    if (revision.front() != '"' || revision.back() != '"')
        return false;
    for (int i = 1; i < revision.size() - 1; ++i) {
        const unsigned char c = static_cast<unsigned char>(revision.at(i));
        if (c == '"' || c < 0x21 || c == 0x7f)
            return false;
    }
    return true;
}

QString statusError(const QByteArray &method, const QUrl &url, int status)
{
    return u"%1 %2: HTTP %3"_s.arg(QString::fromLatin1(method), url.path()).arg(status);
}

} // namespace

WebDavCutoverManifestTransport::WebDavCutoverManifestTransport(QUrl resourceUrl,
                                                               QString loginName,
                                                               QString appPassword, int timeoutMs)
    : m_url(std::move(resourceUrl))
    , m_auth(QByteArray("Basic ")
             + (loginName + QLatin1Char(':') + appPassword).toUtf8().toBase64())
    , m_timeoutMs(timeoutMs > 0 ? timeoutMs : 60000)
{
    if (!m_url.isValid() || m_url.host().isEmpty() || m_url.path().isEmpty()
        || !m_url.userInfo().isEmpty()) {
        m_configurationError = u"The cutover manifest URL is invalid."_s;
        return;
    }

    const QString scheme = m_url.scheme();
    if (scheme == u"https"_s)
        return;
    if (scheme != u"http"_s) {
        m_configurationError = u"The cutover manifest URL must use HTTPS."_s;
        return;
    }

    QHostAddress address;
    if (!address.setAddress(m_url.host()) || !address.isLoopback()) {
        m_configurationError =
            u"Plain HTTP is only allowed for numeric loopback addresses."_s;
        return;
    }
    // Local plain-HTTP tests must not be routed through a configured proxy.
    // This is per manager, not a global proxy change. HTTPS keeps the normal
    // application proxy configuration.
    m_network.setProxy(QNetworkProxy::NoProxy);
}

WebDavCutoverManifestTransport::ReadResult WebDavCutoverManifestTransport::read()
{
    ReadResult result;
    const Response response = send("GET", {}, {}, {});
    if (!m_configurationError.isEmpty()) {
        result.state = ReadState::Unavailable;
        result.error = m_configurationError;
        return result;
    }
    if (response.tooLarge || response.lengthMismatch) {
        result.state = ReadState::Unavailable;
        result.error = response.error;
        return result;
    }
    if (response.status == 404) {
        result.state = ReadState::Missing;
        return result;
    }
    if (response.status != 200) {
        result.state = ReadState::Unavailable;
        result.error = response.error.isEmpty()
                           ? statusError("GET", m_url, response.status)
                           : response.error;
        return result;
    }
    if (response.networkError != QNetworkReply::NoError) {
        result.state = ReadState::Unavailable;
        result.error = response.networkErrorString;
        return result;
    }
    if (!response.error.isEmpty()) {
        result.state = ReadState::Unavailable;
        result.error = response.error;
        return result;
    }
    if (response.contentEncodingCount > 0) {
        const QByteArray encoding = response.contentEncoding.trimmed().toLower();
        if (response.contentEncodingCount != 1 || encoding != "identity") {
            result.state = ReadState::Unavailable;
            result.error = u"The server returned an unsupported or ambiguous content encoding."_s;
            return result;
        }
    }
    if (response.etag.toLower().contains("-gzip")) {
        result.state = ReadState::Unavailable;
        result.error = u"The server returned a compression-suffixed ETag."_s;
        return result;
    }
    if (!isStrongRevision(response.etag)) {
        result.state = ReadState::Unavailable;
        result.error = u"The server returned no valid strong ETag."_s;
        return result;
    }

    result.state = ReadState::Found;
    result.data = response.body;
    result.revision = response.etag;
    return result;
}

WebDavCutoverManifestTransport::WriteResult
WebDavCutoverManifestTransport::createIfAbsent(const QByteArray &data)
{
    WriteResult result;
    if (!m_configurationError.isEmpty()) {
        result.state = WriteState::Unavailable;
        result.error = m_configurationError;
        return result;
    }
    if (data.size() > kMaxResponseBytes) {
        result.state = WriteState::Unavailable;
        result.error = u"The cutover manifest is too large to upload."_s;
        return result;
    }

    const Response response = send("PUT", data, "*", {});
    if (response.tooLarge || response.lengthMismatch) {
        result.state = WriteState::Unavailable;
        result.error = response.error;
        return result;
    }
    if (response.status == 200 || response.status == 201 || response.status == 204) {
        if (response.networkError != QNetworkReply::NoError) {
            result.state = WriteState::Unavailable;
            result.error = response.networkErrorString;
            return result;
        }
        result.state = WriteState::Written;
        return result;
    }
    if (response.status == 412) {
        result.state = WriteState::Conflict;
        return result;
    }

    result.state = WriteState::Unavailable;
    result.error = response.error.isEmpty()
                       ? statusError("PUT", m_url, response.status)
                       : response.error;
    return result;
}

WebDavCutoverManifestTransport::WriteResult
WebDavCutoverManifestTransport::replaceIfRevision(const QByteArray &data,
                                                  const QByteArray &revision)
{
    WriteResult result;
    if (!m_configurationError.isEmpty()) {
        result.state = WriteState::Unavailable;
        result.error = m_configurationError;
        return result;
    }
    if (!isStrongRevision(revision)) {
        result.state = WriteState::Unavailable;
        result.error = u"The cutover manifest revision is missing, weak or invalid."_s;
        return result;
    }
    if (data.size() > kMaxResponseBytes) {
        result.state = WriteState::Unavailable;
        result.error = u"The cutover manifest is too large to upload."_s;
        return result;
    }

    const Response response = send("PUT", data, {}, revision);
    if (response.tooLarge || response.lengthMismatch) {
        result.state = WriteState::Unavailable;
        result.error = response.error;
        return result;
    }
    if (response.status == 200 || response.status == 204) {
        if (response.networkError != QNetworkReply::NoError) {
            result.state = WriteState::Unavailable;
            result.error = response.networkErrorString;
            return result;
        }
        result.state = WriteState::Written;
        return result;
    }
    if (response.status == 412 || response.status == 404) {
        result.state = WriteState::Conflict;
        return result;
    }

    result.state = WriteState::Unavailable;
    result.error = response.error.isEmpty()
                       ? statusError("PUT", m_url, response.status)
                       : response.error;
    return result;
}

WebDavCutoverManifestTransport::Response
WebDavCutoverManifestTransport::send(const QByteArray &verb, const QByteArray &body,
                                     const QByteArray &ifNoneMatch,
                                     const QByteArray &ifMatch)
{
    Response response;
    if (!m_configurationError.isEmpty()) {
        response.error = m_configurationError;
        return response;
    }
    if (verb != "GET" && verb != "PUT") {
        response.error = u"Unsupported cutover manifest request."_s;
        return response;
    }
    if (!ifNoneMatch.isEmpty() && !ifMatch.isEmpty()) {
        response.error = u"Conflicting cutover manifest preconditions."_s;
        return response;
    }

    QNetworkRequest request(m_url);
    request.setRawHeader("Authorization", m_auth);
    request.setRawHeader("User-Agent", "Qupil");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);
    // Force HTTP/1.1: the sequential upload device prevents automatic PUT
    // resends in Qt's HTTP/1.1 stack. HTTP/2 stream retries would bypass it.
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    request.setTransferTimeout(m_timeoutMs);
    if (!ifNoneMatch.isEmpty())
        request.setRawHeader("If-None-Match", ifNoneMatch);
    if (!ifMatch.isEmpty())
        request.setRawHeader("If-Match", ifMatch);
    if (verb == "PUT") {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    } else {
        request.setRawHeader("Accept", "application/json");
        // Conditional writes must use the canonical representation's ETag,
        // not a gzip/deflate representation's ETag with a compression suffix.
        request.setRawHeader("Accept-Encoding", "identity");
    }

    QNetworkReply *reply = nullptr;
    if (verb == "GET") {
        reply = m_network.get(request);
    } else {
        auto *upload = new OneShotUploadDevice(body);
        request.setAttribute(QNetworkRequest::DoNotBufferUploadDataAttribute, true);
        request.setHeader(QNetworkRequest::ContentLengthHeader,
                          QVariant::fromValue<qlonglong>(static_cast<qlonglong>(body.size())));
        reply = m_network.put(request, upload);
        // The reply must outlive this blocking call; keep the upload device
        // alive until the reply is deleted.
        upload->setParent(reply);
    }

    QEventLoop loop;
    bool absoluteTimeout = false;
    QTimer deadline;
    deadline.setSingleShot(true);
    deadline.setInterval(m_timeoutMs);
    QObject::connect(&deadline, &QTimer::timeout, reply, [&] {
        absoluteTimeout = true;
        reply->abort();
    });

    QByteArray received;
    bool tooLarge = false;
    bool tooLargeDeclared = false;
    bool lengthInvalid = false;
    bool hasDeclaredLength = false;
    qint64 declaredLength = -1;

    const auto inspectLength = [&] {
        if (hasDeclaredLength || tooLargeDeclared || lengthInvalid)
            return;
        if (!reply->hasRawHeader("Content-Length"))
            return;
        bool ok = false;
        const qint64 value = reply->rawHeader("Content-Length").trimmed().toLongLong(&ok);
        if (!ok || value < 0) {
            lengthInvalid = true;
            reply->abort();
            return;
        }
        hasDeclaredLength = true;
        declaredLength = value;
        if (declaredLength > kMaxResponseBytes) {
            tooLargeDeclared = true;
            reply->abort();
        }
    };

    const auto consume = [&] {
        inspectLength();
        if (tooLargeDeclared || lengthInvalid)
            return;
        while (reply->bytesAvailable() > 0) {
            const qint64 remaining = kMaxResponseBytes + 1 - received.size();
            if (remaining <= 0) {
                tooLarge = true;
                reply->abort();
                return;
            }
            const QByteArray chunk = reply->read(qMin<qint64>(remaining, 64 * 1024));
            if (chunk.isEmpty())
                break;
            received.append(chunk);
            if (received.size() > kMaxResponseBytes) {
                tooLarge = true;
                reply->abort();
                return;
            }
        }
    };

    QObject::connect(reply, &QNetworkReply::metaDataChanged, reply, consume);
    QObject::connect(reply, &QIODevice::readyRead, reply, consume);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    deadline.start();
    if (!reply->isFinished())
        loop.exec();
    deadline.stop();
    consume();

    response.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    response.body = received;
    response.etag = reply->rawHeader("ETag");
    for (const auto &header : reply->rawHeaderPairs()) {
        if (header.first.compare("Content-Encoding", Qt::CaseInsensitive) == 0) {
            ++response.contentEncodingCount;
            if (response.contentEncoding.isEmpty())
                response.contentEncoding = header.second;
        }
    }
    response.networkError = reply->error();
    if (response.networkError != QNetworkReply::NoError)
        response.networkErrorString = reply->errorString();
    response.tooLarge = tooLarge || tooLargeDeclared;
    response.lengthMismatch =
        lengthInvalid || (hasDeclaredLength
                          && static_cast<qint64>(received.size()) != declaredLength);

    if (absoluteTimeout) {
        response.status = 0;
        response.body.clear();
        response.etag.clear();
        response.tooLarge = false;
        response.lengthMismatch = false;
        response.networkError = QNetworkReply::TimeoutError;
        response.networkErrorString =
            u"The cutover manifest request exceeded its absolute timeout of %1 ms."_s
                .arg(m_timeoutMs);
        response.error = response.networkErrorString;
    } else if (response.tooLarge) {
        response.error = u"The cutover manifest response is too large."_s;
    } else if (response.lengthMismatch) {
        response.error = u"The cutover manifest response has an invalid length."_s;
    } else if (response.status == 0 && response.networkError != QNetworkReply::NoError) {
        response.error = response.networkErrorString;
    }

    reply->deleteLater();
    return response;
}
