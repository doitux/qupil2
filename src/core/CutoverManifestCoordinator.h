// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include "Cutover.h"
#include "CutoverManifestTransport.h"

#include <QString>

namespace Qupil {

/*!
    Coordinates one cutover manifest through a conditional remote transport.

    The coordinator reuses the Cutover state machine and the shared strict JSON
    codec. It never deletes, never retries a write automatically and never
    treats a write response alone as confirmation: after every write attempt it
    reads the remote state once more and validates it.

    This class only coordinates the manifest. A committed manifest is not a
    permission to activate Qupil-Sync2 or to migrate production data.
*/
class CutoverManifestCoordinator
{
public:
    enum class Outcome
    {
        Prepared,       //!< the requested generation is prepared
        Committed,      //!< the requested generation is committed
        Conflict,       //!< a readable remote state prevents the requested transition
        InvalidRequest, //!< the local spec or policy is invalid; no transport access
        InvalidRemote,  //!< the remote manifest is malformed or invalid under the policy
        Unavailable,    //!< the state could not be established or confirmed
    };

    struct Result
    {
        Outcome outcome = Outcome::Unavailable;
        //! This call's conditional write returned Written and the requested state was confirmed.
        bool wrote = false;
        Cutover::Manifest manifest;
        QString error;

        bool succeeded() const { return outcome == Outcome::Prepared || outcome == Outcome::Committed; }
    };

    CutoverManifestCoordinator(CutoverManifestTransport *transport, CutoverPolicy policy);

    //! Prepares exactly the requested spec. An identical prepared or committed
    //! manifest is accepted idempotently; a different one is never overwritten.
    Result prepare(const CutoverSpec &spec);

    //! Commits only the same complete spec from Prepared. An identical committed
    //! manifest is accepted idempotently; a different one is never replaced.
    Result commit(const CutoverSpec &expectedSpec);

private:
    bool decodeRemote(const CutoverManifestTransport::ReadResult &read, Result *result);
    Result reconcilePrepare(const CutoverSpec &spec,
                            CutoverManifestTransport::WriteState writeState,
                            const QString &writeError);
    Result reconcileCommit(const CutoverSpec &expectedSpec,
                           CutoverManifestTransport::WriteState writeState,
                           const QString &writeError);

    CutoverManifestTransport *m_transport = nullptr;
    CutoverPolicy m_policy;
};

} // namespace Qupil
