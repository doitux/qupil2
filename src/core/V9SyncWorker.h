// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include "V9BatchFileAdapter.h"
#include "V9BatchTransportPayload.h"

namespace Qupil {

class Store;

/*!
    One network-free V9 sync run:

      1. validate the local protected V9 context and active origins,
      2. receive and verify all visible remote batches (adapter),
      3. collect all actual local changes of the active origins,
      4. upload only batches whose canonical content is not yet visible,
      5. report typed counters and a clear result.

    The worker never opens or migrates a database, never calls Store::applyRemote()
    directly and never deletes remote files. A successful run only covers the
    visible and processed data of this run; it is not a proof that offline devices
    have published everything.

    The receive conflict check and the later local application are not one atomic
    cross-process operation. A serialized A4 gate is still required for concurrent
    V9 writers.
*/
class V9SyncWorker
{
public:
    enum class Status {
        Ok,
        Rejected,
        Conflict,
        Error,
    };

    enum class Reason {
        None,
        InvalidArgument,
        InvalidKey,
        DatabaseNotV9,
        ContextRejected,
        ContextMismatch,
        UnexpectedOrigin,
        UnexpectedSchema,
        LocalReadFailed,
        SequenceGap,
        ReceiveFailed,
        Conflict,
        UploadFailed,
        EncodingFailed,
    };

    struct Result
    {
        Status status = Status::Rejected; //!< fail-closed default
        Reason reason = Reason::None;
        QString error;
        int remoteFiles = 0;
        int receivedPackets = 0;
        int appliedChanges = 0;
        int uploadedBatches = 0;
        int existingBatches = 0;
    };

    V9SyncWorker(Store *store, RemoteFolder *remote, QByteArray groupKey,
                 V9BatchTransportPayload::ExpectedContext expected,
                 QString root = QStringLiteral("Qupil-Sync2"));

    Result sync();

    static QString reasonText(Reason reason);

private:
    Store *m_store = nullptr;
    QByteArray m_groupKey;
    V9BatchTransportPayload::ExpectedContext m_expected;
    V9BatchFileAdapter m_adapter;
};

} // namespace Qupil
