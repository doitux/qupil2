// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <optional>

namespace Qupil {

/*!
    Long-term identity of one installation for signed epoch documents.

    The EdDSA secret key never leaves the device. A signed document is an
    envelope around a canonical JSON body:

        { "v": 1, "body": { "kind": …, "device": …, "publicKey": … }, "signature": "…" }

    The signature covers exactly the canonical compact JSON bytes of the body.
    Every reader therefore verifies the same bytes, independent of how the
    document travelled (Nextcloud file, Wi-Fi frame, local test pipe).
*/
struct EpochIdentity
{
    //! Upper bound for a signed epoch document; keeps a corrupt remote file
    //! from becoming an unbounded JSON parse.
    static constexpr int MaxDocumentSize = 64 * 1024;

    QString deviceId;
    QByteArray secretKey;   //!< 64 bytes, empty for a verify-only identity
    QByteArray publicKey;   //!< 32 bytes
    QString appVersion;
    int schemaVersion = 0;
    QStringList capabilities;

    //! Random identity; \a deviceId is generated when empty.
    static EpochIdentity generate(const QString &deviceId = {});
    //! Identity from a 64-byte EdDSA secret key; the public key is derived.
    static EpochIdentity fromSecret(const QString &deviceId, const QByteArray &secretKey);

    bool isValid() const;
    //! Capabilities sorted and without duplicates, as they travel and are signed.
    QStringList normalizedCapabilities() const;

    //! Signed envelope around \a body. The body must already contain kind/device/publicKey.
    QByteArray signBody(const QJsonObject &body, QString *error = nullptr) const;

    /*!
        Verifies an envelope and returns its body. Fails closed for malformed JSON,
        a wrong envelope version, a missing device/public key or a bad signature.
    */
    static std::optional<QJsonObject> verifyDocument(const QByteArray &document, QString *error = nullptr);

    //! Canonical compact JSON of a body: the exact bytes that are signed and hashed.
    static QByteArray canonicalBody(const QJsonObject &body);
    //! BLAKE2b-256 over the canonical body.
    static QByteArray bodyHash(const QJsonObject &body);

    static QStringList normalizedCapabilities(const QStringList &capabilities);

    /*!
        Local secret store for the long-term epoch identity.

        A missing file is created for \a deviceId; an existing file must belong
        to the same database device and must be readable. A damaged or foreign
        key file is never overwritten silently. The file is written with
        owner-only permissions where the platform supports them.
    */
    bool save(const QString &path, QString *error = nullptr) const;
    static std::optional<EpochIdentity> load(const QString &path, QString *error = nullptr);
    static EpochIdentity loadOrCreate(const QString &path, const QString &deviceId, QString *error = nullptr);
};

} // namespace Qupil
