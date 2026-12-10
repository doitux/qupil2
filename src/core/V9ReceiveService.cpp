// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9ReceiveService.h"

#include "Database.h"
#include "Store.h"

using namespace Qt::StringLiterals;

namespace Qupil {

V9ReceiveService::Result V9ReceiveService::receive(Store &store, const V9HistoryGate::Packet &packet)
{
    Result result;
    Database *db = store.database();
    if (!db) {
        result.status = Status::ContextRejected;
        result.error = u"The store has no local database for a V9 context."_s;
        return result;
    }

    const V9HistoryContextProvider::Result context = V9HistoryContextProvider::read(*db);
    if (!context.loaded) {
        result.status = Status::ContextRejected;
        result.contextReason = context.reason;
        result.error = context.error;
        return result;
    }

    const V9HistoryGate::Result gate = V9HistoryGate::check(context.context, packet);
    if (!gate.accepted) {
        result.status = Status::GateRejected;
        result.gateReason = gate.reason;
        result.error = gate.error;
        return result;
    }

    // Only after both checks succeeded may the packet reach the store.
    const int applied = store.applyRemote(packet.changes);
    result.applied = applied;
    if (applied < 0) {
        result.status = Status::ApplyFailed;
        result.error = store.lastError();
        if (result.error.isEmpty())
            result.error = u"The V9 packet could not be applied to the local database."_s;
        return result;
    }

    result.status = Status::Applied;
    result.error.clear();
    return result;
}

} // namespace Qupil
