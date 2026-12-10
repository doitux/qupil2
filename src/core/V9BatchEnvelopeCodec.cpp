// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BatchEnvelopeCodec.h"

#include "Crypto.h"

#include <QBuffer>
#include <QDataStream>
#include <QSet>
#include <QStringList>
#include <QVariant>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

const QByteArray kMagic = QByteArrayLiteral("QUPILV9BATCH");
constexpr quint8 kLayoutVersion = 1;
constexpr quint32 kMaxChanges = 100000;
constexpr quint32 kMaxFields = 4096;
constexpr qint64 kMaxStringBytes = 16 * 1024 * 1024;
constexpr double kMaxIntegralDouble = 9007199254740992.0; // 2^53
const QByteArray kHashContext = QByteArrayLiteral("qupil-v9-batch-envelope-v1");

struct BuildResult
{
    bool ok = false;
    V9BatchEnvelopeCodec::Reason reason = V9BatchEnvelopeCodec::Reason::None;
    QString error;
    QByteArray body;
};

bool validText(const QString &text)
{
    return !text.isEmpty() && text.trimmed() == text;
}

bool writeString(QDataStream &stream, const QString &text, QString *error)
{
    const QByteArray bytes = text.toUtf8();
    if (bytes.size() > kMaxStringBytes) {
        *error = u"A text field is too large for a V9 batch."_s;
        return false;
    }
    stream << quint32(bytes.size());
    if (stream.writeRawData(bytes.constData(), bytes.size()) != bytes.size()) {
        *error = u"Could not write a V9 batch text field."_s;
        return false;
    }
    return true;
}

bool readString(QDataStream &stream, QString *text, QString *error)
{
    quint32 length = 0;
    stream >> length;
    if (stream.status() != QDataStream::Ok) {
        *error = u"Could not read a V9 batch text length."_s;
        return false;
    }
    if (qint64(length) > kMaxStringBytes || qint64(length) > stream.device()->bytesAvailable()) {
        *error = u"A V9 batch text length is invalid."_s;
        return false;
    }
    QByteArray bytes(int(length), Qt::Uninitialized);
    if (stream.readRawData(bytes.data(), int(length)) != int(length)) {
        *error = u"Could not read a V9 batch text field."_s;
        return false;
    }
    *text = QString::fromUtf8(bytes);
    if (text->toUtf8() != bytes) {
        *error = u"A V9 batch text field is not valid UTF-8."_s;
        return false;
    }
    return true;
}

bool writeValue(QDataStream &stream, const QVariant &value, V9BatchEnvelopeCodec::Reason *reason,
                QString *error)
{
    if (!value.isValid() || value.isNull()) {
        stream << quint8(0);
        return true;
    }

    const int type = value.typeId();
    if (type == QMetaType::QString) {
        stream << quint8(1);
        return writeString(stream, value.toString(), error);
    }
    if (type == QMetaType::Bool) {
        stream << quint8(4) << quint8(value.toBool() ? 1 : 0);
        return true;
    }
    if (type == QMetaType::Double || type == QMetaType::Float) {
        const double d = value.toDouble();
        if (!std::isfinite(d)) {
            *reason = V9BatchEnvelopeCodec::Reason::UnsupportedValue;
            *error = u"A V9 batch field contains a non-finite number."_s;
            return false;
        }
        if (std::floor(d) == d && std::abs(d) <= kMaxIntegralDouble) {
            stream << quint8(2) << qint64(d);
            return true;
        }
        stream << quint8(3) << d;
        return true;
    }

    switch (type) {
    case QMetaType::Int:
    case QMetaType::LongLong:
    case QMetaType::Short:
    case QMetaType::SChar:
    case QMetaType::Long:
        stream << quint8(2) << qint64(value.toLongLong());
        return true;
    case QMetaType::UInt:
    case QMetaType::ULongLong:
    case QMetaType::UShort:
    case QMetaType::UChar:
    case QMetaType::ULong:
        if (value.toULongLong() > quint64(std::numeric_limits<qint64>::max())) {
            *reason = V9BatchEnvelopeCodec::Reason::UnsupportedValue;
            *error = u"A V9 batch field is outside the signed 64-bit range."_s;
            return false;
        }
        stream << quint8(2) << qint64(value.toULongLong());
        return true;
    default:
        *reason = V9BatchEnvelopeCodec::Reason::UnsupportedValue;
        *error = u"A V9 batch field has an unsupported value type."_s;
        return false;
    }
}

bool readValue(QDataStream &stream, QVariant *value, QString *error)
{
    quint8 type = 0;
    stream >> type;
    if (stream.status() != QDataStream::Ok) {
        *error = u"Could not read a V9 batch field type."_s;
        return false;
    }
    switch (type) {
    case 0:
        *value = QVariant();
        return true;
    case 1: {
        QString text;
        if (!readString(stream, &text, error))
            return false;
        *value = text;
        return true;
    }
    case 2: {
        qint64 number = 0;
        stream >> number;
        if (stream.status() != QDataStream::Ok) {
            *error = u"Could not read a V9 batch integer."_s;
            return false;
        }
        *value = QVariant::fromValue<qlonglong>(number);
        return true;
    }
    case 3: {
        double number = 0;
        stream >> number;
        if (stream.status() != QDataStream::Ok || !std::isfinite(number)) {
            *error = u"Could not read a finite V9 batch number."_s;
            return false;
        }
        *value = number;
        return true;
    }
    case 4: {
        quint8 flag = 0;
        stream >> flag;
        if (stream.status() != QDataStream::Ok || flag > 1) {
            *error = u"Could not read a V9 batch boolean."_s;
            return false;
        }
        *value = bool(flag);
        return true;
    }
    default:
        *error = u"A V9 batch field has an unknown value type."_s;
        return false;
    }
}

BuildResult buildBody(const V9HistoryGate::Packet &packet)
{
    BuildResult result;
    const auto reject = [&result](V9BatchEnvelopeCodec::Reason reason, const QString &error) {
        result.ok = false;
        result.reason = reason;
        result.error = error;
        return result;
    };

    if (packet.formatVersion != V9HistoryGate::FormatVersion)
        return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"The V9 envelope format is not 3."_s);
    if (packet.schemaVersion != V9HistoryGate::SchemaVersion)
        return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"The V9 envelope schema is not 9."_s);
    if (!validText(packet.groupId) || !validText(packet.historyId) || !validText(packet.baselineId))
        return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"The V9 envelope has an invalid group, history or baseline id."_s);
    if (packet.changes.isEmpty() || quint64(packet.changes.size()) > kMaxChanges)
        return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"The V9 envelope contains no valid number of changes."_s);

    QList<Change> changes = packet.changes;
    std::sort(changes.begin(), changes.end(), [](const Change &a, const Change &b) {
        return a.origin != b.origin ? a.origin < b.origin : a.seq < b.seq;
    });

    QByteArray body;
    QBuffer buffer(&body);
    buffer.open(QIODevice::WriteOnly);
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);

    stream.writeRawData(kMagic.constData(), kMagic.size());
    stream << kLayoutVersion << quint8(V9HistoryGate::FormatVersion) << quint8(V9HistoryGate::SchemaVersion);
    if (!writeString(stream, packet.groupId, &result.error)
        || !writeString(stream, packet.historyId, &result.error)
        || !writeString(stream, packet.baselineId, &result.error)) {
        return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, result.error);
    }
    stream << quint32(changes.size());

    QString previousKey;
    for (const Change &change : std::as_const(changes)) {
        if (!validText(change.origin) || !validText(change.entity) || !validText(change.rowId))
            return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"A V9 change has an invalid origin, entity or row id."_s);
        if (change.seq <= 0 || change.time <= 0 || change.schema != V9HistoryGate::SchemaVersion)
            return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"A V9 change has an invalid sequence, time or schema."_s);
        if (change.fields.isEmpty() || quint64(change.fields.size()) > kMaxFields)
            return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"A V9 change has no valid number of fields."_s);

        const QString key = change.origin + u'|' + QString::number(change.seq);
        if (key == previousKey)
            return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"A V9 batch contains the same origin and sequence twice."_s);
        previousKey = key;

        if (!writeString(stream, change.origin, &result.error))
            return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, result.error);
        stream << change.seq << change.time << qint32(change.schema);
        if (!writeString(stream, change.entity, &result.error)
            || !writeString(stream, change.rowId, &result.error)) {
            return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, result.error);
        }

        QStringList names = change.fields.keys();
        std::sort(names.begin(), names.end());
        stream << quint32(names.size());
        for (const QString &name : std::as_const(names)) {
            if (!validText(name))
                return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, u"A V9 change has an invalid field name."_s);
            if (!writeString(stream, name, &result.error))
                return reject(V9BatchEnvelopeCodec::Reason::InvalidPacket, result.error);
            if (!writeValue(stream, change.fields.value(name), &result.reason, &result.error))
                return reject(result.reason, result.error);
        }
    }

    if (stream.status() != QDataStream::Ok)
        return reject(V9BatchEnvelopeCodec::Reason::MalformedData, u"Could not serialize the V9 batch body."_s);

    result.body = body;
    result.ok = true;
    result.reason = V9BatchEnvelopeCodec::Reason::None;
    result.error.clear();
    return result;
}

QByteArray hashBody(const QByteArray &body, const QByteArray &hashKey)
{
    const QByteArray subkey = Crypto::hash(kHashContext + QByteArrayLiteral("|hash-key"),
                                           V9BatchEnvelopeCodec::HashSize, hashKey);
    QByteArray material = kHashContext;
    material.append('\0');
    material.append(body);
    return Crypto::hash(material, V9BatchEnvelopeCodec::HashSize, subkey);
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

} // namespace

V9BatchEnvelopeCodec::Encoded V9BatchEnvelopeCodec::encode(const V9HistoryGate::Packet &packet,
                                                            const QByteArray &hashKey)
{
    Encoded encoded;
    if (hashKey.size() != KeySize) {
        encoded.reason = Reason::InvalidKey;
        encoded.error = u"The V9 batch hash key must be 32 bytes."_s;
        return encoded;
    }
    const BuildResult built = buildBody(packet);
    if (!built.ok) {
        encoded.reason = built.reason;
        encoded.error = built.error;
        return encoded;
    }
    encoded.hash = hashBody(built.body, hashKey);
    encoded.bytes = built.body;
    encoded.bytes.append(encoded.hash);
    encoded.ok = true;
    encoded.reason = Reason::None;
    encoded.error.clear();
    return encoded;
}

V9BatchEnvelopeCodec::Decoded V9BatchEnvelopeCodec::decode(const QByteArray &data,
                                                            const QByteArray &hashKey)
{
    Decoded decoded;
    if (hashKey.size() != KeySize) {
        decoded.reason = Reason::InvalidKey;
        decoded.error = u"The V9 batch hash key must be 32 bytes."_s;
        return decoded;
    }
    if (data.size() < kMagic.size() + 3 + HashSize) {
        decoded.reason = Reason::MalformedData;
        decoded.error = u"The V9 batch is too short."_s;
        return decoded;
    }

    const QByteArray body = data.left(data.size() - HashSize);
    const QByteArray declaredHash = data.right(HashSize);

    QBuffer buffer;
    buffer.setData(body);
    buffer.open(QIODevice::ReadOnly);
    QDataStream stream(&buffer);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::BigEndian);

    QByteArray magic(kMagic.size(), Qt::Uninitialized);
    if (stream.readRawData(magic.data(), magic.size()) != magic.size() || magic != kMagic) {
        decoded.reason = Reason::MalformedData;
        decoded.error = u"The V9 batch magic is missing."_s;
        return decoded;
    }
    quint8 layout = 0;
    quint8 format = 0;
    quint8 schema = 0;
    stream >> layout >> format >> schema;
    if (stream.status() != QDataStream::Ok || layout != kLayoutVersion
        || format != V9HistoryGate::FormatVersion || schema != V9HistoryGate::SchemaVersion) {
        decoded.reason = Reason::MalformedData;
        decoded.error = u"The V9 batch header is invalid."_s;
        return decoded;
    }

    V9HistoryGate::Packet packet;
    packet.formatVersion = V9HistoryGate::FormatVersion;
    packet.schemaVersion = V9HistoryGate::SchemaVersion;
    if (!readString(stream, &packet.groupId, &decoded.error)
        || !readString(stream, &packet.historyId, &decoded.error)
        || !readString(stream, &packet.baselineId, &decoded.error)) {
        decoded.reason = Reason::MalformedData;
        return decoded;
    }
    if (!validText(packet.groupId) || !validText(packet.historyId) || !validText(packet.baselineId)) {
        decoded.reason = Reason::MalformedData;
        decoded.error = u"The V9 batch has an invalid group, history or baseline id."_s;
        return decoded;
    }

    quint32 count = 0;
    stream >> count;
    if (stream.status() != QDataStream::Ok || count == 0 || count > kMaxChanges) {
        decoded.reason = Reason::MalformedData;
        decoded.error = u"The V9 batch has an invalid change count."_s;
        return decoded;
    }

    QSet<QString> changeKeys;
    for (quint32 i = 0; i < count; ++i) {
        Change change;
        if (!readString(stream, &change.origin, &decoded.error)) {
            decoded.reason = Reason::MalformedData;
            return decoded;
        }
        stream >> change.seq >> change.time;
        qint32 changeSchema = 0;
        stream >> changeSchema;
        if (stream.status() != QDataStream::Ok
            || !validText(change.origin) || change.seq <= 0 || change.time <= 0
            || changeSchema != V9HistoryGate::SchemaVersion) {
            decoded.reason = Reason::MalformedData;
            decoded.error = u"A V9 change has an invalid sequence, time or schema."_s;
            return decoded;
        }
        change.schema = changeSchema;
        if (!readString(stream, &change.entity, &decoded.error)
            || !readString(stream, &change.rowId, &decoded.error)) {
            decoded.reason = Reason::MalformedData;
            return decoded;
        }
        if (!validText(change.entity) || !validText(change.rowId)) {
            decoded.reason = Reason::MalformedData;
            decoded.error = u"A V9 change has an invalid entity or row id."_s;
            return decoded;
        }

        const QString changeKey = change.origin + u'|' + QString::number(change.seq);
        if (changeKeys.contains(changeKey)) {
            decoded.reason = Reason::MalformedData;
            decoded.error = u"A V9 batch contains the same origin and sequence twice."_s;
            return decoded;
        }
        changeKeys.insert(changeKey);

        quint32 fieldCount = 0;
        stream >> fieldCount;
        if (stream.status() != QDataStream::Ok || fieldCount == 0 || fieldCount > kMaxFields) {
            decoded.reason = Reason::MalformedData;
            decoded.error = u"A V9 change has an invalid field count."_s;
            return decoded;
        }
        QSet<QString> fieldNames;
        for (quint32 f = 0; f < fieldCount; ++f) {
            QString name;
            if (!readString(stream, &name, &decoded.error)) {
                decoded.reason = Reason::MalformedData;
                return decoded;
            }
            if (!validText(name) || fieldNames.contains(name)) {
                decoded.reason = Reason::MalformedData;
                decoded.error = u"A V9 change has an invalid or duplicate field name."_s;
                return decoded;
            }
            fieldNames.insert(name);
            QVariant value;
            if (!readValue(stream, &value, &decoded.error)) {
                decoded.reason = Reason::MalformedData;
                return decoded;
            }
            change.fields.insert(name, value);
        }
        packet.changes.append(change);
    }

    if (stream.status() != QDataStream::Ok || !stream.atEnd()) {
        decoded.reason = Reason::MalformedData;
        decoded.error = u"The V9 batch has trailing or incomplete data."_s;
        return decoded;
    }

    const QByteArray expectedHash = hashBody(body, hashKey);
    if (!constantTimeEquals(declaredHash, expectedHash)) {
        decoded.reason = Reason::HashMismatch;
        decoded.error = u"The V9 batch content hash does not match."_s;
        return decoded;
    }

    std::sort(packet.changes.begin(), packet.changes.end(), [](const Change &a, const Change &b) {
        return a.origin != b.origin ? a.origin < b.origin : a.seq < b.seq;
    });
    decoded.packet = packet;
    decoded.hash = declaredHash;
    decoded.ok = true;
    decoded.reason = Reason::None;
    decoded.error.clear();
    return decoded;
}

QByteArray V9BatchEnvelopeCodec::contentHash(const V9HistoryGate::Packet &packet,
                                             const QByteArray &hashKey, Reason *reason,
                                             QString *error)
{
    const auto setError = [reason, error](Reason value, const QString &text) {
        if (reason)
            *reason = value;
        if (error)
            *error = text;
        return QByteArray();
    };
    if (hashKey.size() != KeySize)
        return setError(Reason::InvalidKey, u"The V9 batch hash key must be 32 bytes."_s);
    const BuildResult built = buildBody(packet);
    if (!built.ok)
        return setError(built.reason, built.error);
    if (reason)
        *reason = Reason::None;
    if (error)
        error->clear();
    return hashBody(built.body, hashKey);
}

QString V9BatchEnvelopeCodec::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidKey: return u"invalid hash key"_s;
    case Reason::InvalidPacket: return u"invalid V9 packet"_s;
    case Reason::MalformedData: return u"malformed V9 batch data"_s;
    case Reason::UnsupportedValue: return u"unsupported field value"_s;
    case Reason::HashMismatch: return u"content hash mismatch"_s;
    }
    return u"unknown codec failure"_s;
}

} // namespace Qupil
