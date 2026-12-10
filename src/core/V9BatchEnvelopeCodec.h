// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include "V9HistoryGate.h"

namespace Qupil {

/*!
    Canonical V9 batch envelope with a keyed content hash.

    The codec only serializes and verifies bytes. It does not open databases,
    apply changes, activate groups, or add missing metadata. The hash is a
    keyed BLAKE2b over the canonical plaintext body; it is not a transport
    authentication or a proof of the original device identity.
*/
class V9BatchEnvelopeCodec
{
public:
    static constexpr int HashSize = 32;
    static constexpr int KeySize = 32;

    enum class Reason {
        None,
        InvalidKey,
        InvalidPacket,
        MalformedData,
        UnsupportedValue,
        HashMismatch,
    };

    struct Encoded
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        QByteArray bytes;   //!< canonical body followed by the content hash
        QByteArray hash;    //!< the keyed content hash
    };

    struct Decoded
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        V9HistoryGate::Packet packet;
        QByteArray hash;
    };

    //! Serializes the canonical body and appends the content hash.
    static Encoded encode(const V9HistoryGate::Packet &packet, const QByteArray &hashKey);

    //! Parses the canonical body, verifies its hash and returns the packet.
    static Decoded decode(const QByteArray &data, const QByteArray &hashKey);

    //! Computes the keyed hash over the canonical body without the hash field.
    static QByteArray contentHash(const V9HistoryGate::Packet &packet, const QByteArray &hashKey,
                                  Reason *reason = nullptr, QString *error = nullptr);

    static QString reasonText(Reason reason);
};

} // namespace Qupil
