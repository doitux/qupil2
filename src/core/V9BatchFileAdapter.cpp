// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9BatchFileAdapter.h"

#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

// RED phase: the file adapter is intentionally not implemented yet.
V9BatchFileAdapter::V9BatchFileAdapter(RemoteFolder *remote, Store *store, QByteArray groupKey,
                                       V9BatchTransportPayload::ExpectedContext expected, QString root)
    : m_remote(remote)
    , m_store(store)
    , m_groupKey(std::move(groupKey))
    , m_expected(std::move(expected))
    , m_root(std::move(root))
{
}

V9BatchFileAdapter::UploadResult V9BatchFileAdapter::upload(const V9HistoryGate::Packet &)
{
    return { false, Reason::InvalidArgument, u"V9 batch file adapter is not implemented."_s, {}, {} };
}

V9BatchFileAdapter::ReceiveResult V9BatchFileAdapter::receiveAll()
{
    return { false, Reason::InvalidArgument, u"V9 batch file adapter is not implemented."_s, 0, 0, 0 };
}

QByteArray V9BatchFileAdapter::changeHash(const Change &, Reason *reason, QString *error) const
{
    if (reason)
        *reason = Reason::InvalidArgument;
    if (error)
        *error = u"V9 batch file adapter is not implemented."_s;
    return {};
}

QString V9BatchFileAdapter::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid adapter argument"_s;
    case Reason::InvalidKey: return u"invalid group key"_s;
    case Reason::InvalidContext: return u"invalid expected local context"_s;
    case Reason::InvalidPacket: return u"invalid V9 packet"_s;
    case Reason::InvalidPath: return u"invalid V9 file path"_s;
    case Reason::InvalidFilename: return u"invalid V9 batch file name"_s;
    case Reason::ListFailed: return u"could not list V9 files"_s;
    case Reason::ReadFailed: return u"could not read a V9 file"_s;
    case Reason::ContextMismatch: return u"group, history or baseline mismatch"_s;
    case Reason::CryptoFailed: return u"authenticated payload failed"_s;
    case Reason::DecodeFailed: return u"canonical payload decode failed"_s;
    case Reason::HashMismatch: return u"content hash mismatch"_s;
    case Reason::FilenameMismatch: return u"file name does not match content"_s;
    case Reason::Conflict: return u"same origin and sequence has different content"_s;
    case Reason::WriteFailed: return u"could not write the V9 batch"_s;
    case Reason::WriteUnconfirmed: return u"written V9 batch could not be verified"_s;
    case Reason::ApplyFailed: return u"V9 receive service failed"_s;
    }
    return u"unknown file adapter failure"_s;
}

} // namespace Qupil
