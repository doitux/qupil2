// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "EpochActivation.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMap>
#include <QSet>

#include <algorithm>
#include <limits>

#include "Crypto.h"
#include "Database.h"
#include "FolderSync.h"

using namespace Qt::StringLiterals;

namespace Qupil {

const QString EpochActivation::StateVersionKey = u"epoch_state_version"_s;
const QString EpochActivation::CurrentKey = u"epoch_current"_s;
const QString EpochActivation::ExpectedKey = u"epoch_expected_devices"_s;
const QString EpochActivation::DocumentsKey = u"epoch_documents"_s;
const QString EpochActivation::CertificateKey = u"epoch_certificate"_s;
const QString EpochActivation::OwnClaimsKey = u"epoch_own_claims"_s;

namespace {

constexpr int DocumentVersion = 1;
const QByteArray kProposalKind = "epoch-proposal";
const QByteArray kClaimKind = "epoch-claim";

QString text(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toBase64());
}

QByteArray bytes(const QJsonValue &value)
{
    if (!value.isString())
        return {};
    return QByteArray::fromBase64(value.toString().toLatin1());
}

std::optional<QByteArray> certificateProposalHash(const QByteArray &certificate, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument parsed = QJsonDocument::fromJson(certificate, &parseError);
    if (parseError.error != QJsonParseError::NoError || !parsed.isObject()
        || parsed.object().value(u"v"_s).toInt() != DocumentVersion) {
        if (error)
            *error = u"the epoch certificate is malformed"_s;
        return std::nullopt;
    }
    const QByteArray proposalDocument = bytes(parsed.object().value(u"proposal"_s));
    const auto body = EpochIdentity::verifyDocument(proposalDocument, error);
    if (!body)
        return std::nullopt;
    const auto proposal = EpochProposal::fromBody(*body, error);
    if (!proposal)
        return std::nullopt;
    return proposal->contentHash();
}

QJsonArray stringsToJson(const QStringList &values)
{
    QJsonArray array;
    for (const QString &value : values)
        array.append(value);
    return array;
}

QStringList stringsFromJson(const QJsonValue &value)
{
    QStringList out;
    for (const QJsonValue &item : value.toArray())
        if (item.isString())
            out << item.toString();
    return out;
}

QJsonArray devicesToJson(const QList<EpochDevice> &devices)
{
    QJsonArray array;
    for (const EpochDevice &device : devices)
        array.append(device.toJson());
    return array;
}

std::optional<QList<EpochDevice>> devicesFromJson(const QJsonValue &value, QString *error)
{
    QList<EpochDevice> out;
    for (const QJsonValue &item : value.toArray()) {
        if (!item.isObject()) {
            if (error)
                *error = u"the epoch device list is malformed"_s;
            return std::nullopt;
        }
        const auto device = EpochDevice::fromJson(item.toObject());
        if (!device || !device->isValid()) {
            if (error)
                *error = u"the epoch device list contains an invalid device"_s;
            return std::nullopt;
        }
        out << *device;
    }
    std::sort(out.begin(), out.end(), [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
    QSet<QString> ids;
    for (const EpochDevice &device : std::as_const(out)) {
        if (ids.contains(device.id)) {
            if (error)
                *error = u"the epoch device list contains a duplicate device"_s;
            return std::nullopt;
        }
        ids.insert(device.id);
    }
    return out;
}

bool sameDevices(const QList<EpochDevice> &a, const QList<EpochDevice> &b)
{
    if (a.size() != b.size())
        return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (!(a.at(i) == b.at(i)))
            return false;
    return true;
}

QStringList requiredFromJson(const QJsonValue &value)
{
    return EpochIdentity::normalizedCapabilities(stringsFromJson(value));
}

} // namespace

// ---------------------------------------------------------------------------- device and baseline

bool EpochDevice::isValid() const
{
    return !id.isEmpty() && publicKey.size() == Crypto::KeySize;
}

QJsonObject EpochDevice::toJson() const
{
    return { { u"id"_s, id }, { u"publicKey"_s, text(publicKey) } };
}

std::optional<EpochDevice> EpochDevice::fromJson(const QJsonObject &object)
{
    EpochDevice device;
    device.id = object.value(u"id"_s).toString();
    device.publicKey = bytes(object.value(u"publicKey"_s));
    if (!device.isValid())
        return std::nullopt;
    return device;
}

bool EpochBaseline::isValid() const
{
    return dataHash.size() == 32 && versionVectorHash.size() == 32 && schemaVersion >= 1;
}

QJsonObject EpochBaseline::toJson() const
{
    return { { u"dataHash"_s, text(dataHash) },
             { u"versionVectorHash"_s, text(versionVectorHash) },
             { u"schemaVersion"_s, schemaVersion } };
}

std::optional<EpochBaseline> EpochBaseline::fromJson(const QJsonObject &object)
{
    EpochBaseline baseline;
    baseline.dataHash = bytes(object.value(u"dataHash"_s));
    baseline.versionVectorHash = bytes(object.value(u"versionVectorHash"_s));
    baseline.schemaVersion = object.value(u"schemaVersion"_s).toInt();
    if (!baseline.isValid())
        return std::nullopt;
    return baseline;
}

QByteArray EpochBaseline::hashVersionVector(const VersionVector &versions)
{
    QList<QString> origins = versions.keys();
    std::sort(origins.begin(), origins.end());
    QByteArray canonical;
    for (const QString &origin : std::as_const(origins)) {
        canonical += origin.toUtf8();
        canonical += '\n';
        canonical += QByteArray::number(versions.value(origin));
        canonical += '\n';
    }
    return Crypto::hash(canonical, 32);
}

// ---------------------------------------------------------------------------- proposal

bool EpochProposal::isValid() const
{
    if (epoch < 1 || previousEpoch < 0 || epoch != previousEpoch + 1 || devices.isEmpty()
        || proposer.isEmpty() || proposerPublicKey.size() != Crypto::KeySize || createdAt.isEmpty()
        || nonce.isEmpty() || !baseline.isValid())
        return false;

    bool proposerFound = false;
    QSet<QString> ids;
    for (const EpochDevice &device : devices) {
        if (!device.isValid() || ids.contains(device.id))
            return false;
        ids.insert(device.id);
        if (device.id == proposer) {
            proposerFound = true;
            if (device.publicKey != proposerPublicKey)
                return false;
        }
    }
    return proposerFound;
}

QJsonObject EpochProposal::body() const
{
    return {
        { u"v"_s, DocumentVersion },
        { u"kind"_s, QString::fromLatin1(kProposalKind) },
        { u"device"_s, proposer },
        { u"publicKey"_s, text(proposerPublicKey) },
        { u"epoch"_s, epoch },
        { u"previousEpoch"_s, previousEpoch },
        { u"devices"_s, devicesToJson(devices) },
        { u"baseline"_s, baseline.toJson() },
        { u"requiredCapabilities"_s, stringsToJson(EpochIdentity::normalizedCapabilities(requiredCapabilities)) },
        { u"createdAt"_s, createdAt },
        { u"nonce"_s, nonce },
    };
}

std::optional<EpochProposal> EpochProposal::fromBody(const QJsonObject &body, QString *error)
{
    const auto reject = [error](const QString &text) {
        if (error)
            *error = text;
        return std::nullopt;
    };
    if (body.value(u"v"_s).toInt() != DocumentVersion
        || body.value(u"kind"_s).toString() != QString::fromLatin1(kProposalKind))
        return reject(u"the epoch proposal has an unsupported format"_s);

    EpochProposal proposal;
    proposal.epoch = body.value(u"epoch"_s).toInt();
    proposal.previousEpoch = body.value(u"previousEpoch"_s).toInt();
    const auto devices = devicesFromJson(body.value(u"devices"_s), error);
    if (!devices)
        return std::nullopt;
    proposal.devices = *devices;
    const auto baseline = EpochBaseline::fromJson(body.value(u"baseline"_s).toObject());
    if (!baseline)
        return reject(u"the epoch proposal has no valid baseline"_s);
    proposal.baseline = *baseline;
    proposal.requiredCapabilities = requiredFromJson(body.value(u"requiredCapabilities"_s));
    proposal.proposer = body.value(u"device"_s).toString();
    proposal.proposerPublicKey = bytes(body.value(u"publicKey"_s));
    proposal.createdAt = body.value(u"createdAt"_s).toString();
    proposal.nonce = body.value(u"nonce"_s).toString();
    if (!proposal.isValid())
        return reject(u"the epoch proposal is incomplete"_s);
    // Only canonical documents are accepted: the content hash must be the hash
    // of the exact signed bytes, not of a re-normalized variant.
    if (EpochIdentity::canonicalBody(proposal.body()) != EpochIdentity::canonicalBody(body))
        return reject(u"the epoch proposal is not canonical"_s);
    return proposal;
}

QByteArray EpochProposal::contentHash() const
{
    return EpochIdentity::bodyHash(body());
}

QByteArray EpochProposal::signedDocument(const EpochIdentity &identity, QString *error) const
{
    if (!isValid()) {
        if (error)
            *error = u"the epoch proposal is incomplete"_s;
        return {};
    }
    if (identity.deviceId != proposer || identity.publicKey != proposerPublicKey) {
        if (error)
            *error = u"the epoch proposal belongs to another device"_s;
        return {};
    }
    return identity.signBody(body(), error);
}

// ---------------------------------------------------------------------------- claim

bool EpochClaim::isValid() const
{
    return epoch >= 1 && proposalHash.size() == 32 && baseline.isValid() && !deviceId.isEmpty()
           && publicKey.size() == Crypto::KeySize && !createdAt.isEmpty();
}

QJsonObject EpochClaim::body() const
{
    return {
        { u"v"_s, DocumentVersion },
        { u"kind"_s, QString::fromLatin1(kClaimKind) },
        { u"device"_s, deviceId },
        { u"publicKey"_s, text(publicKey) },
        { u"epoch"_s, epoch },
        { u"proposalHash"_s, text(proposalHash) },
        { u"baseline"_s, baseline.toJson() },
        { u"capabilities"_s, stringsToJson(EpochIdentity::normalizedCapabilities(capabilities)) },
        { u"createdAt"_s, createdAt },
    };
}

std::optional<EpochClaim> EpochClaim::fromBody(const QJsonObject &body, QString *error)
{
    const auto reject = [error](const QString &text) {
        if (error)
            *error = text;
        return std::nullopt;
    };
    if (body.value(u"v"_s).toInt() != DocumentVersion
        || body.value(u"kind"_s).toString() != QString::fromLatin1(kClaimKind))
        return reject(u"the epoch claim has an unsupported format"_s);

    EpochClaim claim;
    claim.epoch = body.value(u"epoch"_s).toInt();
    claim.proposalHash = bytes(body.value(u"proposalHash"_s));
    const auto baseline = EpochBaseline::fromJson(body.value(u"baseline"_s).toObject());
    if (!baseline)
        return reject(u"the epoch claim has no valid baseline"_s);
    claim.baseline = *baseline;
    claim.capabilities = requiredFromJson(body.value(u"capabilities"_s));
    claim.deviceId = body.value(u"device"_s).toString();
    claim.publicKey = bytes(body.value(u"publicKey"_s));
    claim.createdAt = body.value(u"createdAt"_s).toString();
    if (!claim.isValid())
        return reject(u"the epoch claim is incomplete"_s);
    if (EpochIdentity::canonicalBody(claim.body()) != EpochIdentity::canonicalBody(body))
        return reject(u"the epoch claim is not canonical"_s);
    return claim;
}

QByteArray EpochClaim::signedDocument(const EpochIdentity &identity, QString *error) const
{
    if (!isValid()) {
        if (error)
            *error = u"the epoch claim is incomplete"_s;
        return {};
    }
    if (identity.deviceId != deviceId || identity.publicKey != publicKey) {
        if (error)
            *error = u"the epoch claim belongs to another device"_s;
        return {};
    }
    return identity.signBody(body(), error);
}

// ---------------------------------------------------------------------------- activation

EpochActivation::EpochActivation(const QList<EpochDevice> &expectedDevices, int currentEpoch)
    : m_expected(expectedDevices)
    , m_currentEpoch(std::max(0, currentEpoch))
{
    std::sort(m_expected.begin(), m_expected.end(),
              [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
}

void EpochActivation::setExpectedDevices(const QList<EpochDevice> &devices)
{
    m_expected = devices;
    std::sort(m_expected.begin(), m_expected.end(),
              [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
}

void EpochActivation::setCurrentEpoch(int epoch)
{
    m_currentEpoch = std::max(0, epoch);
}

QList<EpochProposal> EpochActivation::parsedProposals(QString *error) const
{
    // Exactly one proposal per expected device and epoch. Once all expected
    // proposals are visible, the set is stable and no later replacement can
    // change the deterministic winner under a device that already confirmed it.
    QMap<QString, EpochProposal> byDevice;
    for (const QByteArray &document : m_documents) {
        const auto body = EpochIdentity::verifyDocument(document, error);
        if (!body)
            return {};
        if (body->value(u"kind"_s).toString() != QString::fromLatin1(kProposalKind))
            continue;
        const auto proposal = EpochProposal::fromBody(*body, error);
        if (!proposal)
            return {};
        if (proposal->epoch != m_currentEpoch + 1 || proposal->previousEpoch != m_currentEpoch) {
            if (error)
                *error = u"the epoch proposal belongs to another epoch"_s;
            return {};
        }
        if (!sameDevices(proposal->devices, m_expected)) {
            if (error)
                *error = u"the epoch proposal has a different expected device set"_s;
            return {};
        }
        if (byDevice.contains(proposal->proposer)) {
            if (error)
                *error = u"a device published more than one proposal for this epoch"_s;
            return {};
        }
        byDevice.insert(proposal->proposer, *proposal);
    }
    QList<EpochProposal> out = byDevice.values();
    std::sort(out.begin(), out.end(),
              [](const EpochProposal &a, const EpochProposal &b) { return a.contentHash() < b.contentHash(); });
    return out;
}

QList<EpochClaim> EpochActivation::parsedClaims(QString *error) const
{
    QList<EpochClaim> out;
    for (const QByteArray &document : m_documents) {
        const auto body = EpochIdentity::verifyDocument(document, error);
        if (!body)
            return {};
        if (body->value(u"kind"_s).toString() != QString::fromLatin1(kClaimKind))
            continue;
        const auto claim = EpochClaim::fromBody(*body, error);
        if (!claim)
            return {};
        if (claim->epoch != m_currentEpoch + 1) {
            if (error)
                *error = u"the epoch claim belongs to another epoch"_s;
            return {};
        }
        bool known = false;
        for (const EpochDevice &device : std::as_const(m_expected)) {
            if (device.id == claim->deviceId) {
                known = true;
                if (device.publicKey != claim->publicKey) {
                    if (error)
                        *error = u"the epoch claim uses a different device key"_s;
                    return {};
                }
                break;
            }
        }
        if (!known) {
            if (error)
                *error = u"the epoch claim comes from an unexpected device"_s;
            return {};
        }
        out << *claim;
    }
    QMap<QString, QByteArray> committed;
    for (const EpochClaim &claim : std::as_const(out)) {
        const auto existing = committed.constFind(claim.deviceId);
        if (existing != committed.cend() && *existing != claim.proposalHash) {
            if (error)
                *error = u"a device confirmed two different epoch proposals"_s;
            return {};
        }
        committed.insert(claim.deviceId, claim.proposalHash);
    }
    return out;
}

bool EpochActivation::verifyClaimAgainstProposal(const EpochClaim &claim, const EpochProposal &proposal,
                                                 QString *error) const
{
    if (claim.epoch != proposal.epoch || claim.proposalHash != proposal.contentHash()
        || claim.baseline.dataHash != proposal.baseline.dataHash
        || claim.baseline.versionVectorHash != proposal.baseline.versionVectorHash
        || claim.baseline.schemaVersion != proposal.baseline.schemaVersion) {
        if (error)
            *error = u"the epoch claim does not match the proposal baseline"_s;
        return false;
    }
    for (const QString &required : proposal.requiredCapabilities) {
        if (!claim.capabilities.contains(required)) {
            if (error)
                *error = u"a device is missing a required epoch capability"_s;
            return false;
        }
    }
    return true;
}

bool EpochActivation::hasConflict(QString *error) const
{
    if (m_currentEpoch < 0) {
        if (error)
            *error = u"the local epoch is invalid"_s;
        return true;
    }
    if (!m_certificate.isEmpty()) {
        if (!verifyCertificate(m_certificate, m_expected, m_currentEpoch, error))
            return true;
        const auto certificateHash = certificateProposalHash(m_certificate, error);
        const auto own = m_ownClaims.constFind(m_currentEpoch);
        if (!certificateHash || (own != m_ownClaims.cend() && *own != *certificateHash)) {
            if (error && error->isEmpty())
                *error = u"the active epoch certificate does not match the local commitment"_s;
            return true;
        }
    } else if (m_currentEpoch > 0) {
        if (error)
            *error = u"the active epoch has no certificate"_s;
        return true;
    }

    QString parseError;
    const QList<EpochProposal> proposals = parsedProposals(&parseError);
    if (!parseError.isEmpty()) {
        if (error)
            *error = parseError;
        return true;
    }
    const QList<EpochClaim> claims = parsedClaims(&parseError);
    if (!parseError.isEmpty()) {
        if (error)
            *error = parseError;
        return true;
    }

    for (const EpochClaim &claim : claims) {
        for (const EpochProposal &proposal : proposals) {
            if (claim.proposalHash == proposal.contentHash()) {
                QString mismatch;
                if (!verifyClaimAgainstProposal(claim, proposal, &mismatch)) {
                    if (error)
                        *error = mismatch;
                    return true;
                }
            }
        }
    }

    int fullSupport = 0;
    for (const EpochProposal &proposal : proposals) {
        QSet<QString> confirmed;
        for (const EpochClaim &claim : claims) {
            if (claim.proposalHash != proposal.contentHash())
                continue;
            if (verifyClaimAgainstProposal(claim, proposal, nullptr))
                confirmed.insert(claim.deviceId);
        }
        if (confirmed.size() == m_expected.size())
            ++fullSupport;
    }
    if (fullSupport > 1) {
        if (error)
            *error = u"more than one epoch proposal has full support"_s;
        return true;
    }
    return false;
}

EpochActivation::Status EpochActivation::status() const
{
    Status status;
    status.currentEpoch = m_currentEpoch;
    QString conflict;
    if (hasConflict(&conflict)) {
        status.phase = Phase::Conflict;
        status.error = conflict;
        return status;
    }

    QString parseError;
    const QList<EpochProposal> proposals = parsedProposals(&parseError);
    if (!parseError.isEmpty()) {
        status.phase = Phase::Conflict;
        status.error = parseError;
        return status;
    }
    if (proposals.isEmpty()) {
        status.phase = m_currentEpoch > 0 ? Phase::Active : Phase::Legacy;
        return status;
    }

    status.candidateEpoch = m_currentEpoch + 1;
    QSet<QString> proposing;
    for (const EpochProposal &proposal : proposals)
        proposing.insert(proposal.proposer);
    for (const EpochDevice &device : m_expected)
        if (!proposing.contains(device.id))
            status.missingProposals << device.id;
    std::sort(status.missingProposals.begin(), status.missingProposals.end());
    if (!status.missingProposals.isEmpty()) {
        status.phase = Phase::CollectingProposals;
        return status;
    }

    const EpochProposal &winner = proposals.first();
    status.proposalHash = winner.contentHash();
    const QList<EpochClaim> claims = parsedClaims(&parseError);
    if (!parseError.isEmpty()) {
        status.phase = Phase::Conflict;
        status.error = parseError;
        return status;
    }
    QSet<QString> confirmed;
    for (const EpochClaim &claim : claims) {
        if (claim.proposalHash != winner.contentHash())
            continue;
        if (!verifyClaimAgainstProposal(claim, winner, nullptr))
            continue;
        confirmed.insert(claim.deviceId);
    }
    for (const EpochDevice &device : m_expected)
        if (!confirmed.contains(device.id))
            status.missingClaims << device.id;
    std::sort(status.missingClaims.begin(), status.missingClaims.end());
    status.phase = status.missingClaims.isEmpty() ? Phase::Ready : Phase::CollectingClaims;
    return status;
}

std::optional<EpochProposal> EpochActivation::winningProposal(QString *error) const
{
    QString parseError;
    const QList<EpochProposal> proposals = parsedProposals(&parseError);
    if (!parseError.isEmpty()) {
        if (error)
            *error = parseError;
        return std::nullopt;
    }
    if (proposals.isEmpty()) {
        if (error)
            *error = u"no epoch proposal is visible"_s;
        return std::nullopt;
    }
    QSet<QString> proposing;
    for (const EpochProposal &proposal : proposals)
        proposing.insert(proposal.proposer);
    for (const EpochDevice &device : m_expected) {
        if (!proposing.contains(device.id)) {
            if (error)
                *error = u"not every expected device has proposed the epoch"_s;
            return std::nullopt;
        }
    }
    return proposals.first();
}

bool EpochActivation::addProposalDocument(const QByteArray &document, QString *error)
{
    const auto body = EpochIdentity::verifyDocument(document, error);
    if (!body)
        return false;
    if (body->value(u"kind"_s).toString() != QString::fromLatin1(kProposalKind)) {
        if (error)
            *error = u"the document is not an epoch proposal"_s;
        return false;
    }
    const auto proposal = EpochProposal::fromBody(*body, error);
    if (!proposal)
        return false;
    if (proposal->epoch <= m_currentEpoch || proposal->epoch > m_currentEpoch + 1) {
        // Historical documents of an already active epoch and documents for a
        // later transition are kept out of the current decision. They are not
        // a conflict; a later product path can load them for their own epoch.
        return true;
    }
    if (!sameDevices(proposal->devices, m_expected)) {
        if (error)
            *error = u"the epoch proposal has a different expected device set"_s;
        return false;
    }
    if (m_documents.contains(document))
        return true;
    for (const QByteArray &existingDocument : std::as_const(m_documents)) {
        const auto existingBody = EpochIdentity::verifyDocument(existingDocument, nullptr);
        if (!existingBody || existingBody->value(u"kind"_s).toString() != QString::fromLatin1(kProposalKind))
            continue;
        const auto existing = EpochProposal::fromBody(*existingBody, nullptr);
        if (existing && existing->proposer == proposal->proposer && existing->epoch == proposal->epoch) {
            if (error)
                *error = u"this device already published a proposal for this epoch"_s;
            return false;
        }
    }
    m_documents << document;
    return true;
}

bool EpochActivation::addClaimDocument(const QByteArray &document, QString *error)
{
    const auto body = EpochIdentity::verifyDocument(document, error);
    if (!body)
        return false;
    if (body->value(u"kind"_s).toString() != QString::fromLatin1(kClaimKind)) {
        if (error)
            *error = u"the document is not an epoch claim"_s;
        return false;
    }
    const auto claim = EpochClaim::fromBody(*body, error);
    if (!claim)
        return false;
    if (claim->epoch <= m_currentEpoch || claim->epoch > m_currentEpoch + 1)
        return true;   // historical or later transition: not part of this decision
    bool known = false;
    for (const EpochDevice &device : std::as_const(m_expected)) {
        if (device.id == claim->deviceId) {
            known = true;
            if (device.publicKey != claim->publicKey) {
                if (error)
                    *error = u"the epoch claim uses a different device key"_s;
                return false;
            }
            break;
        }
    }
    if (!known) {
        if (error)
            *error = u"the epoch claim comes from an unexpected device"_s;
        return false;
    }
    if (m_documents.contains(document))
        return true;
    m_documents << document;
    return true;
}

int EpochActivation::importDocuments(const QList<QByteArray> &documents, QString *error)
{
    int accepted = 0;
    for (const QByteArray &document : documents) {
        const auto body = EpochIdentity::verifyDocument(document, error);
        if (!body)
            return -1;
        const QString kind = body->value(u"kind"_s).toString();
        if (kind == QString::fromLatin1(kProposalKind)) {
            if (!addProposalDocument(document, error))
                return -1;
        } else if (kind == QString::fromLatin1(kClaimKind)) {
            if (!addClaimDocument(document, error))
                return -1;
        } else {
            if (error)
                *error = u"an unknown epoch document kind was received"_s;
            return -1;
        }
        ++accepted;
    }
    return accepted;
}

QByteArray EpochActivation::claimDocument(const EpochIdentity &identity, const EpochBaseline &baseline,
                                          const QStringList &capabilities, QString *error)
{
    bool expected = false;
    for (const EpochDevice &device : std::as_const(m_expected)) {
        if (device.id == identity.deviceId && device.publicKey == identity.publicKey) {
            expected = true;
            break;
        }
    }
    if (!expected) {
        if (error)
            *error = u"this device is not part of the expected epoch device set"_s;
        return {};
    }
    const auto winner = winningProposal(error);
    if (!winner)
        return {};
    const QByteArray winnerHash = winner->contentHash();

    const auto committed = m_ownClaims.constFind(winner->epoch);
    if (committed != m_ownClaims.cend() && *committed != winnerHash) {
        if (error)
            *error = u"this device already committed to another proposal for this epoch"_s;
        return {};
    }

    // Also inspect claims that arrived from remote storage but belong to this
    // device. A different proposal is the same forbidden switch.
    QByteArray existingOwnClaim;
    for (const QByteArray &document : std::as_const(m_documents)) {
        const auto body = EpochIdentity::verifyDocument(document, nullptr);
        if (!body || body->value(u"kind"_s).toString() != QString::fromLatin1(kClaimKind))
            continue;
        const auto claim = EpochClaim::fromBody(*body, nullptr);
        if (!claim || claim->deviceId != identity.deviceId || claim->epoch != winner->epoch)
            continue;
        if (claim->proposalHash != winnerHash) {
            if (error)
                *error = u"this device already committed to another proposal for this epoch"_s;
            return {};
        }
        existingOwnClaim = document;
    }
    if (!existingOwnClaim.isEmpty()) {
        m_ownClaims.insert(winner->epoch, winnerHash);
        return existingOwnClaim;
    }

    if (winner->baseline.dataHash != baseline.dataHash
        || winner->baseline.versionVectorHash != baseline.versionVectorHash
        || winner->baseline.schemaVersion != baseline.schemaVersion) {
        if (error)
            *error = u"this device is not on the proposed epoch baseline"_s;
        return {};
    }
    const QStringList supported = EpochIdentity::normalizedCapabilities(capabilities);
    for (const QString &required : winner->requiredCapabilities) {
        if (!supported.contains(required)) {
            if (error)
                *error = u"this device does not support every required epoch capability"_s;
            return {};
        }
    }
    EpochClaim claim;
    claim.epoch = winner->epoch;
    claim.proposalHash = winnerHash;
    claim.baseline = winner->baseline;
    claim.capabilities = supported;
    claim.deviceId = identity.deviceId;
    claim.publicKey = identity.publicKey;
    claim.createdAt = winner->createdAt;   // deterministic: repeated claims are byte-identical
    const QByteArray document = claim.signedDocument(identity, error);
    if (document.isEmpty())
        return {};
    m_ownClaims.insert(winner->epoch, winnerHash);
    if (!m_documents.contains(document))
        m_documents << document;
    return document;
}

QByteArray EpochActivation::claimDocumentPersisted(Database &db, const EpochIdentity &identity,
                                                    const EpochBaseline &baseline,
                                                    const QStringList &capabilities,
                                                    QString *error)
{
    EpochActivation next = *this;
    const QByteArray claim = next.claimDocument(identity, baseline, capabilities, error);
    if (claim.isEmpty())
        return {};
    if (!next.save(db, error)) {
        if (error && error->isEmpty())
            *error = u"the epoch claim was not persisted and must not be published"_s;
        return {};
    }
    *this = next;
    return claim;
}

bool EpochActivation::activate(QByteArray *certificate, QString *error)
{
    const Status current = status();
    if (current.phase != Phase::Ready) {
        if (error)
            *error = current.error.isEmpty() ? u"the epoch is not ready for activation"_s : current.error;
        return false;
    }
    const auto winner = winningProposal(error);
    if (!winner)
        return false;

    QByteArray proposalDocument;
    QList<QByteArray> claimDocuments;
    for (const QByteArray &document : m_documents) {
        const auto body = EpochIdentity::verifyDocument(document, nullptr);
        if (!body)
            continue;
        if (body->value(u"kind"_s).toString() == QString::fromLatin1(kProposalKind)) {
            const auto proposal = EpochProposal::fromBody(*body, nullptr);
            if (proposal && proposal->contentHash() == winner->contentHash())
                proposalDocument = document;
        } else if (body->value(u"kind"_s).toString() == QString::fromLatin1(kClaimKind)) {
            const auto claim = EpochClaim::fromBody(*body, nullptr);
            if (claim && claim->proposalHash == winner->contentHash()
                && verifyClaimAgainstProposal(*claim, *winner, nullptr))
                claimDocuments << document;
        }
    }
    if (proposalDocument.isEmpty()) {
        if (error)
            *error = u"the winning proposal document is missing"_s;
        return false;
    }

    QMap<QString, QByteArray> claimByDevice;
    for (const QByteArray &document : std::as_const(claimDocuments)) {
        const auto body = EpochIdentity::verifyDocument(document, nullptr);
        const auto claim = body ? EpochClaim::fromBody(*body, nullptr) : std::nullopt;
        if (!claim)
            continue;
        claimByDevice.insert(claim->deviceId, document);
    }
    QJsonArray claims;
    for (const EpochDevice &device : m_expected) {
        const auto document = claimByDevice.constFind(device.id);
        if (document == claimByDevice.cend()) {
            if (error)
                *error = u"the activation certificate is incomplete"_s;
            return false;
        }
        claims.append(text(*document));
    }

    const QJsonObject cert {
        { u"v"_s, DocumentVersion },
        { u"proposal"_s, text(proposalDocument) },
        { u"claims"_s, claims },
    };
    const QByteArray encoded = QJsonDocument(cert).toJson(QJsonDocument::Compact);
    if (!verifyCertificate(encoded, m_expected, winner->epoch, error))
        return false;

    m_currentEpoch = winner->epoch;
    m_certificate = encoded;
    m_documents.clear();
    if (certificate)
        *certificate = encoded;
    return true;
}

bool EpochActivation::verifyCertificate(const QByteArray &certificate, const QList<EpochDevice> &expectedDevices,
                                        int currentEpoch, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument parsed = QJsonDocument::fromJson(certificate, &parseError);
    if (parseError.error != QJsonParseError::NoError || !parsed.isObject()
        || parsed.object().value(u"v"_s).toInt() != DocumentVersion) {
        if (error)
            *error = u"the epoch certificate is malformed"_s;
        return false;
    }
    const QJsonObject object = parsed.object();
    const QByteArray proposalDocument = bytes(object.value(u"proposal"_s));
    QList<QByteArray> documents;
    if (proposalDocument.isEmpty()) {
        if (error)
            *error = u"the epoch certificate has no proposal"_s;
        return false;
    }
    const auto proposalBody = EpochIdentity::verifyDocument(proposalDocument, error);
    if (!proposalBody)
        return false;
    const auto proposal = EpochProposal::fromBody(*proposalBody, error);
    if (!proposal || proposal->epoch != currentEpoch) {
        if (error)
            *error = u"the epoch certificate belongs to another epoch"_s;
        return false;
    }
    documents << proposalDocument;
    for (const QJsonValue &value : object.value(u"claims"_s).toArray()) {
        const QByteArray claim = bytes(value);
        if (claim.isEmpty()) {
            if (error)
                *error = u"the epoch certificate has an empty claim"_s;
            return false;
        }
        documents << claim;
    }

    // The certificate deliberately contains the winning proposal only. The
    // full proposal set is an input of the activation decision, not part of
    // the proof that every expected device confirmed this exact proposal.
    EpochActivation check(expectedDevices, proposal->previousEpoch);
    if (!check.addProposalDocument(proposalDocument, error))
        return false;
    QSet<QString> confirmed;
    for (const QByteArray &document : documents) {
        const auto body = EpochIdentity::verifyDocument(document, error);
        if (!body)
            return false;
        if (body->value(u"kind"_s).toString() != QString::fromLatin1(kClaimKind))
            continue;
        const auto claim = EpochClaim::fromBody(*body, error);
        if (!claim || claim->proposalHash != proposal->contentHash()
            || !check.verifyClaimAgainstProposal(*claim, *proposal, error))
            return false;
        if (!check.addClaimDocument(document, error))
            return false;
        confirmed.insert(claim->deviceId);
    }
    if (confirmed.size() != expectedDevices.size()) {
        if (error)
            *error = u"the epoch certificate is not complete"_s;
        return false;
    }
    for (const EpochDevice &device : expectedDevices) {
        if (!confirmed.contains(device.id)) {
            if (error)
                *error = u"the epoch certificate is not complete"_s;
            return false;
        }
    }
    return true;
}

QByteArray EpochActivation::snapshot() const
{
    QJsonArray documents;
    for (const QByteArray &document : m_documents)
        documents.append(text(document));
    QJsonArray ownClaims;
    for (auto it = m_ownClaims.cbegin(); it != m_ownClaims.cend(); ++it) {
        ownClaims.append(QJsonObject {
            { u"epoch"_s, it.key() },
            { u"proposalHash"_s, text(it.value()) },
        });
    }
    const QJsonObject object {
        { u"v"_s, SnapshotVersion },
        { u"current"_s, m_currentEpoch },
        { u"expected"_s, devicesToJson(m_expected) },
        { u"documents"_s, documents },
        { u"certificate"_s, m_certificate.isEmpty() ? QString() : text(m_certificate) },
        { u"ownClaims"_s, ownClaims },
    };
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

std::optional<EpochActivation> EpochActivation::fromSnapshot(const QByteArray &snapshot, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument parsed = QJsonDocument::fromJson(snapshot, &parseError);
    if (parseError.error != QJsonParseError::NoError || !parsed.isObject()) {
        if (error)
            *error = u"the local epoch snapshot is malformed"_s;
        return std::nullopt;
    }
    const QJsonObject object = parsed.object();
    if (object.value(u"v"_s).toInt() != SnapshotVersion) {
        if (error)
            *error = u"the local epoch snapshot has an unsupported version"_s;
        return std::nullopt;
    }
    const auto expected = devicesFromJson(object.value(u"expected"_s), error);
    if (!expected)
        return std::nullopt;
    if (!object.value(u"current"_s).isDouble()) {
        if (error)
            *error = u"the local epoch number is invalid"_s;
        return std::nullopt;
    }
    const double rawCurrent = object.value(u"current"_s).toDouble();
    if (rawCurrent < 0 || rawCurrent > double(std::numeric_limits<int>::max())
        || rawCurrent != double(int(rawCurrent))) {
        if (error)
            *error = u"the local epoch number is invalid"_s;
        return std::nullopt;
    }
    const int current = int(rawCurrent);

    EpochActivation activation(*expected, current);
    const QByteArray certificate = bytes(object.value(u"certificate"_s));
    if (!certificate.isEmpty()) {
        if (current < 1 || !verifyCertificate(certificate, *expected, current, error))
            return std::nullopt;
        activation.m_certificate = certificate;
    } else if (current > 0) {
        if (error)
            *error = u"the active epoch has no certificate"_s;
        return std::nullopt;
    }

    for (const QJsonValue &value : object.value(u"documents"_s).toArray()) {
        const QByteArray document = bytes(value);
        if (document.isEmpty()) {
            if (error)
                *error = u"the local epoch snapshot contains an empty document"_s;
            return std::nullopt;
        }
        const auto body = EpochIdentity::verifyDocument(document, error);
        if (!body)
            return std::nullopt;
        const QString kind = body->value(u"kind"_s).toString();
        if (kind == QString::fromLatin1(kProposalKind)) {
            if (!activation.addProposalDocument(document, error))
                return std::nullopt;
        } else if (kind == QString::fromLatin1(kClaimKind)) {
            if (!activation.addClaimDocument(document, error))
                return std::nullopt;
        } else {
            if (error)
                *error = u"the local epoch snapshot contains an unknown document"_s;
            return std::nullopt;
        }
    }
    for (const QJsonValue &value : object.value(u"ownClaims"_s).toArray()) {
        const QJsonObject entry = value.toObject();
        const int epoch = entry.value(u"epoch"_s).toInt(-1);
        const QByteArray hash = bytes(entry.value(u"proposalHash"_s));
        if (epoch < 0 || hash.size() != 32 || activation.m_ownClaims.contains(epoch)) {
            if (error)
                *error = u"the local epoch snapshot contains an invalid own claim"_s;
            return std::nullopt;
        }
        activation.m_ownClaims.insert(epoch, hash);
    }
    if (activation.status().phase == Phase::Conflict) {
        if (error)
            *error = activation.status().error;
        return std::nullopt;
    }
    return activation;
}

bool EpochActivation::activatePersisted(Database &db, QByteArray *certificate, QString *error)
{
    EpochActivation next = *this;
    QByteArray localCertificate;
    if (!next.activate(&localCertificate, error))
        return false;
    if (!next.save(db, error)) {
        if (error && error->isEmpty())
            *error = u"the epoch certificate was not persisted and must not be published"_s;
        return false;
    }
    *this = next;
    if (certificate)
        *certificate = localCertificate;
    return true;
}

bool EpochActivation::save(Database &db, QString *error) const
{
    QJsonArray documents;
    for (const QByteArray &document : m_documents)
        documents.append(text(document));
    QJsonArray ownClaims;
    for (auto it = m_ownClaims.cbegin(); it != m_ownClaims.cend(); ++it) {
        ownClaims.append(QJsonObject {
            { u"epoch"_s, it.key() },
            { u"proposalHash"_s, text(it.value()) },
        });
    }
    if (!db.transaction()) {
        if (error)
            *error = u"the local epoch state could not be written"_s;
        return false;
    }
    bool ok = db.setMeta(StateVersionKey, QString::number(SnapshotVersion))
              && db.setMeta(CurrentKey, QString::number(m_currentEpoch))
              && db.setMeta(ExpectedKey, QString::fromUtf8(QJsonDocument(devicesToJson(m_expected)).toJson(QJsonDocument::Compact)))
              && db.setMeta(DocumentsKey, QString::fromUtf8(QJsonDocument(documents).toJson(QJsonDocument::Compact)))
              && db.setMeta(CertificateKey, m_certificate.isEmpty() ? QString() : text(m_certificate))
              && db.setMeta(OwnClaimsKey, QString::fromUtf8(QJsonDocument(ownClaims).toJson(QJsonDocument::Compact)));
    if (!ok) {
        db.rollback();
        if (error)
            *error = u"the local epoch state could not be written"_s;
        return false;
    }
    if (!db.commit()) {
        if (error)
            *error = u"the local epoch state could not be committed"_s;
        return false;
    }
    return true;
}

std::optional<EpochActivation> EpochActivation::load(Database &db, QString *error)
{
    if (db.meta(StateVersionKey).isEmpty())
        return std::nullopt;
    if (db.meta(StateVersionKey) != QString::number(SnapshotVersion)) {
        if (error)
            *error = u"the local epoch state has an unsupported version"_s;
        return std::nullopt;
    }
    const QString currentText = db.meta(CurrentKey);
    if (currentText.isEmpty()) {
        if (error)
            *error = u"the local epoch number is missing"_s;
        return std::nullopt;
    }
    for (const QChar c : currentText) {
        if (!c.isDigit()) {
            if (error)
                *error = u"the local epoch number is invalid"_s;
            return std::nullopt;
        }
    }
    bool currentOk = false;
    const int current = currentText.toInt(&currentOk);
    if (!currentOk || current < 0) {
        if (error)
            *error = u"the local epoch number is invalid"_s;
        return std::nullopt;
    }
    QJsonParseError parseError;
    const QJsonDocument expectedDocument = QJsonDocument::fromJson(db.meta(ExpectedKey).toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !expectedDocument.isArray()) {
        if (error)
            *error = u"the local epoch device list is malformed"_s;
        return std::nullopt;
    }
    const QJsonDocument documentsDocument = QJsonDocument::fromJson(db.meta(DocumentsKey).toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !documentsDocument.isArray()) {
        if (error)
            *error = u"the local epoch documents are malformed"_s;
        return std::nullopt;
    }
    const QString ownClaimsText = db.meta(OwnClaimsKey);
    QJsonArray ownClaims;
    if (!ownClaimsText.isEmpty()) {
        const QJsonDocument ownDocument = QJsonDocument::fromJson(ownClaimsText.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !ownDocument.isArray()) {
            if (error)
                *error = u"the local epoch commitments are malformed"_s;
            return std::nullopt;
        }
        ownClaims = ownDocument.array();
    }
    QJsonObject snapshot {
        { u"v"_s, SnapshotVersion },
        { u"current"_s, current },
        { u"expected"_s, expectedDocument.array() },
        { u"documents"_s, documentsDocument.array() },
        { u"certificate"_s, db.meta(CertificateKey) },
        { u"ownClaims"_s, ownClaims },
    };
    return fromSnapshot(QJsonDocument(snapshot).toJson(QJsonDocument::Compact), error);
}

// ---------------------------------------------------------------------------- repository

EpochRepository::EpochRepository(RemoteFolder *remote, QString root)
    : m_remote(remote)
    , m_root(std::move(root))
{
}

QString EpochRepository::relativePath(const QJsonObject &body)
{
    const QString kind = body.value(u"kind"_s).toString();
    const int epoch = body.value(u"epoch"_s).toInt();
    const QByteArray hash = EpochIdentity::bodyHash(body);
    if (epoch < 1 || hash.size() != 32)
        return {};
    if (kind == QString::fromLatin1(kProposalKind))
        return u"epochs/%1/activation/proposals/%2.json"_s.arg(epoch).arg(QString::fromLatin1(hash.toHex()));
    if (kind == QString::fromLatin1(kClaimKind))
        return u"epochs/%1/activation/claims/%2.json"_s.arg(epoch).arg(QString::fromLatin1(hash.toHex()));
    if (kind == u"epoch-baseline"_s)
        return u"epochs/%1/observations/%2.json"_s.arg(epoch).arg(QString::fromLatin1(hash.toHex()));
    if (kind == u"epoch-certificate"_s)
        return u"epochs/%1/activation/certificates/%2.json"_s.arg(epoch).arg(QString::fromLatin1(hash.toHex()));
    return {};
}

bool EpochRepository::publishAt(const QString &path, const QByteArray &document, QString *error)
{
    const QString full = m_root + u'/' + path;
    const auto existing = m_remote->read(full);
    if (existing) {
        if (*existing != document) {
            if (error)
                *error = u"another epoch document already exists at %1"_s.arg(full);
            return false;
        }
        return true;
    }
    if (!m_remote->lastErrorWasNotFound()) {
        if (error)
            *error = m_remote->lastError();
        return false;
    }
    if (!m_remote->write(full, document)) {
        if (error)
            *error = m_remote->lastError();
        return false;
    }
    const auto readBack = m_remote->read(full);
    if (!readBack || *readBack != document) {
        if (error)
            *error = u"the epoch document at %1 could not be verified after writing"_s.arg(full);
        return false;
    }
    return true;
}

bool EpochRepository::publish(const QByteArray &document, QString *path, QString *error)
{
    if (!m_remote) {
        if (error)
            *error = u"no epoch repository is available"_s;
        return false;
    }
    const auto body = EpochIdentity::verifyDocument(document, error);
    if (!body)
        return false;
    const QString relative = relativePath(*body);
    if (relative.isEmpty()) {
        if (error)
            *error = u"the epoch document has no publishable path"_s;
        return false;
    }
    const QString folder = relative.section(u'/', 0, -2);
    QString current = m_root;
    if (!m_remote->makeFolder(current)) {
        if (error)
            *error = m_remote->lastError();
        return false;
    }
    for (const QString &part : folder.split(u'/', Qt::SkipEmptyParts)) {
        current += u'/' + part;
        if (!m_remote->makeFolder(current)) {
            if (error)
                *error = m_remote->lastError();
            return false;
        }
    }
    if (!publishAt(relative, document, error))
        return false;
    if (path)
        *path = m_root + u'/' + relative;
    return true;
}

std::optional<QList<QByteArray>> EpochRepository::loadFolder(const QString &folder, int epoch, QString *error)
{
    const QString full = m_root + u'/' + folder;
    const auto entries = m_remote->list(full);
    if (!entries) {
        if (m_remote->lastErrorWasNotFound())
            return QList<QByteArray>();
        if (error)
            *error = m_remote->lastError();
        return std::nullopt;
    }
    QList<QByteArray> documents;
    for (const QString &entry : *entries) {
        if (!entry.endsWith(u".json"_s))
            continue;
        const auto document = m_remote->read(full + u'/' + entry);
        if (!document) {
            if (error)
                *error = m_remote->lastError();
            return std::nullopt;
        }
        if (document->size() > EpochIdentity::MaxDocumentSize) {
            if (error)
                *error = u"an epoch document is too large"_s;
            return std::nullopt;
        }
        const auto body = EpochIdentity::verifyDocument(*document, error);
        if (!body)
            return std::nullopt;
        if (body->value(u"epoch"_s).toInt() != epoch) {
            if (error)
                *error = u"an epoch document is stored under the wrong epoch"_s;
            return std::nullopt;
        }
        const QString expected = relativePath(*body);
        const QString actual = folder + u'/' + entry;
        if (expected.isEmpty() || actual != expected) {
            if (error)
                *error = u"an epoch document does not match its content-addressed path"_s;
            return std::nullopt;
        }
        if (!documents.contains(*document))
            documents << *document;
    }
    return documents;
}

std::optional<QList<QByteArray>> EpochRepository::loadEpoch(int epoch, QString *error)
{
    if (!m_remote || epoch < 1) {
        if (error)
            *error = u"the epoch repository is not available"_s;
        return std::nullopt;
    }
    auto proposals = loadFolder(u"epochs/%1/activation/proposals"_s.arg(epoch), epoch, error);
    if (!proposals)
        return std::nullopt;
    auto claims = loadFolder(u"epochs/%1/activation/claims"_s.arg(epoch), epoch, error);
    if (!claims)
        return std::nullopt;
    return *proposals + *claims;
}

std::optional<QList<QByteArray>> EpochRepository::loadObservations(int epoch, QString *error)
{
    if (!m_remote || epoch < 1) {
        if (error)
            *error = u"the epoch repository is not available"_s;
        return std::nullopt;
    }
    return loadFolder(u"epochs/%1/observations"_s.arg(epoch), epoch, error);
}

std::optional<QList<QByteArray>> EpochRepository::loadCertificates(int epoch, QString *error)
{
    if (!m_remote || epoch < 1) {
        if (error)
            *error = u"the epoch repository is not available"_s;
        return std::nullopt;
    }
    return loadFolder(u"epochs/%1/activation/certificates"_s.arg(epoch), epoch, error);
}

} // namespace Qupil
