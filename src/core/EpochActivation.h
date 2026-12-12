// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <optional>

#include "EpochIdentity.h"
#include "Store.h"

namespace Qupil {

class Database;
class RemoteFolder;

//! A device that must confirm an epoch. The public key is part of the identity.
struct EpochDevice
{
    QString id;
    QByteArray publicKey;

    bool isValid() const;
    QJsonObject toJson() const;
    static std::optional<EpochDevice> fromJson(const QJsonObject &object);
    bool operator==(const EpochDevice &other) const { return id == other.id && publicKey == other.publicKey; }
};

//! The data state an epoch starts from: both hashes must agree on every device.
struct EpochBaseline
{
    QByteArray dataHash;          //!< 32 bytes over the canonical dataset
    QByteArray versionVectorHash; //!< 32 bytes over the sorted version vector
    int schemaVersion = 0;

    bool isValid() const;
    QJsonObject toJson() const;
    static std::optional<EpochBaseline> fromJson(const QJsonObject &object);
    static QByteArray hashVersionVector(const VersionVector &versions);
};

/*!
    One candidate for the next epoch.

    The proposal is content-addressed by the hash of its canonical body. It
    lists the complete expected device set, the baseline and the capabilities
    the epoch requires. Each expected device publishes exactly one proposal for
    an epoch; a second, different proposal from the same device is rejected.
    Once all expected proposals are visible, every device deterministically
    chooses the proposal with the smallest content hash and confirms exactly
    that proposal once.
*/
struct EpochProposal
{
    int epoch = 0;
    int previousEpoch = 0;
    QList<EpochDevice> devices;
    EpochBaseline baseline;
    QStringList requiredCapabilities;
    QString proposer;
    QByteArray proposerPublicKey;
    QString createdAt;
    QString nonce;

    bool isValid() const;
    QByteArray contentHash() const;
    QJsonObject body() const;
    static std::optional<EpochProposal> fromBody(const QJsonObject &body, QString *error = nullptr);
    QByteArray signedDocument(const EpochIdentity &identity, QString *error = nullptr) const;
};

//! One device's confirmation of one exact proposal.
struct EpochClaim
{
    int epoch = 0;
    QByteArray proposalHash;
    EpochBaseline baseline;
    QStringList capabilities;   //!< the device's supported capabilities
    QString deviceId;
    QByteArray publicKey;
    QString createdAt;

    bool isValid() const;
    QJsonObject body() const;
    static std::optional<EpochClaim> fromBody(const QJsonObject &body, QString *error = nullptr);
    QByteArray signedDocument(const EpochIdentity &identity, QString *error = nullptr) const;
};

/*!
    Fail-closed evaluation of signed epoch documents.

    The class is transport-neutral: it consumes the same signed documents from
    Nextcloud files, Wi-Fi frames or tests. It never decides that an epoch is
    active while a proposal, a device or a matching baseline is missing. It
    does not write remote state and does not apply data.

    Persistence (Database meta keys) is local only. The meta keys are deliberately
    additive and do not change Schema::Version.
*/
class EpochActivation
{
public:
    enum class Phase {
        Legacy,               //!< epoch 0, the old V8 stream is active
        CollectingProposals,  //!< not every expected device has proposed
        CollectingClaims,     //!< one proposal won, not every device confirmed it
        Ready,                //!< all expected devices confirmed the same proposal
        Active,               //!< the epoch is active locally
        Conflict              //!< contradictory visible state, never activate
    };

    struct Status
    {
        Phase phase = Phase::Legacy;
        int currentEpoch = 0;
        int candidateEpoch = 0;
        QByteArray proposalHash;
        QStringList missingProposals;
        QStringList missingClaims;
        QString error;

        bool ready() const { return phase == Phase::Ready; }
        bool blocked() const { return phase == Phase::Conflict; }
    };

    static constexpr int SnapshotVersion = 1;
    static const QString StateVersionKey;   //!< "epoch_state_version"
    static const QString CurrentKey;        //!< "epoch_current"
    static const QString ExpectedKey;       //!< "epoch_expected_devices"
    static const QString DocumentsKey;      //!< "epoch_documents"
    static const QString CertificateKey;    //!< "epoch_certificate"
    static const QString OwnClaimsKey;      //!< "epoch_own_claims"

    EpochActivation() = default;
    explicit EpochActivation(const QList<EpochDevice> &expectedDevices, int currentEpoch = 0);

    void setExpectedDevices(const QList<EpochDevice> &devices);
    void setCurrentEpoch(int epoch);
    QList<EpochDevice> expectedDevices() const { return m_expected; }
    int currentEpoch() const { return m_currentEpoch; }

    //! Verifies and stores a proposal; returns false only for an unusable document.
    bool addProposalDocument(const QByteArray &document, QString *error = nullptr);
    //! Verifies and stores a claim; claims may arrive before their proposal.
    bool addClaimDocument(const QByteArray &document, QString *error = nullptr);
    //! Imports a set of documents from any transport; returns the accepted count.
    int importDocuments(const QList<QByteArray> &documents, QString *error = nullptr);

    Status status() const;
    //! The deterministic winner once every expected device has proposed.
    std::optional<EpochProposal> winningProposal(QString *error = nullptr) const;

    /*!
        Creates the deterministic claim for the current winner when the local
        baseline and capabilities match. Empty on a mismatch; the epoch then
        stays un-activated instead of accepting different data.

        The first successful call commits this device to that proposal for the
        epoch. A later call with a different winner is refused, and the
        commitment is stored in the local snapshot/database state.
    */
    QByteArray claimDocument(const EpochIdentity &identity, const EpochBaseline &baseline,
                             const QStringList &capabilities, QString *error = nullptr);

    /*!
        Same as claimDocument(), but persists the local one-time commitment
        before returning the claim. If persistence fails, no claim is returned
        and the caller must not publish anything. This is the safe product path.
    */
    QByteArray claimDocumentPersisted(Database &db, const EpochIdentity &identity,
                                      const EpochBaseline &baseline,
                                      const QStringList &capabilities,
                                      QString *error = nullptr);

    /*!
        Activates the ready epoch and returns a certificate containing the signed
        proposal and all signed claims. Nothing is activated in any other phase.
    */
    bool activate(QByteArray *certificate = nullptr, QString *error = nullptr);

    //! Activates and persists the certificate before returning success.
    bool activatePersisted(Database &db, QByteArray *certificate = nullptr,
                           QString *error = nullptr);

    QByteArray certificate() const { return m_certificate; }
    QList<QByteArray> documents() const { return m_documents; }
    QByteArray snapshot() const;
    static std::optional<EpochActivation> fromSnapshot(const QByteArray &snapshot, QString *error = nullptr);

    //! Verifies a stored certificate against an expected device set and epoch.
    static bool verifyCertificate(const QByteArray &certificate, const QList<EpochDevice> &expectedDevices,
                                  int currentEpoch, QString *error = nullptr);

    bool save(Database &db, QString *error = nullptr) const;
    static std::optional<EpochActivation> load(Database &db, QString *error = nullptr);

private:
    bool verifyClaimAgainstProposal(const EpochClaim &claim, const EpochProposal &proposal, QString *error) const;
    QList<EpochProposal> parsedProposals(QString *error = nullptr) const;
    QList<EpochClaim> parsedClaims(QString *error = nullptr) const;
    bool hasConflict(QString *error = nullptr) const;

    QList<EpochDevice> m_expected;
    int m_currentEpoch = 0;
    QList<QByteArray> m_documents;
    QByteArray m_certificate;
    //! epoch -> proposal hash this device has committed to
    QMap<int, QByteArray> m_ownClaims;
};

/*!
    Content-addressed epoch documents in the existing Nextcloud folder.

      <root>/epochs/<epoch>/activation/proposals/<hash>.json
      <root>/epochs/<epoch>/activation/claims/<hash>.json

    Publishing writes only a path derived from the canonical body hash, reads
    the file back and compares the exact bytes. An existing different file at
    the same path is a hard error. The class does not rely on atomic WebDAV
    creation or ETag compare-and-swap.
*/
class EpochRepository
{
public:
    explicit EpochRepository(RemoteFolder *remote, QString root = QStringLiteral("Qupil"));

    bool publish(const QByteArray &document, QString *path = nullptr, QString *error = nullptr);
    //! Reads every proposal and claim of one epoch; any unreadable file fails closed.
    std::optional<QList<QByteArray>> loadEpoch(int epoch, QString *error = nullptr);
    //! Reads the signed baseline/capability observations of one epoch.
    std::optional<QList<QByteArray>> loadObservations(int epoch, QString *error = nullptr);
    //! Reads the signed certificate envelopes of one epoch.
    std::optional<QList<QByteArray>> loadCertificates(int epoch, QString *error = nullptr);
    static QString relativePath(const QJsonObject &body);

private:
    bool publishAt(const QString &path, const QByteArray &document, QString *error);
    std::optional<QList<QByteArray>> loadFolder(const QString &folder, int epoch, QString *error);

    RemoteFolder *m_remote = nullptr;
    QString m_root;
};

} // namespace Qupil
