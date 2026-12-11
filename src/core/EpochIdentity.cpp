// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "EpochIdentity.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QUuid>

#include <algorithm>

#include "Crypto.h"

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

constexpr int EnvelopeVersion = 1;

QByteArray base64(const QByteArray &data)
{
    return data.toBase64();
}

QByteArray fromBase64(const QJsonValue &value)
{
    if (!value.isString())
        return {};
    return QByteArray::fromBase64(value.toString().toLatin1());
}

bool fail(QString *error, const QString &text)
{
    if (error)
        *error = text;
    return false;
}

} // namespace

EpochIdentity EpochIdentity::generate(const QString &deviceId)
{
    EpochIdentity identity;
    identity.deviceId = deviceId.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : deviceId;
    const Crypto::SigningKeyPair pair = Crypto::signingKeyPair();
    identity.secretKey = pair.secretKey;
    identity.publicKey = pair.publicKey;
    return identity;
}

EpochIdentity EpochIdentity::fromSecret(const QString &deviceId, const QByteArray &secretKey)
{
    EpochIdentity identity;
    identity.deviceId = deviceId;
    identity.secretKey = secretKey;
    identity.publicKey = Crypto::signingPublicKey(secretKey);
    return identity;
}

bool EpochIdentity::isValid() const
{
    return !deviceId.isEmpty() && publicKey.size() == Crypto::KeySize && secretKey.size() == 64;
}

QStringList EpochIdentity::normalizedCapabilities(const QStringList &capabilities)
{
    QStringList out;
    for (const QString &capability : capabilities) {
        const QString clean = capability.trimmed();
        if (!clean.isEmpty() && !out.contains(clean))
            out << clean;
    }
    std::sort(out.begin(), out.end());
    return out;
}

QStringList EpochIdentity::normalizedCapabilities() const
{
    return normalizedCapabilities(capabilities);
}

QByteArray EpochIdentity::canonicalBody(const QJsonObject &body)
{
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

QByteArray EpochIdentity::bodyHash(const QJsonObject &body)
{
    return Crypto::hash(canonicalBody(body), 32);
}

QByteArray EpochIdentity::signBody(const QJsonObject &body, QString *error) const
{
    if (!isValid()) {
        fail(error, u"the epoch identity is incomplete"_s);
        return {};
    }
    if (body.value(u"device"_s).toString() != deviceId || fromBase64(body.value(u"publicKey"_s)) != publicKey) {
        fail(error, u"the signed body does not belong to this identity"_s);
        return {};
    }
    const QByteArray signature = Crypto::sign(secretKey, canonicalBody(body));
    if (signature.size() != 64) {
        fail(error, u"the epoch document could not be signed"_s);
        return {};
    }
    const QJsonObject envelope {
        { u"v"_s, EnvelopeVersion },
        { u"body"_s, body },
        { u"signature"_s, QString::fromLatin1(base64(signature)) },
    };
    return QJsonDocument(envelope).toJson(QJsonDocument::Compact);
}

std::optional<QJsonObject> EpochIdentity::verifyDocument(const QByteArray &document, QString *error)
{
    if (document.isEmpty() || document.size() > MaxDocumentSize) {
        fail(error, u"the epoch document has an invalid size"_s);
        return std::nullopt;
    }
    QJsonParseError parseError;
    const QJsonDocument parsed = QJsonDocument::fromJson(document, &parseError);
    if (parseError.error != QJsonParseError::NoError || !parsed.isObject()) {
        fail(error, u"the epoch document is not valid JSON"_s);
        return std::nullopt;
    }
    const QJsonObject envelope = parsed.object();
    if (envelope.value(u"v"_s).toInt() != EnvelopeVersion || !envelope.value(u"body"_s).isObject()) {
        fail(error, u"the epoch document has an unsupported envelope"_s);
        return std::nullopt;
    }
    const QJsonObject body = envelope.value(u"body"_s).toObject();
    const QByteArray publicKey = fromBase64(body.value(u"publicKey"_s));
    const QByteArray signature = fromBase64(envelope.value(u"signature"_s));
    if (body.value(u"device"_s).toString().isEmpty() || publicKey.size() != Crypto::KeySize
        || signature.size() != 64) {
        fail(error, u"the epoch document has no usable signer"_s);
        return std::nullopt;
    }
    if (!Crypto::verify(publicKey, canonicalBody(body), signature)) {
        fail(error, u"the epoch document signature is invalid"_s);
        return std::nullopt;
    }
    return body;
}

bool EpochIdentity::save(const QString &path, QString *error) const
{
    if (!isValid()) {
        fail(error, u"the epoch identity is incomplete"_s);
        return false;
    }
    const QJsonObject object {
        { u"v"_s, EnvelopeVersion },
        { u"device"_s, deviceId },
        { u"secret"_s, QString::fromLatin1(secretKey.toBase64()) },
        { u"publicKey"_s, QString::fromLatin1(publicKey.toBase64()) },
        { u"app"_s, appVersion },
        { u"schema"_s, schemaVersion },
        { u"caps"_s, QJsonArray::fromStringList(normalizedCapabilities()) },
    };
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        fail(error, file.errorString());
        return false;
    }
    const QByteArray data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (file.write(data) != data.size() || !file.commit()) {
        fail(error, file.errorString());
        return false;
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
    return true;
}

std::optional<EpochIdentity> EpochIdentity::load(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.exists()) {
        fail(error, u"the epoch identity does not exist"_s);
        return std::nullopt;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        fail(error, file.errorString());
        return std::nullopt;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != EnvelopeVersion) {
        fail(error, u"the epoch identity is malformed"_s);
        return std::nullopt;
    }
    const QJsonObject object = document.object();
    const QByteArray secret = fromBase64(object.value(u"secret"_s));
    const QByteArray publicKey = fromBase64(object.value(u"publicKey"_s));
    EpochIdentity identity = fromSecret(object.value(u"device"_s).toString(), secret);
    if (!identity.isValid() || identity.publicKey != publicKey) {
        fail(error, u"the epoch identity has no matching key pair"_s);
        return std::nullopt;
    }
    identity.appVersion = object.value(u"app"_s).toString();
    identity.schemaVersion = object.value(u"schema"_s).toInt();
    for (const QJsonValue &value : object.value(u"caps"_s).toArray())
        if (value.isString())
            identity.capabilities << value.toString();
    identity.capabilities = normalizedCapabilities(identity.capabilities);
    return identity;
}

EpochIdentity EpochIdentity::loadOrCreate(const QString &path, const QString &deviceId, QString *error)
{
    if (QFile::exists(path)) {
        const auto loaded = load(path, error);
        if (!loaded)
            return {};
        if (loaded->deviceId != deviceId) {
            fail(error, u"the epoch identity belongs to another local database"_s);
            return {};
        }
        return *loaded;
    }
    if (deviceId.isEmpty()) {
        fail(error, u"the local database has no device id"_s);
        return {};
    }
    EpochIdentity identity = generate(deviceId);
    if (!identity.save(path, error))
        return {};
    return identity;
}

} // namespace Qupil
