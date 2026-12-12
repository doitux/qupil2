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

#include "EpochActivation.h"
#include "EpochIdentity.h"

namespace Qupil {

class Database;
class RemoteFolder;

/*!
    Signed announcement of one device for the protected M3 bootstrap.

    The announcement proves possession of the device key. It is not trusted by
    itself: EpochBootstrap only adds a device after an explicit approval. This
    is the technical anchor the later device-confirmation UI will use.
*/
struct EpochDeviceAnnouncement
{
    QString deviceId;
    QByteArray publicKey;
    int schemaVersion = 0;
    QString appVersion;
    QStringList capabilities;
    QString createdAt;

    bool isValid() const;
    QJsonObject body() const;
    static std::optional<EpochDeviceAnnouncement> fromBody(const QJsonObject &body,
                                                           QString *error = nullptr);
    QByteArray signedDocument(const EpochIdentity &identity, QString *error = nullptr) const;
};

/*!
    Local, additive bootstrap state for the expected device set.

    No announcement becomes trusted by arriving alone. A device moves from
    pending to approved only through approve()/addAnnouncement(..., true).
    The signed announcements are stored verbatim, so a reload re-verifies the
    same keys and capabilities.
*/
class EpochBootstrap
{
public:
    static const QString MetaKey;   //!< "epoch/bootstrap"

    bool addLocal(const EpochIdentity &identity, QString *error = nullptr);
    bool addAnnouncement(const QByteArray &document, bool approve,
                         QString *error = nullptr);
    bool approve(const QString &deviceId, const QByteArray &publicKey,
                 QString *error = nullptr);
    QList<EpochDevice> approvedDevices() const;
    QList<EpochDevice> pendingDevices() const;
    QStringList capabilities(const QString &deviceId) const;

    bool save(Database &db, QString *error = nullptr) const;
    static std::optional<EpochBootstrap> load(Database &db, QString *error = nullptr);

private:
    struct Entry
    {
        EpochDeviceAnnouncement announcement;
        QByteArray document;
    };
    QMap<QString, Entry> m_approved;
    QMap<QString, Entry> m_pending;
};

/*!
    Signed, append-only baseline and capability observation for one device.

    Observations are hints for the pre-proposal baseline gate. They never
    replace a signed proposal or claim. A higher sequence supersedes an older
    observation of the same device; equal sequences with different content are
    a contradiction and block progress.
*/
struct EpochBaselineObservation
{
    int epoch = 0;
    qint64 sequence = 0;
    EpochBaseline baseline;
    QStringList capabilities;
    QString deviceId;
    QByteArray publicKey;
    QString createdAt;
    QString nonce;

    bool isValid() const;
    QJsonObject body() const;
    static std::optional<EpochBaselineObservation> fromBody(const QJsonObject &body,
                                                            QString *error = nullptr);
    QByteArray signedDocument(const EpochIdentity &identity, QString *error = nullptr) const;
};

/*!
    Transport-neutral baseline/capability gate.

    It only says whether the visible observations are sufficient for the next
    proposal. It never publishes, activates or overwrites a claim.
*/
class EpochProgress
{
public:
    enum class Phase {
        WaitingForDevices,
        WaitingForBaseline,
        WaitingForCapabilities,
        Ready,
        Conflict,
    };

    struct Status
    {
        Phase phase = Phase::WaitingForDevices;
        QStringList missingDevices;
        QStringList baselineMismatch;
        QStringList missingCapabilities;
        QString error;
    };

    struct ObservationConflict
    {
        int epoch = 0;
        QString deviceId;
        qint64 sequence = 0;
        QByteArray firstDocument;
        QByteArray secondDocument;
        QString reason;
    };

    EpochProgress() = default;
    EpochProgress(const QList<EpochDevice> &expectedDevices,
                  const QStringList &requiredCapabilities);

    void setExpectedDevices(const QList<EpochDevice> &devices);
    void setRequiredCapabilities(const QStringList &capabilities);

    bool addObservation(const QByteArray &document, int epoch, QString *error = nullptr);
    int addObservations(const QList<QByteArray> &documents, int epoch, QString *error = nullptr);
    Status status(const EpochBaseline &localBaseline) const;

    std::optional<EpochBaselineObservation> latest(const QString &deviceId) const;
    bool hasConflict() const { return m_conflict; }
    QString conflictText() const { return m_conflictText; }
    QList<ObservationConflict> conflicts() const { return m_conflicts; }

private:
    QList<EpochDevice> m_expected;
    QStringList m_required;
    QMap<QString, EpochBaselineObservation> m_latest;
    QMap<QString, QByteArray> m_latestDocument;
    QList<ObservationConflict> m_conflicts;
    bool m_conflict = false;
    QString m_conflictText;
};

/*!
    Persistent comparison of active epoch certificates.

    Same certificate bytes are idempotent. Two valid certificates for the same
    epoch with different bytes become a durable conflict. The accepted and
    conflicting hashes are stored additively in the database metadata.
*/
class EpochCertificateAudit
{
public:
    static const QString MetaKey;   //!< "epoch/certificate_audit"

    bool observe(int epoch, const QByteArray &certificate,
                 const QList<EpochDevice> &expectedDevices,
                 QString *error = nullptr);
    bool hasConflict() const { return !m_conflictHash.isEmpty(); }
    QString conflictText() const { return m_reason; }
    int epoch() const { return m_epoch; }
    QByteArray acceptedHash() const { return m_acceptedHash; }
    QByteArray conflictHash() const { return m_conflictHash; }

    bool save(Database &db, QString *error = nullptr) const;
    static std::optional<EpochCertificateAudit> load(Database &db, QString *error = nullptr);

private:
    int m_epoch = 0;
    QByteArray m_acceptedHash;
    QByteArray m_conflictHash;
    QString m_reason;
};

/*!
    Protected product orchestration facade. Every operation is hard-disabled
    unless Mode::ProtectedTest is supplied by a controlled test/tool. No
    AppController or UI path constructs it in M3.
*/
class EpochProductOrchestrator
{
public:
    enum class Mode {
        Disabled,
        ProtectedTest,
    };

    enum class Phase {
        Disabled,
        Bootstrap,
        WaitingForDevices,
        WaitingForBaseline,
        WaitingForCapabilities,
        BaselineReady,
        CollectingProposals,
        CollectingClaims,
        Ready,
        Active,
        Conflict,
        CertificateConflict,
    };

    struct Options
    {
        Mode mode = Mode::Disabled;
        Database *db = nullptr;
        EpochIdentity identity;
        QList<EpochDevice> expectedDevices;
        QStringList requiredCapabilities;
        RemoteFolder *remote = nullptr;
        QString root = QStringLiteral("Qupil");
    };

    struct Status
    {
        Phase phase = Phase::Disabled;
        int currentEpoch = 0;
        int candidateEpoch = 0;
        QByteArray proposalHash;
        QStringList missingDevices;
        QStringList baselineMismatch;
        QStringList missingCapabilities;
        QString error;
    };

    struct ClaimResult
    {
        bool ok = false;
        bool persisted = false;
        bool published = false;
        QByteArray claim;
        QString error;
    };

    explicit EpochProductOrchestrator(const Options &options);
    ~EpochProductOrchestrator();

    Options options() const { return m_options; }
    EpochBootstrap &bootstrap() { return m_bootstrap; }
    const EpochBootstrap &bootstrap() const { return m_bootstrap; }
    const EpochCertificateAudit &certificateAudit() const { return m_audit; }

    bool publishObservation(const EpochBaseline &baseline,
                            const QStringList &capabilities,
                            QString *error = nullptr);
    Status refresh(const EpochBaseline &localBaseline,
                   const QStringList &localCapabilities,
                   QString *error = nullptr);

    //! Persists a local proposal before publishing it. Retries publish the same
    //! proposal after a restart or a failed write.
    bool publishProposal(QString *error = nullptr);

    //! A-safe claim path: the local commitment is persisted before the signed
    //! document may be published. A publish failure leaves the persisted claim
    //! available for an identical retry.
    ClaimResult publishClaim(const EpochBaseline &baseline,
                             const QStringList &capabilities);

    //! Activates only a ready epoch, persists the certificate first, then
    //! publishes it. A failure never reports a publishable success.
    bool activateAndPublish(QString *error = nullptr);

    bool importLegacyChanges(const QString &quarantinePath, int sourceEpoch,
                             const QList<Change> &changes, QString *error = nullptr);

private:
    bool enabled() const;
    bool stateReady(QString *error) const;
    bool loadActivation(QString *error);
    bool loadCertificateAudit(QString *error);
    std::optional<EpochBaseline> currentLocalBaseline(QString *error) const;
    bool baselineIsCurrent(const EpochBaseline &provided, QString *error) const;
    bool loadObservationConflict(int epoch, QString *error);
    bool saveObservationConflicts(int epoch,
                                  const QList<EpochProgress::ObservationConflict> &conflicts,
                                  QString *error);
    bool publishDocument(const QByteArray &document, QString *error);
    QByteArray certificateEnvelope(const QByteArray &certificate, QString *error) const;
    void updateStatus(const EpochProgress::Status &progress,
                      const EpochActivation::Status &activation);

    Options m_options;
    EpochBootstrap m_bootstrap;
    EpochProgress m_progress;
    EpochCertificateAudit m_audit;
    EpochActivation m_activation;
    bool m_activationLoaded = false;
    bool m_observationConflict = false;
    QString m_observationConflictText;
    QString m_stateError;
    EpochBaseline m_localBaseline;
    QStringList m_localCapabilities;
    bool m_baselineReady = false;
    Status m_status;
};

} // namespace Qupil
