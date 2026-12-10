// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include "FolderSync.h"
#include "V9BatchTransportPayload.h"

namespace Qupil {

class Store;

/*!
    Network-free V9 file adapter over the existing RemoteFolder abstraction.

    Files live under:
      <root>/changes/<origin>/<first>_<last>_<contentHash>_<uploadId>.bin

    The canonical content hash and a random upload id are part of the file name,
    so different payloads never share a path and identical plaintext uploaded
    by two devices remains two physical files. The adapter never deletes or
    overwrites an existing batch; it reads back and verifies every upload.

    Ordinary WebDAV does not guarantee atomic create-only writes. A random upload
    id makes collisions extremely unlikely, but the adapter cannot claim server
    side immutability. Existing files are read before a new upload id is chosen;
    a completed write is read back and verified.
*/
class V9BatchFileAdapter
{
public:
    enum class Reason {
        None,
        InvalidArgument,
        InvalidKey,
        InvalidContext,
        InvalidPacket,
        InvalidPath,
        InvalidFilename,
        ListFailed,
        ReadFailed,
        ContextMismatch,
        CryptoFailed,
        DecodeFailed,
        HashMismatch,
        FilenameMismatch,
        Conflict,
        WriteFailed,
        WriteUnconfirmed,
        ApplyFailed,
    };

    struct UploadResult
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        QString path;
        QByteArray contentHash;
    };

    struct ReceiveResult
    {
        bool ok = false;
        Reason reason = Reason::None;
        QString error;
        int files = 0;
        int packetsAccepted = 0;
        int changesApplied = 0;
        //! Verified canonical batch hashes of all visible files (read-only for uploaders).
        QList<QByteArray> verifiedContentHashes;
    };

    V9BatchFileAdapter(RemoteFolder *remote, Store *store, QByteArray groupKey,
                       V9BatchTransportPayload::ExpectedContext expected,
                       QString root = QStringLiteral("Qupil-Sync2"));

    //! Seals one packet, stores it under a new immutable path and verifies it.
    UploadResult upload(const V9HistoryGate::Packet &packet);

    /*!
        Reads every visible V9 batch file, verifies names and payloads, checks
        same-(origin,seq) conflicts across files and against the local Store, and
        only then applies every packet through V9ReceiveService.
    */
    ReceiveResult receiveAll();

    static QString reasonText(Reason reason);

private:
    QByteArray changeHash(const Change &change, Reason *reason, QString *error) const;

    RemoteFolder *m_remote = nullptr;
    Store *m_store = nullptr;
    QByteArray m_groupKey;
    V9BatchTransportPayload::ExpectedContext m_expected;
    QString m_root;
};

} // namespace Qupil
