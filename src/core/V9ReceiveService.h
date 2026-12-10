// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

#include "V9HistoryContextProvider.h"
#include "V9HistoryGate.h"

namespace Qupil {

class Store;

/*!
    The single core path for receiving a structural V9 history packet.

    receive() loads the local V9 context, runs the history gate and only then
    calls Store::applyRemote(). There is no public "apply without gate" variant.

    This is still NOT a complete secure V9 receive channel:
    - the group/history/baseline fields are not cryptographically authenticated;
    - an authorized A4 device join and baseline manifest are missing;
    - the context check and the later application are not one locked migration
      gate. A concurrent context change must be prevented by the later A4 gate;
    - different payloads for the same (origin, seq) are not detected here;
    - Nextcloud batches are not content-addressed or verified here.

    The service adds no global lock. Store::applyRemote() has its own SQLite
    transaction; a SQLITE_BUSY or other write failure becomes ApplyFailed and a
    later retry remains possible.
*/
class V9ReceiveService
{
public:
    enum class Status {
        Applied,          //!< gate accepted; applied is the Store result (>= 0)
        ContextRejected,  //!< provider could not load a valid local context
        GateRejected,     //!< history gate rejected the packet
        ApplyFailed,      //!< gate accepted, but Store::applyRemote() failed
    };

    struct Result
    {
        Status status = Status::ContextRejected; //!< fail-closed default
        V9HistoryContextProvider::Reason contextReason = V9HistoryContextProvider::Reason::None;
        V9HistoryGate::Reason gateReason = V9HistoryGate::Reason::None;
        //! Store::applyRemote() result on Applied/ApplyFailed; -1 on failure.
        //! On Applied, 0 is a valid result: accepted, but nothing changed locally.
        int applied = 0;
        QString error;
    };

    //! Provider -> gate -> Store::applyRemote(); the only public receive path.
    static Result receive(Store &store, const V9HistoryGate::Packet &packet);
};

} // namespace Qupil
