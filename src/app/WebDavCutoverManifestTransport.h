// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include "CutoverManifestTransport.h"

#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QString>
#include <QUrl>

/*!
    Conditional WebDAV transport for exactly one cutover manifest resource.

    The calls block and must be used from the sync worker thread. The adapter
    only performs the requested conditional request and never retries, never
    falls back to an unconditional PUT and never follows redirects. It is not
    wired into FolderSync, WifiSession, SyncController or the UI.

    Plain HTTP is accepted only for loopback addresses so the synthetic tests
    can run without TLS. Production use requires HTTPS.
*/
class WebDavCutoverManifestTransport : public Qupil::CutoverManifestTransport
{
public:
    WebDavCutoverManifestTransport(QUrl resourceUrl, QString loginName, QString appPassword,
                                   int timeoutMs = 60000);

    ReadResult read() override;
    WriteResult createIfAbsent(const QByteArray &data) override;
    WriteResult replaceIfRevision(const QByteArray &data, const QByteArray &revision) override;

    //! Effective per-manager proxy; NoProxy for loopback HTTP, otherwise default.
    QNetworkProxy proxy() const { return m_network.proxy(); }

private:
    struct Response
    {
        int status = 0;
        QByteArray body;
        QByteArray etag;
        QByteArray contentEncoding;
        int contentEncodingCount = 0;
        bool tooLarge = false;
        bool lengthMismatch = false;
        QNetworkReply::NetworkError networkError = QNetworkReply::NoError;
        QString networkErrorString;
        QString error;
    };

    Response send(const QByteArray &verb, const QByteArray &body,
                  const QByteArray &ifNoneMatch, const QByteArray &ifMatch);

    QNetworkAccessManager m_network;
    QUrl m_url;
    QByteArray m_auth;
    int m_timeoutMs = 60000;
    QString m_configurationError;
};
