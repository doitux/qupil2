// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BatchTransportPayload.h"

using namespace Qt::StringLiterals;

namespace Qupil {

// RED phase: the authenticated transport payload is intentionally not implemented yet.
V9BatchTransportPayload::Encoded V9BatchTransportPayload::seal(const V9HistoryGate::Packet &,
                                                               const QByteArray &)
{
    return { false, Reason::InvalidPacket, u"V9 batch transport payload is not implemented."_s, {}, {} };
}

V9BatchTransportPayload::Opened V9BatchTransportPayload::open(const QByteArray &,
                                                              const QByteArray &,
                                                              const ExpectedContext &)
{
    return { false, Reason::MalformedPayload, u"V9 batch transport payload is not implemented."_s, {}, {} };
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
