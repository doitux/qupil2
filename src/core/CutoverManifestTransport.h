// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

namespace Qupil {

/*!
    Conditional transport for exactly one cutover manifest resource.

    Calls may block; a WebDAV implementation runs in the sync worker thread.
    The core treats the revision as opaque. A concrete transport must map it to
    a strong server-side version (for WebDAV, a strong ETag) and must not fall
    back to an unconditional write.

    Implementations must not retry a write internally. They only perform the
    one requested conditional operation and report its outcome.
*/
class CutoverManifestTransport
{
public:
    enum class ReadState
    {
        Missing,     //!< confirmed absent resource, not a network or permission error
        Found,       //!< complete resource; revision is non-empty and suitable for a conditional replace
        Unavailable, //!< the resource state could not be established
    };

    struct ReadResult
    {
        ReadState state = ReadState::Unavailable;
        QByteArray data;
        QByteArray revision;
        QString error;
    };

    enum class WriteState
    {
        Written,     //!< the conditional write succeeded
        Conflict,    //!< the write precondition failed; another writer changed the resource
        Unavailable, //!< the write may or may not have been applied
    };

    struct WriteResult
    {
        WriteState state = WriteState::Unavailable;
        QString error;
    };

    virtual ~CutoverManifestTransport() = default;

    //! Reads the current resource. Missing and failure must stay distinct.
    virtual ReadResult read() = 0;

    //! Creates the resource only if it is absent. Must never overwrite.
    virtual WriteResult createIfAbsent(const QByteArray &data) = 0;

    /*!
        Replaces the resource only if it still has exactly this revision.
        Must never create and must never overwrite a different revision.
    */
    virtual WriteResult replaceIfRevision(const QByteArray &data,
                                          const QByteArray &revision) = 0;
};

} // namespace Qupil
