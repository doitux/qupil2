// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9SyncWorker.h"

#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

// RED phase: the sync worker is intentionally not implemented yet.
V9SyncWorker::V9SyncWorker(Store *store, RemoteFolder *remote, QByteArray groupKey,
                           V9BatchTransportPayload::ExpectedContext expected, QString root)
    : m_store(store)
    , m_groupKey(std::move(groupKey))
    , m_expected(std::move(expected))
    , m_adapter(remote, store, m_groupKey, m_expected, std::move(root))
{
}

V9SyncWorker::Result V9SyncWorker::sync()
{
    Result result;
    result.status = Status::Rejected;
    result.reason = Reason::InvalidArgument;
    result.error = u"V9 sync worker is not implemented."_s;
    return result;
}

QString V9SyncWorker::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"ok"_s;
    case Reason::InvalidArgument: return u"invalid worker argument"_s;
    case Reason::InvalidKey: return u"invalid group key"_s;
    case Reason::DatabaseNotV9: return u"database is not V9"_s;
    case Reason::ContextRejected: return u"local V9 context rejected"_s;
    case Reason::ContextMismatch: return u"group, history or baseline mismatch"_s;
    case Reason::UnexpectedOrigin: return u"unexpected or closed origin has active changes"_s;
    case Reason::UnexpectedSchema: return u"unexpected schema origin in local changes"_s;
    case Reason::LocalReadFailed: return u"could not read the local change log completely"_s;
    case Reason::ReceiveFailed: return u"remote receive failed"_s;
    case Reason::Conflict: return u"same origin and sequence has different content"_s;
    case Reason::UploadFailed: return u"remote upload failed"_s;
    case Reason::EncodingFailed: return u"could not encode a local batch"_s;
    }
    return u"unknown sync worker failure"_s;
}

} // namespace Qupil
