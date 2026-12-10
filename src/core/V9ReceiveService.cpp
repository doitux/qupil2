// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9ReceiveService.h"

#include "Database.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace Qupil {

// RED phase: the receive path is intentionally not implemented yet.
V9ReceiveService::Result V9ReceiveService::receive(Store &, const V9HistoryGate::Packet &)
{
    Result result;
    result.status = Status::ContextRejected;
    result.error = u"V9 receive service is not implemented."_s;
    return result;
}

} // namespace Qupil
