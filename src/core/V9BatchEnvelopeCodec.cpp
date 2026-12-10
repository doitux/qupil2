// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BatchEnvelopeCodec.h"

using namespace Qt::StringLiterals;

namespace Qupil {

// RED phase: the canonical codec is intentionally not implemented yet.
V9BatchEnvelopeCodec::Encoded V9BatchEnvelopeCodec::encode(const V9HistoryGate::Packet &,
                                                            const QByteArray &)
{
    return { false, Reason::InvalidPacket, u"V9 batch envelope codec is not implemented."_s, {}, {} };
}

V9BatchEnvelopeCodec::Decoded V9BatchEnvelopeCodec::decode(const QByteArray &,
                                                            const QByteArray &)
{
    return { false, Reason::MalformedData, u"V9 batch envelope codec is not implemented."_s, {}, {} };
}

QByteArray V9BatchEnvelopeCodec::contentHash(const V9HistoryGate::Packet &, const QByteArray &,
                                             Reason *reason, QString *error)
{
    if (reason)
        *reason = Reason::InvalidPacket;
    if (error)
        *error = u"V9 batch envelope codec is not implemented."_s;
    return {};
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
