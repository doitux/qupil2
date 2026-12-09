// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "CutoverManifestCoordinator.h"

#include "CutoverManifestCodec.h"

#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

using ReadResult = CutoverManifestTransport::ReadResult;
using WriteState = CutoverManifestTransport::WriteState;

CutoverManifestCoordinator::Result failure(CutoverManifestCoordinator::Outcome outcome,
                                           const QString &error,
                                           const Cutover::Manifest &manifest = {})
{
    CutoverManifestCoordinator::Result result;
    result.outcome = outcome;
    result.error = error;
    result.manifest = manifest;
    return result;
}

QString unavailableError(const QString &readError, const QString &writeError)
{
    if (!readError.isEmpty())
        return readError;
    if (!writeError.isEmpty())
        return writeError;
    return u"The cutover manifest state could not be established."_s;
}

} // namespace

CutoverManifestCoordinator::CutoverManifestCoordinator(CutoverManifestTransport *transport,
                                                       CutoverPolicy policy)
    : m_transport(transport)
    , m_policy(std::move(policy))
{
}

CutoverManifestCoordinator::Result CutoverManifestCoordinator::prepare(const CutoverSpec &spec)
{
    Cutover local;
    QString error;
    if (!local.prepare(spec, m_policy, &error))
        return failure(Outcome::InvalidRequest, error);

    const QByteArray preparedData = CutoverManifestCodec::encode(local.manifest());
    if (preparedData.size() > CutoverManifestCodec::MaxBytes)
        return failure(Outcome::InvalidRequest, u"The serialized cutover manifest is too large."_s);

    if (!m_transport)
        return failure(Outcome::Unavailable, u"No cutover manifest transport is configured."_s);

    const ReadResult first = m_transport->read();
    if (first.state == CutoverManifestTransport::ReadState::Unavailable)
        return failure(Outcome::Unavailable, unavailableError(first.error, {}));
    if (first.state == CutoverManifestTransport::ReadState::Found) {
        Result result;
        if (!decodeRemote(first, &result))
            return result;
        if (result.manifest.spec != spec) {
            result.outcome = Outcome::Conflict;
            result.error = u"Another cutover generation or a different spec is already stored."_s;
            return result;
        }
        if (result.manifest.state == Cutover::State::Prepared) {
            result.outcome = Outcome::Prepared;
            return result;
        }
        if (result.manifest.state == Cutover::State::Committed) {
            result.outcome = Outcome::Committed;
            return result;
        }
        return failure(Outcome::InvalidRemote, u"Unknown cutover manifest state."_s);
    }

    const CutoverManifestTransport::WriteResult write = m_transport->createIfAbsent(preparedData);
    return reconcilePrepare(spec, write.state, write.error);
}

CutoverManifestCoordinator::Result CutoverManifestCoordinator::commit(const CutoverSpec &expectedSpec)
{
    Cutover local;
    QString error;
    if (!local.prepare(expectedSpec, m_policy, &error))
        return failure(Outcome::InvalidRequest, error);
    if (!local.commit(m_policy, expectedSpec.id, &error))
        return failure(Outcome::InvalidRequest, error);

    const QByteArray committedData = CutoverManifestCodec::encode(local.manifest());
    if (committedData.size() > CutoverManifestCodec::MaxBytes)
        return failure(Outcome::InvalidRequest, u"The serialized cutover manifest is too large."_s);

    if (!m_transport)
        return failure(Outcome::Unavailable, u"No cutover manifest transport is configured."_s);

    const ReadResult first = m_transport->read();
    if (first.state == CutoverManifestTransport::ReadState::Unavailable)
        return failure(Outcome::Unavailable, unavailableError(first.error, {}));
    if (first.state == CutoverManifestTransport::ReadState::Missing) {
        return failure(Outcome::Conflict,
                       u"There is no prepared cutover manifest to commit."_s);
    }

    Result result;
    if (!decodeRemote(first, &result))
        return result;
    if (result.manifest.spec != expectedSpec) {
        result.outcome = Outcome::Conflict;
        result.error = u"Another cutover generation or a different spec is already stored."_s;
        return result;
    }
    if (result.manifest.state == Cutover::State::Committed) {
        result.outcome = Outcome::Committed;
        return result;
    }

    if (result.manifest.state != Cutover::State::Prepared) {
        return failure(Outcome::InvalidRemote, u"Unknown cutover manifest state."_s,
                       result.manifest);
    }

    Cutover remote;
    if (!remote.adopt(result.manifest, m_policy, &error)) {
        return failure(Outcome::InvalidRemote, error, result.manifest);
    }
    if (!remote.commit(m_policy, expectedSpec.id, &error)) {
        return failure(Outcome::Conflict, error, result.manifest);
    }

    const QByteArray data = CutoverManifestCodec::encode(remote.manifest());
    if (data.size() > CutoverManifestCodec::MaxBytes) {
        return failure(Outcome::InvalidRequest,
                       u"The serialized cutover manifest is too large."_s, result.manifest);
    }

    const CutoverManifestTransport::WriteResult write =
        m_transport->replaceIfRevision(data, first.revision);
    return reconcileCommit(expectedSpec, write.state, write.error);
}

bool CutoverManifestCoordinator::decodeRemote(const CutoverManifestTransport::ReadResult &read,
                                              Result *result)
{
    if (read.revision.isEmpty()) {
        *result = failure(Outcome::Unavailable,
                          u"The cutover manifest transport returned no revision."_s);
        return false;
    }

    const CutoverManifestCodec::DecodeResult decoded =
        CutoverManifestCodec::decode(read.data, m_policy);
    if (!decoded.loaded()) {
        *result = failure(Outcome::InvalidRemote, decoded.error);
        return false;
    }

    result->manifest = decoded.manifest;
    return true;
}

CutoverManifestCoordinator::Result CutoverManifestCoordinator::reconcilePrepare(
    const CutoverSpec &spec, CutoverManifestTransport::WriteState writeState,
    const QString &writeError)
{
    const ReadResult after = m_transport->read();
    if (after.state == CutoverManifestTransport::ReadState::Unavailable)
        return failure(Outcome::Unavailable, unavailableError(after.error, writeError));
    if (after.state == CutoverManifestTransport::ReadState::Missing) {
        if (writeState == WriteState::Written) {
            return failure(Outcome::Unavailable,
                           u"The transport reported a successful create, but the cutover manifest is missing."_s);
        }
        if (writeState == WriteState::Conflict) {
            return failure(Outcome::Conflict,
                           u"The conditional create conflicted, and the cutover manifest is now missing."_s);
        }
        QString message =
            u"The conditional create was not confirmed; the cutover manifest is still missing."_s;
        if (!writeError.isEmpty())
            message += u" %1"_s.arg(writeError);
        return failure(Outcome::Unavailable, message);
    }

    Result result;
    if (!decodeRemote(after, &result))
        return result;
    if (result.manifest.spec != spec) {
        result.outcome = Outcome::Conflict;
        result.error = u"Another cutover generation or a different spec is already stored."_s;
        return result;
    }
    if (result.manifest.state == Cutover::State::Prepared) {
        result.outcome = Outcome::Prepared;
        result.wrote = writeState == WriteState::Written;
        return result;
    }
    if (result.manifest.state == Cutover::State::Committed) {
        result.outcome = Outcome::Committed;
        result.wrote = writeState == WriteState::Written;
        return result;
    }
    return failure(Outcome::InvalidRemote, u"Unknown cutover manifest state."_s,
                   result.manifest);
}

CutoverManifestCoordinator::Result CutoverManifestCoordinator::reconcileCommit(
    const CutoverSpec &expectedSpec, CutoverManifestTransport::WriteState writeState,
    const QString &writeError)
{
    const ReadResult after = m_transport->read();
    if (after.state == CutoverManifestTransport::ReadState::Unavailable)
        return failure(Outcome::Unavailable, unavailableError(after.error, writeError));
    if (after.state == CutoverManifestTransport::ReadState::Missing) {
        return failure(Outcome::Conflict,
                       u"The cutover manifest disappeared; the commit is not confirmed."_s);
    }

    Result result;
    if (!decodeRemote(after, &result))
        return result;
    if (result.manifest.spec != expectedSpec) {
        result.outcome = Outcome::Conflict;
        result.error = u"Another cutover generation or a different spec is already stored."_s;
        return result;
    }
    if (result.manifest.state == Cutover::State::Committed) {
        result.outcome = Outcome::Committed;
        result.wrote = writeState == WriteState::Written;
        return result;
    }
    if (result.manifest.state == Cutover::State::Prepared) {
        result.outcome = Outcome::Conflict;
        if (writeState == WriteState::Written) {
            result.error = u"The transport reported a successful commit, but the cutover manifest is still prepared."_s;
        } else if (writeState == WriteState::Conflict) {
            result.error = u"Another writer changed the cutover manifest; it is still prepared."_s;
        } else {
            result.error =
                u"The conditional commit was not confirmed; the cutover manifest is still prepared."_s;
            if (!writeError.isEmpty())
                result.error += u" %1"_s.arg(writeError);
        }
        return result;
    }
    return failure(Outcome::InvalidRemote, u"Unknown cutover manifest state."_s,
                   result.manifest);
}

} // namespace Qupil
