// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include "V9HistoryGate.h"

namespace Qupil {

/*!
    An authenticated transport payload for one canonical V9 batch.

    The outer clear header carries the group/history/baseline ids and the
    canonical content hash. It is treated as untrusted input until the AEAD
    authenticates its exact bytes. The encrypted body is the canonical
    V9BatchEnvelopeCodec payload.

    The receiver supplies the expected local context; a group id from the
    packet is never accepted as membership. This is not an A4 device join and
    not a proof of the original sender identity.
*/
class V9BatchTransportPayload
{
public:
    static constexpr int KeySize = 32;
    static constexpr int HashSize = 32;

    enum class Reason {
        None,
        InvalidKey,
        InvalidContext,
        InvalidPacket,
        MalformedPayload,
        ContextMismatch,
        CryptoFailed,
        DecodeFailed,
        HashMismatch,
        TooLarge,
    };

    struct ExpectedContext
    {
        QString groupId;
        QString historyId;
        QString baselineId;
    };

    struct Encoded
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        QByteArray bytes;
        QByteArray contentHash;
    };

    struct Opened
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        V9HistoryGate::Packet packet;
        QByteArray contentHash;
    };

    static Encoded seal(const V9HistoryGate::Packet &packet, const QByteArray &groupKey);
    static Opened open(const QByteArray &payload, const QByteArray &groupKey,
                       const ExpectedContext &expected);

    //! Derives the 32-byte codec hash key from a 32-byte group key.
    //! Returns an empty byte array for an invalid key.
    static QByteArray hashKeyForGroupKey(const QByteArray &groupKey);

    static QString reasonText(Reason reason);
};

} // namespace Qupil
