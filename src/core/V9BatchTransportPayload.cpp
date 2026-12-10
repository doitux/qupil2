// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BatchTransportPayload.h"

#include "V9BatchEnvelopeCodec.h"
#include "Crypto.h"

#include <QBuffer>
#include <QDataStream>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

const QByteArray kMagic = QByteArrayLiteral("QUPILV9PAYLOAD");
const QByteArray kHashKeyContext = QByteArrayLiteral("qupil-v9-batch-transport-hash-key");
const QByteArray kAdContext = QByteArrayLiteral("qupil-v9-batch-payload-v1");
constexpr quint8 kLayoutVersion = 1;
constexpr qint64 kMaxHeaderStringBytes = 1 * 1024 * 1024;
constexpr qint64 kMaxHeaderBytes = 1 * 1024 * 1024;
constexpr qint64 kMaxPayloadBytes = 64 * 1024 * 1024;

struct Header
{
    QString groupId;
    QString historyId;
    QString baselineId;
    QByteArray contentHash;
};

bool validText(const QString &text)
{
    return !text.isEmpty() && text.trimmed() == text;
}

bool writeString(QDataStream &stream, const QString &text, QString *error)
{
    const QByteArray bytes = text.toUtf8();
    if (bytes.size() > kMaxHeaderStringBytes) {
        *error = u"A V9 payload header field is too large."_s;
        return false;
    }
    stream << quint32(bytes.size());
    if (stream.writeRawData(bytes.constData(), bytes.size()) != bytes.size()) {
        *error = u"Could not write a V9 payload header field."_s;
        return false;
    }
    return true;
}

bool readString(QDataStream &stream, QString *text, QString *error)
{
    quint32 length = 0;
    stream >> length;
    if (stream.status() != QDataStream::Ok) {
        *error = u"Could not read a V9 payload header length."_s;
        return false;
    }
    if (qint64(length) > kMaxHeaderStringBytes || qint64(length) > stream.device()->bytesAvailable()) {
        *error = u"A V9 payload header length is invalid."_s;
        return false;
    }
    QByteArray bytes(int(length), Qt::Uninitialized);
    if (stream.readRawData(bytes.data(), int(length)) != int(length)) {
        *error = u"Could not read a V9 payload header field."_s;
        return false;
    }
    *text = QString::fromUtf8(bytes);
    if (text->toUtf8() != bytes) {
        *error = u"A V9 payload header field is not valid UTF-8."_s;
        return false;
    }
    return true;
}

QByteArray buildHeader(const Header &header, QString *error)
{
    if (!validText(header.groupId) || !validText(header.historyId) || !validText(header.baselineId)
        || header.contentHash.size() != V9BatchTransportPayload::HashSize) {
        *error = u"The V9 payload header has invalid required fields."_s;
        return {};
    }
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream.writeRawData(kMagic.constData(), kMagic.size());
    stream << kLayoutVersion << quint8(V9HistoryGate::FormatVersion) << quint8(V9HistoryGate::SchemaVersion);
    if (!writeString(stream, header.groupId, error)
        || !writeString(stream, header.historyId, error)
        || !writeString(stream, header.baselineId, error)) {
        return {};
    }
    stream.writeRawData(header.contentHash.constData(), header.contentHash.size());
    if (stream.status() != QDataStream::Ok) {
        *error = u"Could not serialize the V9 payload header."_s;
        return {};
    }
    return bytes;
}

bool parseHeader(const QByteArray &bytes, Header *header, QString *error)
{
    if (bytes.size() < kMagic.size() + 3 + V9BatchTransportPayload::HashSize) {
        *error = u"The V9 payload header is too short."_s;
        return false;
    }
    QBuffer buffer;
    buffer.setData(bytes);
    buffer.open(QIODevice::ReadOnly);
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);

    QByteArray magic(kMagic.size(), Qt::Uninitialized);
    if (stream.readRawData(magic.data(), magic.size()) != magic.size() || magic != kMagic) {
        *error = u"The V9 payload magic is missing."_s;
        return false;
    }
    quint8 layout = 0;
    quint8 format = 0;
    quint8 schema = 0;
    stream >> layout >> format >> schema;
    if (stream.status() != QDataStream::Ok || layout != kLayoutVersion
        || format != V9HistoryGate::FormatVersion || schema != V9HistoryGate::SchemaVersion) {
        *error = u"The V9 payload header version is invalid."_s;
        return false;
    }
    if (!readString(stream, &header->groupId, error)
        || !readString(stream, &header->historyId, error)
        || !readString(stream, &header->baselineId, error)) {
        return false;
    }
    if (!validText(header->groupId) || !validText(header->historyId) || !validText(header->baselineId)) {
        *error = u"The V9 payload header has invalid group, history or baseline ids."_s;
        return false;
    }
    header->contentHash = QByteArray(V9BatchTransportPayload::HashSize, Qt::Uninitialized);
    if (stream.readRawData(header->contentHash.data(), header->contentHash.size())
        != header->contentHash.size()) {
        *error = u"The V9 payload header has no content hash."_s;
        return false;
    }
    if (stream.status() != QDataStream::Ok || !stream.atEnd()) {
        *error = u"The V9 payload header has trailing or incomplete data."_s;
        return false;
    }
    return true;
}

QByteArray buildAd(const QByteArray &headerBytes)
{
    QByteArray ad;
    QDataStream stream(&ad, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);
    stream.writeRawData(kAdContext.constData(), kAdContext.size());
    stream << quint32(headerBytes.size());
    stream.writeRawData(headerBytes.constData(), headerBytes.size());
    return ad;
}

bool constantTimeEquals(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a.at(i)) ^ static_cast<unsigned char>(b.at(i));
    return diff == 0;
}

V9BatchTransportPayload::Reason codecReason(V9BatchEnvelopeCodec::Reason reason)
{
    switch (reason) {
    case V9BatchEnvelopeCodec::Reason::None:
        return V9BatchTransportPayload::Reason::None;
    case V9BatchEnvelopeCodec::Reason::InvalidKey:
        return V9BatchTransportPayload::Reason::InvalidKey;
    case V9BatchEnvelopeCodec::Reason::HashMismatch:
        return V9BatchTransportPayload::Reason::HashMismatch;
    case V9BatchEnvelopeCodec::Reason::InvalidPacket:
    case V9BatchEnvelopeCodec::Reason::MalformedData:
    case V9BatchEnvelopeCodec::Reason::UnsupportedValue:
        return V9BatchTransportPayload::Reason::DecodeFailed;
    }
    return V9BatchTransportPayload::Reason::DecodeFailed;
}

} // namespace

QByteArray V9BatchTransportPayload::hashKeyForGroupKey(const QByteArray &groupKey)
{
    if (groupKey.size() != KeySize)
        return {};
    return Crypto::hash(kHashKeyContext, V9BatchEnvelopeCodec::KeySize, groupKey);
}

V9BatchTransportPayload::Encoded V9BatchTransportPayload::seal(const V9HistoryGate::Packet &packet,
                                                               const QByteArray &groupKey)
{
    Encoded encoded;
    if (groupKey.size() != KeySize) {
        encoded.reason = Reason::InvalidKey;
        encoded.error = u"The V9 group key must be 32 bytes."_s;
        return encoded;
    }

    const QByteArray hashKey = hashKeyForGroupKey(groupKey);
    const auto codec = V9BatchEnvelopeCodec::encode(packet, hashKey);
    if (!codec.ok) {
        encoded.reason = Reason::InvalidPacket;
        encoded.error = codec.error;
        return encoded;
    }

    Header header { packet.groupId, packet.historyId, packet.baselineId, codec.hash };
    QString headerError;
    const QByteArray headerBytes = buildHeader(header, &headerError);
    if (headerBytes.isEmpty()) {
        encoded.reason = Reason::InvalidPacket;
        encoded.error = headerError;
        return encoded;
    }
    if (headerBytes.size() > kMaxHeaderBytes) {
        encoded.reason = Reason::TooLarge;
        encoded.error = u"The V9 payload header is too large."_s;
        return encoded;
    }

    const QByteArray ciphertext = Crypto::seal(groupKey, codec.bytes, buildAd(headerBytes));
    if (ciphertext.isEmpty()) {
        encoded.reason = Reason::CryptoFailed;
        encoded.error = u"Could not encrypt the V9 batch payload."_s;
        return encoded;
    }

    QByteArray payload;
    {
        QDataStream stream(&payload, QIODevice::WriteOnly);
        stream.setVersion(QDataStream::Qt_6_0);
        stream.setByteOrder(QDataStream::BigEndian);
        stream << quint32(headerBytes.size());
        stream.writeRawData(headerBytes.constData(), headerBytes.size());
        stream.writeRawData(ciphertext.constData(), ciphertext.size());
    }
    if (payload.size() > kMaxPayloadBytes) {
        encoded.reason = Reason::TooLarge;
        encoded.error = u"The V9 transport payload is too large."_s;
        return encoded;
    }

    encoded.bytes = payload;
    encoded.contentHash = codec.hash;
    encoded.ok = true;
    encoded.reason = Reason::None;
    encoded.error.clear();
    return encoded;
}

V9BatchTransportPayload::Opened V9BatchTransportPayload::open(const QByteArray &payload,
                                                              const QByteArray &groupKey,
                                                              const ExpectedContext &expected)
{
    Opened opened;
    if (groupKey.size() != KeySize) {
        opened.reason = Reason::InvalidKey;
        opened.error = u"The V9 group key must be 32 bytes."_s;
        return opened;
    }
    if (!validText(expected.groupId) || !validText(expected.historyId) || !validText(expected.baselineId)) {
        opened.reason = Reason::InvalidContext;
        opened.error = u"The expected local V9 group, history or baseline id is invalid."_s;
        return opened;
    }
    if (payload.size() < 4) {
        opened.reason = Reason::MalformedPayload;
        opened.error = u"The V9 transport payload is too short."_s;
        return opened;
    }
    if (payload.size() > kMaxPayloadBytes) {
        opened.reason = Reason::TooLarge;
        opened.error = u"The V9 transport payload is too large."_s;
        return opened;
    }

    quint32 headerLength = 0;
    {
        QDataStream stream(payload);
        stream.setVersion(QDataStream::Qt_6_0);
        stream.setByteOrder(QDataStream::BigEndian);
        stream >> headerLength;
        if (stream.status() != QDataStream::Ok) {
            opened.reason = Reason::MalformedPayload;
            opened.error = u"The V9 transport payload has no header length."_s;
            return opened;
        }
    }
    if (headerLength == 0 || qint64(headerLength) > kMaxHeaderBytes
        || qint64(4) + qint64(headerLength) >= qint64(payload.size())) {
        opened.reason = Reason::MalformedPayload;
        opened.error = u"The V9 transport payload header length is invalid."_s;
        return opened;
    }

    const QByteArray headerBytes = payload.mid(4, int(headerLength));
    const QByteArray ciphertext = payload.mid(4 + int(headerLength));
    Header header;
    QString headerError;
    if (!parseHeader(headerBytes, &header, &headerError)) {
        opened.reason = Reason::MalformedPayload;
        opened.error = headerError;
        return opened;
    }

    // The clear header is untrusted, but it is checked against the expected
    // local context before it is used for decryption. The exact header bytes
    // are then authenticated by the AEAD.
    if (header.groupId != expected.groupId || header.historyId != expected.historyId
        || header.baselineId != expected.baselineId) {
        opened.reason = Reason::ContextMismatch;
        opened.error = u"The V9 payload header does not match the expected local context."_s;
        return opened;
    }

    const auto plain = Crypto::open(groupKey, ciphertext, buildAd(headerBytes));
    if (!plain) {
        opened.reason = Reason::CryptoFailed;
        opened.error = u"The V9 batch payload could not be authenticated or decrypted."_s;
        return opened;
    }

    const QByteArray hashKey = hashKeyForGroupKey(groupKey);
    const auto decoded = V9BatchEnvelopeCodec::decode(*plain, hashKey);
    if (!decoded.ok) {
        opened.reason = codecReason(decoded.reason);
        opened.error = decoded.error;
        return opened;
    }

    if (decoded.packet.formatVersion != V9HistoryGate::FormatVersion
        || decoded.packet.schemaVersion != V9HistoryGate::SchemaVersion
        || decoded.packet.groupId != header.groupId || decoded.packet.historyId != header.historyId
        || decoded.packet.baselineId != header.baselineId) {
        opened.reason = Reason::ContextMismatch;
        opened.error = u"The decrypted V9 batch contradicts the authenticated header context."_s;
        return opened;
    }
    if (!constantTimeEquals(decoded.hash, header.contentHash)) {
        opened.reason = Reason::HashMismatch;
        opened.error = u"The decrypted V9 batch content hash contradicts the authenticated header."_s;
        return opened;
    }

    opened.packet = decoded.packet;
    opened.contentHash = decoded.hash;
    opened.ok = true;
    opened.reason = Reason::None;
    opened.error.clear();
    return opened;
}

QString V9BatchTransportPayload::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidKey: return u"invalid group key"_s;
    case Reason::InvalidContext: return u"invalid expected local context"_s;
    case Reason::InvalidPacket: return u"invalid V9 packet"_s;
    case Reason::MalformedPayload: return u"malformed transport payload"_s;
    case Reason::ContextMismatch: return u"group, history or baseline mismatch"_s;
    case Reason::CryptoFailed: return u"authenticated decryption failed"_s;
    case Reason::DecodeFailed: return u"canonical batch decode failed"_s;
    case Reason::HashMismatch: return u"content hash mismatch"_s;
    case Reason::TooLarge: return u"transport payload is too large"_s;
    }
    return u"unknown transport payload failure"_s;
}

} // namespace Qupil
