// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QThread>
#include <QTest>

#include <algorithm>
#include <array>
#include <memory>

#include "Crypto.h"
#include "Database.h"
#include "EpochActivation.h"
#include "EpochIdentity.h"
#include "EpochStream.h"
#include "FolderSync.h"
#include "LegacySyncGuard.h"
#include "Schema.h"
#include "Store.h"
#include "SyncCoordinator.h"
#include "SyncTestSupport.h"
#include "WifiSession.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace {

EpochIdentity identityFor(const QString &id, const QStringList &capabilities = {})
{
    const QByteArray seed = Crypto::hash(id.toUtf8(), 32);
    const Crypto::SigningKeyPair pair = Crypto::signingKeyPairFromSeed(seed);
    EpochIdentity identity = EpochIdentity::fromSecret(id, pair.secretKey);
    identity.appVersion = u"2.0.0"_s;
    identity.schemaVersion = Schema::Version;
    identity.capabilities = capabilities;
    return identity;
}

QList<EpochDevice> devicesOf(const QList<EpochIdentity> &identities)
{
    QList<EpochDevice> devices;
    for (const EpochIdentity &identity : identities)
        devices << EpochDevice { identity.deviceId, identity.publicKey };
    std::sort(devices.begin(), devices.end(), [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
    return devices;
}

EpochBaseline baselineFor(const QString &tag)
{
    EpochBaseline baseline;
    baseline.dataHash = Crypto::hash(tag.toUtf8(), 32);
    baseline.versionVectorHash = EpochBaseline::hashVersionVector({ { u"origin-a"_s, 3 }, { u"origin-b"_s, 7 } });
    baseline.schemaVersion = Schema::Version;
    return baseline;
}

QByteArray proposalDocument(const EpochIdentity &identity, int epoch, int previousEpoch,
                            const QList<EpochDevice> &devices, const EpochBaseline &baseline,
                            const QStringList &required, const QString &nonce, QString *error = nullptr)
{
    EpochProposal proposal;
    proposal.epoch = epoch;
    proposal.previousEpoch = previousEpoch;
    proposal.devices = devices;
    proposal.baseline = baseline;
    proposal.requiredCapabilities = required;
    proposal.proposer = identity.deviceId;
    proposal.proposerPublicKey = identity.publicKey;
    proposal.createdAt = u"2026-12-11T10:00:00Z"_s;
    proposal.nonce = nonce;
    return proposal.signedDocument(identity, error);
}

QByteArray claimDocument(const EpochIdentity &identity, const EpochProposal &proposal, const QStringList &capabilities,
                         QString *error = nullptr)
{
    EpochClaim claim;
    claim.epoch = proposal.epoch;
    claim.proposalHash = proposal.contentHash();
    claim.baseline = proposal.baseline;
    claim.capabilities = capabilities;
    claim.deviceId = identity.deviceId;
    claim.publicKey = identity.publicKey;
    claim.createdAt = proposal.createdAt;
    return claim.signedDocument(identity, error);
}

QList<QByteArray> proposalsOf(const EpochActivation &activation)
{
    QList<QByteArray> proposals;
    for (const QByteArray &document : activation.documents()) {
        const auto body = EpochIdentity::verifyDocument(document, nullptr);
        if (body && body->value(u"kind"_s).toString() == u"epoch-proposal"_s)
            proposals << document;
    }
    return proposals;
}

//! Each identity is a separate device with its own one-time commitment.
QList<QByteArray> claimsFromDevices(const QList<EpochIdentity> &identities,
                                    const QList<QByteArray> &proposals,
                                    const QList<EpochDevice> &devices,
                                    const EpochBaseline &baseline,
                                    const QStringList &capabilities, QString *error)
{
    QList<QByteArray> claims;
    for (const EpochIdentity &identity : identities) {
        EpochActivation device(devices);
        for (const QByteArray &proposal : proposals) {
            if (!device.addProposalDocument(proposal, error))
                return {};
        }
        const QByteArray claim = device.claimDocument(identity, baseline, capabilities, error);
        if (claim.isEmpty())
            return {};
        claims << claim;
    }
    return claims;
}

bool addClaimsForAll(EpochActivation &activation, const QList<EpochIdentity> &identities,
                     const EpochBaseline &baseline, const QStringList &capabilities, QString *error)
{
    const QList<QByteArray> claims = claimsFromDevices(
        identities, proposalsOf(activation), activation.expectedDevices(), baseline, capabilities, error);
    if (claims.size() != identities.size())
        return false;
    for (const QByteArray &claim : claims) {
        if (!activation.addClaimDocument(claim, error))
            return false;
    }
    return true;
}

QJsonObject readDeviceFile(MemoryFolder &folder, const QByteArray &key, const QString &path)
{
    const auto sealed = folder.read(path);
    if (!sealed)
        return {};
    const auto plain = Crypto::open(key, *sealed, "qupil-device");
    if (!plain)
        return {};
    return QJsonDocument::fromJson(*plain).object();
}

} // namespace

class TestEpoch : public QObject
{
    Q_OBJECT

private:
    QString dbPath(const QString &name) { return m_dir.filePath(name + u".db"_s); }

    QTemporaryDir m_dir;

private slots:
    void identitySignsAndVerifies()
    {
        const EpochIdentity identity = identityFor(u"device-a"_s);
        QVERIFY(identity.isValid());
        QJsonObject body {
            { u"kind"_s, u"test-document"_s },
            { u"device"_s, identity.deviceId },
            { u"publicKey"_s, QString::fromLatin1(identity.publicKey.toBase64()) },
            { u"value"_s, 42 },
        };
        QString error;
        const QByteArray document = identity.signBody(body, &error);
        QVERIFY2(!document.isEmpty(), qPrintable(error));
        const auto verified = EpochIdentity::verifyDocument(document, &error);
        QVERIFY2(verified.has_value(), qPrintable(error));
        QCOMPARE(verified->value(u"value"_s).toInt(), 42);

        QByteArray tampered = document;
        tampered.replace("42", "43");
        QVERIFY(!EpochIdentity::verifyDocument(tampered, &error).has_value());
        QVERIFY(!EpochIdentity::verifyDocument(QByteArray(EpochIdentity::MaxDocumentSize + 1, 'x'), &error)
                     .has_value());

        const EpochIdentity other = identityFor(u"device-b"_s);
        QVERIFY(!Crypto::verify(other.publicKey, EpochIdentity::canonicalBody(body),
                                QByteArray::fromBase64(
                                    QJsonDocument::fromJson(document).object().value(u"signature"_s).toString().toLatin1())));
    }

    void identityPersistsWithoutSilentOverwrite()
    {
        const QString path = m_dir.filePath(u"epoch-identity.json"_s);
        QString error;
        const EpochIdentity created = EpochIdentity::loadOrCreate(path, u"device-x"_s, &error);
        QVERIFY2(created.isValid(), qPrintable(error));
        const auto loaded = EpochIdentity::load(path, &error);
        QVERIFY2(loaded.has_value(), qPrintable(error));
        QCOMPARE(loaded->deviceId, u"device-x"_s);
        QCOMPARE(loaded->secretKey, created.secretKey);
        QCOMPARE(loaded->publicKey, created.publicKey);

        // A foreign database id must not silently adopt this key.
        QVERIFY(!EpochIdentity::loadOrCreate(path, u"other-device"_s, &error).isValid());
        QVERIFY(!error.isEmpty());

        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("damaged");
        file.close();
        QVERIFY(!EpochIdentity::load(path, &error).has_value());
        QVERIFY(!EpochIdentity::loadOrCreate(path, u"device-x"_s, &error).isValid());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("damaged"));
    }

    void epochRequiresEveryDeviceAndMatchingBaseline()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s), identityFor(u"c"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"baseline-1"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        EpochActivation activation(devices);
        QVERIFY(activation.addProposalDocument(proposalDocument(ids[0], 1, 0, devices, baseline, required, u"a"_s, &error), &error));
        QVERIFY(activation.addProposalDocument(proposalDocument(ids[1], 1, 0, devices, baseline, required, u"b"_s, &error), &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::CollectingProposals);
        QCOMPARE(activation.status().missingProposals, QStringList { u"c"_s });

        QVERIFY(activation.addProposalDocument(proposalDocument(ids[2], 1, 0, devices, baseline, required, u"c"_s, &error), &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::CollectingClaims);
        QCOMPARE(activation.status().missingClaims, (QStringList { u"a"_s, u"b"_s, u"c"_s }));

        QVERIFY(addClaimsForAll(activation, ids, baseline, required, &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::Ready);
        QVERIFY(activation.status().ready());

        QByteArray certificate;
        QVERIFY2(activation.activate(&certificate, &error), qPrintable(error));
        QCOMPARE(activation.currentEpoch(), 1);
        QCOMPARE(activation.status().phase, EpochActivation::Phase::Active);
        QVERIFY(EpochActivation::verifyCertificate(certificate, devices, 1, &error));

        const auto restored = EpochActivation::fromSnapshot(activation.snapshot(), &error);
        QVERIFY2(restored.has_value(), qPrintable(error));
        QCOMPARE(restored->currentEpoch(), 1);
        QCOMPARE(restored->status().phase, EpochActivation::Phase::Active);

        EpochBaseline otherBaseline = baseline;
        otherBaseline.dataHash[0] = char(otherBaseline.dataHash[0] ^ 0x01);
        QVERIFY(activation.claimDocument(ids[0], otherBaseline, required, &error).isEmpty());
    }

    void epochHistoricalDocumentsDoNotBecomeConflicts()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"historical"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        QList<QByteArray> proposals;
        for (const EpochIdentity &identity : ids)
            proposals << proposalDocument(identity, 1, 0, devices, baseline, required, identity.deviceId, &error);
        const QList<QByteArray> claims =
            claimsFromDevices(ids, proposals, devices, baseline, required, &error);
        QCOMPARE(claims.size(), ids.size());

        EpochActivation activation(devices);
        for (const QByteArray &document : proposals)
            QVERIFY(activation.addProposalDocument(document, &error));
        for (const QByteArray &document : claims)
            QVERIFY(activation.addClaimDocument(document, &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::Ready);
        QByteArray certificate;
        QVERIFY2(activation.activate(&certificate, &error), qPrintable(error));

        // Loading the same historical proposal/claim files after the switch
        // must be idempotent, not a new conflict.
        auto loadedActive = EpochActivation::fromSnapshot(activation.snapshot(), &error);
        QVERIFY2(loadedActive.has_value(), qPrintable(error));
        EpochActivation historical = *loadedActive;
        for (const QByteArray &document : proposals)
            QVERIFY(historical.addProposalDocument(document, &error));
        for (const QByteArray &document : claims)
            QVERIFY(historical.addClaimDocument(document, &error));
        QCOMPARE(historical.status().phase, EpochActivation::Phase::Active);
        QCOMPARE(historical.documents().size(), 0);

        QJsonObject snapshot = QJsonDocument::fromJson(activation.snapshot()).object();
        QJsonArray oldDocuments;
        for (const QByteArray &document : proposals + claims)
            oldDocuments.append(QString::fromLatin1(document.toBase64()));
        snapshot.insert(u"documents"_s, oldDocuments);
        const auto restored = EpochActivation::fromSnapshot(
            QJsonDocument(snapshot).toJson(QJsonDocument::Compact), &error);
        QVERIFY2(restored.has_value(), qPrintable(error));
        QCOMPARE(restored->status().phase, EpochActivation::Phase::Active);
        QCOMPARE(restored->documents().size(), 0);

        QByteArray damaged = proposals[0];
        damaged[damaged.size() - 1] = char(damaged[damaged.size() - 1] ^ 0x01);
        QVERIFY(!historical.addProposalDocument(damaged, &error));
    }

    void epochStateDatabaseRoundTrip()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"epoch-state"_s), &error), qPrintable(error));
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"db-roundtrip"_s);
        const QStringList required { u"epoch-core"_s };

        QList<QByteArray> proposals;
        for (const EpochIdentity &identity : ids)
            proposals << proposalDocument(identity, 1, 0, devices, baseline, required, identity.deviceId, &error);
        const QList<QByteArray> claims =
            claimsFromDevices(ids, proposals, devices, baseline, required, &error);
        QCOMPARE(claims.size(), ids.size());

        EpochActivation pending(devices);
        for (const QByteArray &document : proposals)
            QVERIFY(pending.addProposalDocument(document, &error));
        for (const QByteArray &document : claims)
            QVERIFY(pending.addClaimDocument(document, &error));
        QCOMPARE(pending.status().phase, EpochActivation::Phase::Ready);
        QVERIFY2(pending.save(db, &error), qPrintable(error));

        const auto loaded = EpochActivation::load(db, &error);
        QVERIFY2(loaded.has_value(), qPrintable(error));
        QCOMPARE(loaded->status().phase, EpochActivation::Phase::Ready);
        QCOMPARE(loaded->expectedDevices().size(), devices.size());
        QCOMPARE(loaded->documents().size(), pending.documents().size());

        QByteArray certificate;
        EpochActivation ready = *loaded;
        QVERIFY2(ready.activate(&certificate, &error), qPrintable(error));
        QVERIFY2(ready.save(db, &error), qPrintable(error));
        const auto active = EpochActivation::load(db, &error);
        QVERIFY2(active.has_value(), qPrintable(error));
        QCOMPARE(active->status().phase, EpochActivation::Phase::Active);
        QCOMPARE(active->currentEpoch(), 1);
        QCOMPARE(active->certificate(), certificate);
        QVERIFY(EpochActivation::verifyCertificate(active->certificate(), devices, 1, &error));

        // A stored certificate that contradicts this device's own commitment
        // is not silently accepted.
        QJsonArray wrongCommitment;
        wrongCommitment.append(QJsonObject {
            { u"epoch"_s, 1 },
            { u"proposalHash"_s, QString::fromLatin1(Crypto::hash("other", 32).toBase64()) },
        });
        QVERIFY(db.setMeta(EpochActivation::OwnClaimsKey,
                           QString::fromUtf8(QJsonDocument(wrongCommitment).toJson(QJsonDocument::Compact))));
        QVERIFY(!EpochActivation::load(db, &error).has_value());
        QVERIFY2(active->save(db, &error), qPrintable(error));

        QVERIFY(db.setMeta(EpochActivation::CurrentKey, u"abc"_s));
        QVERIFY(!EpochActivation::load(db, &error).has_value());
        QVERIFY(db.setMeta(EpochActivation::CurrentKey, u"1"_s));
        QVERIFY(db.setMeta(EpochActivation::DocumentsKey, u"not-json"_s));
        QVERIFY(!EpochActivation::load(db, &error).has_value());
        QVERIFY(db.setMeta(EpochActivation::DocumentsKey, u"[]"_s));
        QVERIFY(db.setMeta(EpochActivation::CertificateKey, QString()));
        QVERIFY(!EpochActivation::load(db, &error).has_value());
    }

    void epochCapabilitiesAreRequired()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"caps"_s);
        QString error;
        EpochActivation activation(devices);
        QVERIFY(activation.addProposalDocument(
            proposalDocument(ids[0], 1, 0, devices, baseline, { u"epoch-core"_s, u"private-data"_s }, u"a"_s, &error), &error));
        QVERIFY(activation.addProposalDocument(
            proposalDocument(ids[1], 1, 0, devices, baseline, { u"epoch-core"_s, u"private-data"_s }, u"b"_s, &error), &error));
        QVERIFY(activation.claimDocument(ids[0], baseline, { u"epoch-core"_s }, &error).isEmpty());
        QVERIFY(activation.claimDocument(ids[0], baseline, { u"epoch-core"_s, u"private-data"_s }, &error).isEmpty()
                == false);
    }

    void epochCompetingProposalsStayDeterministicAndFailClosed()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s), identityFor(u"c"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline1 = baselineFor(u"baseline-1"_s);
        const EpochBaseline baseline2 = baselineFor(u"baseline-2"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        const QByteArray p1 = proposalDocument(ids[0], 1, 0, devices, baseline1, required, u"p1"_s, &error);
        const QByteArray p2 = proposalDocument(ids[1], 1, 0, devices, baseline2, required, u"p2"_s, &error);
        const QByteArray p3 = proposalDocument(ids[2], 1, 0, devices, baseline1, required, u"p3"_s, &error);
        EpochActivation activation(devices);
        QVERIFY(activation.addProposalDocument(p1, &error));
        QVERIFY(activation.addProposalDocument(p2, &error));
        QVERIFY(activation.addProposalDocument(p3, &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::CollectingClaims);

        const auto winner = activation.winningProposal(&error);
        QVERIFY2(winner.has_value(), qPrintable(error));
        int matchingClaims = 0;
        for (qsizetype i = 0; i < ids.size(); ++i) {
            // Each device uses its own local baseline: A and C have baseline 1,
            // B has baseline 2. Only the group matching the winner may confirm.
            const EpochBaseline &local = i == 1 ? baseline2 : baseline1;
            EpochActivation device(devices);
            QVERIFY(device.addProposalDocument(p1, &error));
            QVERIFY(device.addProposalDocument(p2, &error));
            QVERIFY(device.addProposalDocument(p3, &error));
            const QByteArray claim = device.claimDocument(ids[i], local, required, &error);
            if (!claim.isEmpty()) {
                ++matchingClaims;
                QVERIFY(activation.addClaimDocument(claim, &error));
            }
        }
        QVERIFY(matchingClaims < ids.size());   // the different baseline prevents a full activation
        QVERIFY(!activation.status().ready());
        QByteArray certificate;
        QVERIFY(!activation.activate(&certificate, &error));

        // Two proposals with full support are contradictory and must block activation.
        EpochActivation conflict(devices);
        QVERIFY(conflict.addProposalDocument(p1, &error));
        QVERIFY(conflict.addProposalDocument(p2, &error));
        QVERIFY(conflict.addProposalDocument(p3, &error));
        for (const QByteArray &document : { p1, p2 }) {
            const auto body = EpochIdentity::verifyDocument(document, &error);
            QVERIFY(body.has_value());
            const auto proposal = EpochProposal::fromBody(*body, &error);
            QVERIFY(proposal.has_value());
            for (const EpochIdentity &identity : ids)
                QVERIFY(conflict.addClaimDocument(claimDocument(identity, *proposal, required, &error), &error));
        }
        QCOMPARE(conflict.status().phase, EpochActivation::Phase::Conflict);
        QVERIFY(!conflict.activate(&certificate, &error));

        // Documents for an epoch that is not the next transition are held back
        // without turning the current state into a conflict.
        EpochActivation wrongEpoch(devices);
        QVERIFY(wrongEpoch.addProposalDocument(
            proposalDocument(ids[0], 2, 1, devices, baseline1, required, u"future"_s, &error), &error));
        QCOMPARE(wrongEpoch.status().phase, EpochActivation::Phase::Legacy);
        QCOMPARE(wrongEpoch.documents().size(), 0);
    }

    void epochRejectsSecondProposalAndKeepsCommitment()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s), identityFor(u"c"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline1 = baselineFor(u"commitment-1"_s);
        const EpochBaseline baseline2 = baselineFor(u"commitment-2"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        QList<QByteArray> proposals;
        for (const EpochIdentity &identity : ids)
            proposals << proposalDocument(identity, 1, 0, devices, baseline1, required, identity.deviceId, &error);
        EpochActivation device(devices);
        for (const QByteArray &document : proposals)
            QVERIFY(device.addProposalDocument(document, &error));
        const QByteArray firstClaim = device.claimDocument(ids[0], baseline1, required, &error);
        QVERIFY2(!firstClaim.isEmpty(), qPrintable(error));

        // The same device cannot replace its proposal after seeing another
        // candidate; that would be the invitation for divergent certificates.
        const QByteArray secondProposal =
            proposalDocument(ids[0], 1, 0, devices, baseline2, required, u"second"_s, &error);
        QVERIFY(!device.addProposalDocument(secondProposal, &error));

        // A second, different claim for the same device and epoch is a conflict,
        // not a silent switch.
        const auto firstBody = EpochIdentity::verifyDocument(proposals[0], &error);
        QVERIFY(firstBody.has_value());
        const auto firstProposal = EpochProposal::fromBody(*firstBody, &error);
        QVERIFY(firstProposal.has_value());
        const auto otherBody = EpochIdentity::verifyDocument(proposals[1], &error);
        QVERIFY(otherBody.has_value());
        const auto otherProposal = EpochProposal::fromBody(*otherBody, &error);
        QVERIFY(otherProposal.has_value());
        QVERIFY(device.addClaimDocument(claimDocument(ids[0], *otherProposal, required, &error), &error));
        QCOMPARE(device.status().phase, EpochActivation::Phase::Conflict);
    }

    void epochHonestDelayedViewsCannotActivateBoth()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s), identityFor(u"c"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline1 = baselineFor(u"view-one"_s);
        const EpochBaseline baseline2 = baselineFor(u"view-two"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        QList<QByteArray> s1;
        for (const EpochIdentity &identity : ids)
            s1 << proposalDocument(identity, 1, 0, devices, baseline1, required, u"one-"_s + identity.deviceId, &error);
        // The second view only changes C's proposal; A and B are unchanged.
        const QByteArray c2 =
            proposalDocument(ids[2], 1, 0, devices, baseline2, required, u"two-"_s + ids[2].deviceId, &error);

        QList<EpochActivation> devices_view;
        for (qsizetype i = 0; i < ids.size(); ++i) {
            EpochActivation device(devices);
            for (const QByteArray &document : s1)
                QVERIFY(device.addProposalDocument(document, &error));
            const QByteArray claim = device.claimDocument(ids[i], baseline1, required, &error);
            QVERIFY2(!claim.isEmpty(), qPrintable(error));
            devices_view << device;
        }

        // The late competing proposal cannot be added to any honest device:
        // A/B already know C1, C itself already published C1.
        for (EpochActivation &device : devices_view)
            QVERIFY(!device.addProposalDocument(c2, &error));

        // The old view (C1) is still capable of completion; the competing
        // view (C2) has no claims from the honest devices and cannot activate.
        EpochActivation secondView(devices);
        for (qsizetype i = 0; i < s1.size(); ++i)
            QVERIFY(secondView.addProposalDocument(i == 2 ? c2 : s1[i], &error));
        for (const EpochActivation &device : devices_view) {
            for (const QByteArray &document : device.documents()) {
                const auto body = EpochIdentity::verifyDocument(document, nullptr);
                if (body && body->value(u"kind"_s).toString() == u"epoch-claim"_s)
                    QVERIFY(secondView.addClaimDocument(document, &error));
            }
        }
        QByteArray certificate;
        QVERIFY(!secondView.activate(&certificate, &error));
    }

    void epochOneTimeClaimSurvivesDatabaseReload()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"persisted-claim"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        QList<QByteArray> proposals;
        for (const EpochIdentity &identity : ids)
            proposals << proposalDocument(identity, 1, 0, devices, baseline, required, identity.deviceId, &error);
        EpochActivation activation(devices);
        for (const QByteArray &document : proposals)
            QVERIFY(activation.addProposalDocument(document, &error));
        const QByteArray first = activation.claimDocument(ids[0], baseline, required, &error);
        QVERIFY2(!first.isEmpty(), qPrintable(error));
        const QByteArray again = activation.claimDocument(ids[0], baseline, required, &error);
        QCOMPARE(again, first);

        Database db;
        QVERIFY2(db.open(dbPath(u"persisted-claim"_s), &error), qPrintable(error));
        QVERIFY2(activation.save(db, &error), qPrintable(error));
        const auto loaded = EpochActivation::load(db, &error);
        QVERIFY2(loaded.has_value(), qPrintable(error));
        EpochActivation restored = *loaded;
        QCOMPARE(restored.claimDocument(ids[0], baseline, required, &error), first);

        QVERIFY(db.setMeta(EpochActivation::OwnClaimsKey, u"not-json"_s));
        QVERIFY(!EpochActivation::load(db, &error).has_value());
    }

    void epochDelayedVisibilityAndLateLegacyChanges()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s), identityFor(u"c"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"delayed"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        QList<QByteArray> proposals;
        for (const EpochIdentity &identity : ids)
            proposals << proposalDocument(identity, 1, 0, devices, baseline, required, identity.deviceId, &error);
        const QList<QByteArray> claims =
            claimsFromDevices(ids, proposals, devices, baseline, required, &error);
        QCOMPARE(claims.size(), ids.size());

        EpochActivation early(devices);
        early.addProposalDocument(proposals[0], &error);
        early.addProposalDocument(proposals[1], &error);
        QCOMPARE(early.status().phase, EpochActivation::Phase::CollectingProposals);
        QVERIFY(!early.status().ready());

        for (const QByteArray &document : proposals)
            QVERIFY(early.addProposalDocument(document, &error));
        for (const QByteArray &document : claims)
            QVERIFY(early.addClaimDocument(document, &error));
        QCOMPARE(early.status().phase, EpochActivation::Phase::Ready);
        QByteArray certificate;
        QVERIFY(early.activate(&certificate, &error));
        QCOMPARE(early.currentEpoch(), 1);

        // A second device sees the same immutable documents later and reaches
        // the same active epoch without a technical user action.
        EpochActivation late(devices);
        for (const QByteArray &document : proposals)
            QVERIFY(late.addProposalDocument(document, &error));
        for (const QByteArray &document : claims)
            QVERIFY(late.addClaimDocument(document, &error));
        QVERIFY(late.activate(&certificate, &error));
        QCOMPARE(late.currentEpoch(), early.currentEpoch());

        const EpochStreamRouter router(1);
        QCOMPARE(router.classify(0), EpochStreamDecision::QuarantineLegacy);
        QCOMPARE(router.classify(1), EpochStreamDecision::ApplyActive);
        QCOMPARE(router.classify(2), EpochStreamDecision::RejectFuture);

        Change old;
        old.origin = u"old-device"_s;
        old.seq = 1;
        old.time = 1234;
        old.entity = u"student"_s;
        old.rowId = u"old-student"_s;
        old.fields = { { u"surname"_s, u"Late"_s } };
        EpochQuarantine quarantine;
        QVERIFY(quarantine.append(0, { old }, &error));
        QCOMPARE(quarantine.storedChanges(), 1);
        const QString path = m_dir.filePath(u"quarantine.json"_s);
        QVERIFY(quarantine.save(path, &error));
        const auto reloaded = EpochQuarantine::load(path, &error);
        QVERIFY2(reloaded.has_value(), qPrintable(error));
        QCOMPARE(reloaded->storedChanges(), 1);
        QCOMPARE(reloaded->batches().first().changes.first().rowId, u"old-student"_s);
    }

    void quarantineConflictSurvivesReload()
    {
        Change first;
        first.origin = u"old-device"_s;
        first.seq = 7;
        first.time = 1000;
        first.entity = u"student"_s;
        first.rowId = u"student-first"_s;
        first.fields = { { u"surname"_s, u"First"_s } };
        Change conflicting = first;
        conflicting.time = 1001;
        conflicting.rowId = u"student-second"_s;
        conflicting.fields = { { u"surname"_s, u"Second"_s } };

        QString error;
        EpochQuarantine quarantine;
        QVERIFY(quarantine.append(0, { first }, &error));
        QVERIFY(!quarantine.append(0, { conflicting }, &error));
        QVERIFY(quarantine.hasConflict());
        QCOMPARE(quarantine.storedChanges(), 1);
        QCOMPARE(quarantine.conflicts().size(), 1);
        QCOMPARE(quarantine.conflicts().first().existing.rowId, u"student-first"_s);
        QCOMPARE(quarantine.conflicts().first().incoming.rowId, u"student-second"_s);

        // Repeating the same conflict does not grow the record.
        QVERIFY(!quarantine.append(0, { conflicting }, &error));
        QCOMPARE(quarantine.conflicts().size(), 1);

        // The same conflict inside one input batch is found before the batch is
        // stored; the valid first change is still kept.
        EpochQuarantine sameBatch;
        QVERIFY(!sameBatch.append(0, { first, conflicting }, &error));
        QCOMPARE(sameBatch.conflicts().size(), 1);
        QCOMPARE(sameBatch.storedChanges(), 1);
        QCOMPARE(sameBatch.batches().first().changes.first().rowId, u"student-first"_s);

        const QString path = m_dir.filePath(u"quarantine-conflict.json"_s);
        QVERIFY2(quarantine.save(path, &error), qPrintable(error));
        const auto reloaded = EpochQuarantine::load(path, &error);
        QVERIFY2(reloaded.has_value(), qPrintable(error));
        QVERIFY(reloaded->hasConflict());
        QCOMPARE(reloaded->storedChanges(), 1);
        QCOMPARE(reloaded->conflicts().size(), 1);
        QCOMPARE(reloaded->conflicts().first().incoming.rowId, u"student-second"_s);
    }

    void epochLongOfflineDeviceCompletes()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s), identityFor(u"c"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"offline"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;

        EpochActivation activation(devices);
        QVERIFY(activation.addProposalDocument(
            proposalDocument(ids[0], 1, 0, devices, baseline, required, u"a"_s, &error), &error));
        QVERIFY(activation.addProposalDocument(
            proposalDocument(ids[1], 1, 0, devices, baseline, required, u"b"_s, &error), &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::CollectingProposals);
        QCOMPARE(activation.status().missingProposals, QStringList { u"c"_s });

        // The long-offline device returns and publishes its proposal; no manual
        // repair, no new password and no second exchange area are needed.
        QVERIFY(activation.addProposalDocument(
            proposalDocument(ids[2], 1, 0, devices, baseline, required, u"c"_s, &error), &error));
        QVERIFY(addClaimsForAll(activation, ids, baseline, required, &error));
        QCOMPARE(activation.status().phase, EpochActivation::Phase::Ready);
        QByteArray certificate;
        QVERIFY(activation.activate(&certificate, &error));
        QCOMPARE(activation.currentEpoch(), 1);
    }

    void epochRepositoryIsContentAddressedAndFailsClosed()
    {
        const QList<EpochIdentity> ids { identityFor(u"a"_s), identityFor(u"b"_s) };
        const auto devices = devicesOf(ids);
        const EpochBaseline baseline = baselineFor(u"repository"_s);
        const QStringList required { u"epoch-core"_s };
        QString error;
        const QByteArray proposal = proposalDocument(ids[0], 1, 0, devices, baseline, required, u"repo"_s, &error);
        const auto body = EpochIdentity::verifyDocument(proposal, &error);
        QVERIFY(body.has_value());

        MemoryFolder remote;
        EpochRepository repository(&remote);
        QString path;
        QVERIFY2(repository.publish(proposal, &path, &error), qPrintable(error));
        QVERIFY(path.startsWith(u"Qupil/epochs/1/activation/proposals/"_s));
        QVERIFY(path.endsWith(QString::fromLatin1(EpochIdentity::bodyHash(*body).toHex()) + u".json"_s));
        QVERIFY(repository.publish(proposal, &path, &error));   // identical document is idempotent

        const auto loaded = repository.loadEpoch(1, &error);
        QVERIFY2(loaded.has_value(), qPrintable(error));
        QCOMPARE(loaded->size(), 1);

        const auto claim = claimDocument(ids[0], *EpochProposal::fromBody(*body, &error), required, &error);
        QString claimPath;
        QVERIFY(repository.publish(claim, &claimPath, &error));
        const auto withClaim = repository.loadEpoch(1, &error);
        QVERIFY(withClaim.has_value());
        QCOMPARE(withClaim->size(), 2);

        remote.files[path] = "damaged";
        QVERIFY(!repository.loadEpoch(1, &error).has_value());
        remote.files[path] = proposal;
        remote.files.remove(claimPath);
        const auto withoutClaim = repository.loadEpoch(1, &error);
        QVERIFY(withoutClaim.has_value());
        QCOMPARE(withoutClaim->size(), 1);
    }

    void folderSyncKeepsMissingOrDamagedStoreClosed()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"store"_s), &error), qPrintable(error));
        Store store(&db);
        MemoryFolder cloud;
        FolderSync sync(&store, &cloud);
        FolderSync::Status status = FolderSync::Status::Failed;
        const QByteArray key = sync.unlock(u"secret-password"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        QCOMPARE(key.size(), Crypto::KeySize);

        const QString studentId = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s }, { u"forename"_s, u"Lena"_s } });
        QVERIFY(!studentId.isEmpty());
        FolderSync::Stats stats;
        QCOMPARE(sync.run(key, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QVERIFY(cloud.files.contains(u"Qupil/key.json"_s));

        cloud.files.remove(u"Qupil/key.json"_s);
        QCOMPARE(sync.run(key, u"Laptop"_s, &stats), FolderSync::Status::StoreMissing);
        QVERIFY(!cloud.files.contains(u"Qupil/key.json"_s));
        QCOMPARE(store.select(u"student"_s).size(), 1);

        status = FolderSync::Status::Ok;
        QVERIFY(sync.unlock(u"secret-password"_s, &status).isEmpty());
        QCOMPARE(status, FolderSync::Status::Damaged);

        MemoryFolder fresh;
        FolderSync empty(&store, &fresh);
        QVERIFY(!empty.unlock(u"secret-password"_s, &status).isEmpty());
        QCOMPARE(status, FolderSync::Status::Ok);
        fresh.files[u"Qupil/key.json"_s] = "not json";
        QCOMPARE(empty.run(key, u"Laptop"_s, &stats), FolderSync::Status::Damaged);
    }

    void folderSyncDetectsMissingChangesLayout()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"store-layout"_s), &error), qPrintable(error));
        Store store(&db);
        MemoryFolder cloud;
        FolderSync sync(&store, &cloud);
        FolderSync::Status status = FolderSync::Status::Failed;
        const QByteArray key = sync.unlock(u"layout-password"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        const QString studentId = store.create(u"student"_s, { { u"surname"_s, u"Muster"_s } });
        QVERIFY(!studentId.isEmpty());
        FolderSync::Stats stats;
        QCOMPARE(sync.run(key, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QVERIFY(cloud.files.contains(u"Qupil/store.json"_s));
        QVERIFY(cloud.files.contains(u"Qupil/changes/.qupil-store"_s));
        QVERIFY(cloud.files.contains(u"Qupil/devices/.qupil-store"_s));

        // A store created before the layout marker is upgraded once and then
        // protected by the same rule.
        cloud.files.remove(u"Qupil/store.json"_s);
        cloud.files.remove(u"Qupil/changes/.qupil-store"_s);
        cloud.files.remove(u"Qupil/devices/.qupil-store"_s);
        QCOMPARE(sync.run(key, u"Laptop"_s, &stats), FolderSync::Status::Ok);
        QVERIFY(cloud.files.contains(u"Qupil/store.json"_s));
        QVERIFY(cloud.files.contains(u"Qupil/changes/.qupil-store"_s));

        // Simulate a partially deleted, previously used store: key.json stays,
        // the changes folder disappears.
        for (auto it = cloud.files.begin(); it != cloud.files.end();) {
            if (it.key().startsWith(u"Qupil/changes/"_s))
                it = cloud.files.erase(it);
            else
                ++it;
        }
        cloud.folders.remove(u"Qupil/changes"_s);
        QCOMPARE(sync.run(key, u"Laptop"_s, &stats), FolderSync::Status::Damaged);
        QVERIFY(cloud.files.contains(u"Qupil/key.json"_s));
        QVERIFY(cloud.files.contains(u"Qupil/store.json"_s));
        QVERIFY(!cloud.files.contains(u"Qupil/changes/.qupil-store"_s));
        QCOMPARE(store.select(u"student"_s).size(), 1);
    }

    void folderSyncSeparatesEpochStreamAndAdvertisesCaps()
    {
        Database oldDb;
        Database newDb;
        QString error;
        QVERIFY2(oldDb.open(dbPath(u"old-client"_s), &error), qPrintable(error));
        QVERIFY2(newDb.open(dbPath(u"new-client"_s), &error), qPrintable(error));
        Store oldStore(&oldDb);
        Store newStore(&newDb);
        MemoryFolder cloud;
        FolderSync oldClient(&oldStore, &cloud);
        FolderSync::Status status = FolderSync::Status::Failed;
        const QByteArray key = oldClient.unlock(u"same-password"_s, &status);
        QCOMPARE(status, FolderSync::Status::Ok);
        oldClient.setAppVersion(u"1.9.0 (old)"_s);
        FolderSync::Stats oldStats;
        QCOMPARE(oldClient.run(key, u"Old Laptop"_s, &oldStats), FolderSync::Status::Ok);

        FolderSync newClient(&newStore, &cloud);
        QVERIFY(newClient.setStreamPrefix(u"epochs/1"_s));
        newClient.setAppVersion(u"2.0.0 (new)"_s);
        newClient.setCapabilities({ u"epoch-core"_s, u"epoch-core"_s, u"private-data"_s });
        newClient.setEpoch(1);
        FolderSync::Stats newStats;
        QCOMPARE(newClient.run(key, u"New Laptop"_s, &newStats), FolderSync::Status::Ok);

        QVERIFY(cloud.folders.contains(u"Qupil/changes"_s));
        QVERIFY(cloud.files.contains(u"Qupil/devices/"_s + oldDb.deviceId() + u".bin"_s));
        QVERIFY(cloud.files.contains(u"Qupil/epochs/1/devices/"_s + newDb.deviceId() + u".bin"_s));
        QVERIFY(!cloud.files.contains(u"Qupil/devices/"_s + newDb.deviceId() + u".bin"_s));

        const QJsonObject newDevice = readDeviceFile(cloud, key, u"Qupil/epochs/1/devices/"_s + newDb.deviceId() + u".bin"_s);
        QCOMPARE(newDevice.value(u"epoch"_s).toInt(), 1);
        QCOMPARE(newDevice.value(u"caps"_s).toArray().size(), 2);

        // An unchanged old device file without the additive fields is still
        // readable and becomes epoch 0 with no capabilities.
        const QJsonObject legacyDevice {
            { u"id"_s, u"legacy-device"_s }, { u"name"_s, u"Legacy"_s }, { u"platform"_s, u"test"_s },
            { u"lastSync"_s, u"2026-12-11T10:00:00Z"_s }, { u"app"_s, u"1.9.0"_s }, { u"schema"_s, 8 },
        };
        cloud.files[u"Qupil/devices/legacy-device.bin"_s] =
            Crypto::seal(key, QJsonDocument(legacyDevice).toJson(QJsonDocument::Compact), "qupil-device");
        QCOMPARE(oldClient.run(key, u"Old Laptop"_s, &oldStats), FolderSync::Status::Ok);
        const auto legacy = std::find_if(oldStats.devices.cbegin(), oldStats.devices.cend(),
                                         [](const FolderSync::Device &d) { return d.id == u"legacy-device"_s; });
        QVERIFY(legacy != oldStats.devices.cend());
        QVERIFY(legacy->capabilities.isEmpty());
        QCOMPARE(legacy->epoch, 0);
    }

    void wifiPairingAdvertisesCapsAdditively()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"wifi-server"_s), &error), qPrintable(error));
        Store store(&db);
        const Crypto::KeyPair serverKeys = Crypto::x25519KeyPair();
        const Crypto::KeyPair clientKeys = Crypto::x25519KeyPair();
        const WifiSync::Identity server { u"server"_s, u"Server"_s, serverKeys.secretKey, serverKeys.publicKey,
                                          u"2.1.0"_s, { u"epoch-core"_s }, 1 };
        const WifiSync::Identity client { u"client"_s, u"Client"_s, clientKeys.secretKey, clientKeys.publicKey,
                                          u"1.9.0"_s, {}, 0 };
        WifiSync::ServerState state;
        state.pairingCode = u"482913"_s;
        WifiSync::ServeResult served;
        WifiSync::Peer seenByClient;
        WifiSync::Status clientStatus = WifiSync::Status::Failed;

        auto toServer = std::make_shared<PipeQueue>();
        auto toClient = std::make_shared<PipeQueue>();
        QThread *thread = QThread::create([&] {
            PipeEnd end(toServer, toClient);
            Database serverDb;
            serverDb.open(dbPath(u"wifi-server"_s));
            Store serverStore(&serverDb);
            served = WifiSync::serve(&end, &serverStore, server, state);
        });
        thread->start();
        {
            PipeEnd end(toClient, toServer);
            clientStatus = WifiSync::pair(&end, client, u"482 913"_s, false, {}, &seenByClient);
        }
        thread->wait();
        delete thread;

        QCOMPARE(clientStatus, WifiSync::Status::Ok);
        QCOMPARE(served.status, WifiSync::Status::Ok);
        QCOMPARE(seenByClient.capabilities, QStringList { u"epoch-core"_s });
        QCOMPARE(seenByClient.epoch, 1);
        QVERIFY(served.peer.capabilities.isEmpty());
        QCOMPARE(served.peer.epoch, 0);
        QCOMPARE(served.peer.app, u"1.9.0"_s);

        // A normal Wi-Fi sync carries the same additive information in Stats
        // while old and new clients still exchange their changes.
        WifiSync::ServerState syncState;
        syncState.peers << served.peer;
        WifiSync::ServeResult synced;
        WifiSync::Stats clientStats;
        WifiSync::Status syncStatus = WifiSync::Status::Failed;
        auto toServer2 = std::make_shared<PipeQueue>();
        auto toClient2 = std::make_shared<PipeQueue>();
        QThread *syncThread = QThread::create([&] {
            PipeEnd end(toServer2, toClient2);
            Database serverDb;
            serverDb.open(dbPath(u"wifi-server"_s));
            Store serverStore(&serverDb);
            synced = WifiSync::serve(&end, &serverStore, server, syncState);
        });
        syncThread->start();
        {
            PipeEnd end(toClient2, toServer2);
            Database clientDb;
            QVERIFY2(clientDb.open(dbPath(u"wifi-client"_s), &error), qPrintable(error));
            Store clientStore(&clientDb);
            syncStatus = WifiSync::sync(&end, &clientStore, client, seenByClient, &clientStats, &error);
        }
        syncThread->wait();
        delete syncThread;
        QCOMPARE(syncStatus, WifiSync::Status::Ok);
        QCOMPARE(synced.status, WifiSync::Status::Ok);
        QCOMPARE(clientStats.peerCapabilities, QStringList { u"epoch-core"_s });
        QCOMPARE(clientStats.peerEpoch, 1);
        QVERIFY(synced.stats.peerCapabilities.isEmpty());
        QCOMPARE(synced.stats.peerEpoch, 0);
    }

    void syncCoordinatorSerializesAndRecovers()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"coordinator"_s), &error), qPrintable(error));
        SyncCoordinator coordinator;
        SyncCoordinator::Lease normal;
        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Nextcloud, &normal, &error, &db),
                 SyncCoordinator::BeginResult::Started);
        QVERIFY(normal.valid());

        SyncCoordinator::Lease second;
        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Wifi, &second, &error, &db),
                 SyncCoordinator::BeginResult::Busy);

        SyncCoordinator::BeginResult criticalResult = SyncCoordinator::BeginResult::Invalid;
        SyncCoordinator::Lease critical;
        const QString coordinatorPath = dbPath(u"coordinator"_s);
        // The normal sync is released from a worker with its own connection;
        // beginCritical itself stays on this thread and uses this connection.
        QThread *thread = QThread::create([&, coordinatorPath] {
            Database workerDb;
            workerDb.open(coordinatorPath);
            QTest::qWait(100);
            coordinator.end(normal, &workerDb);
        });
        thread->start();
        criticalResult = coordinator.beginCritical(SyncCoordinator::State::EpochSwitch, &critical, 3000, &error, &db);
        thread->wait();
        delete thread;
        QCOMPARE(criticalResult, SyncCoordinator::BeginResult::Started);
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::EpochSwitch);
        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Nextcloud, &second, &error, &db),
                 SyncCoordinator::BeginResult::Blocked);
        QVERIFY(coordinator.endCritical(critical, &db));
        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Nextcloud, &second, &error, &db),
                 SyncCoordinator::BeginResult::Started);
        coordinator.end(second, &db);

        // Simulated crash: a new coordinator clears a stale normal sync ...
        SyncCoordinator beforeCrash;
        SyncCoordinator::Lease stale;
        QCOMPARE(beforeCrash.tryBegin(SyncCoordinator::Activity::Wifi, &stale, &error, &db),
                 SyncCoordinator::BeginResult::Started);
        SyncCoordinator afterCrash;
        QVERIFY(afterCrash.recover(&db, &error));
        QCOMPARE(afterCrash.status().state, SyncCoordinator::State::Idle);

        // ... but an interrupted critical operation stays fail-closed.
        SyncCoordinator criticalWriter;
        SyncCoordinator::Lease interrupted;
        QCOMPARE(criticalWriter.beginCritical(SyncCoordinator::State::Migrating, &interrupted, 0, &error, &db),
                 SyncCoordinator::BeginResult::Started);
        SyncCoordinator recovered;
        QVERIFY(!recovered.recover(&db, &error));
        QCOMPARE(recovered.status().state, SyncCoordinator::State::Conflict);
        QVERIFY(recovered.clearConflict(&db, &error));
        QCOMPARE(recovered.status().state, SyncCoordinator::State::Idle);
        QVERIFY(criticalWriter.endCritical(interrupted, &db));
    }

    void syncCoordinatorRejectsUnpersistedCriticalStart()
    {
        Database closed;
        SyncCoordinator coordinator;
        SyncCoordinator::Lease lease;
        QString error;
        QCOMPARE(coordinator.beginCritical(SyncCoordinator::State::Migrating, &lease, 0, &error, &closed),
                 SyncCoordinator::BeginResult::PersistenceFailed);
        QVERIFY(!lease.valid());
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::Idle);
        QVERIFY(!error.isEmpty());

        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Nextcloud, &lease, &error, &closed),
                 SyncCoordinator::BeginResult::PersistenceFailed);
        QVERIFY(!lease.valid());
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::Idle);
    }

    void syncCoordinatorCriticalLeaseOwnership()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"coordinator-owner"_s), &error), qPrintable(error));
        SyncCoordinator coordinator;
        SyncCoordinator::Lease lease;
        QCOMPARE(coordinator.beginCritical(SyncCoordinator::State::EpochSwitch, &lease, 0, &error, &db),
                 SyncCoordinator::BeginResult::Started);

        SyncCoordinator::Lease forged = lease;
        forged.owner++;
        QVERIFY(!coordinator.endCritical(forged, &db));
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::EpochSwitch);

        SyncCoordinator other;
        QVERIFY(!other.endCritical(lease, &db));
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::EpochSwitch);

        QVERIFY(coordinator.endCritical(lease, &db));
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::Idle);

        // A normal lease is also owned by its creator.
        SyncCoordinator::Lease normal;
        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Wifi, &normal, &error, &db),
                 SyncCoordinator::BeginResult::Started);
        SyncCoordinator::Lease stolen = normal;
        stolen.owner++;
        QVERIFY(!coordinator.end(stolen, &db));
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::SyncingWifi);
        QVERIFY(coordinator.end(normal, &db));
    }

    void syncCoordinatorConcurrentCriticalRequests()
    {
        Database db;
        QString error;
        const QString path = dbPath(u"coordinator-concurrent"_s);
        QVERIFY2(db.open(path, &error), qPrintable(error));
        SyncCoordinator coordinator;
        SyncCoordinator::Lease normal;
        QCOMPARE(coordinator.tryBegin(SyncCoordinator::Activity::Nextcloud, &normal, &error, &db),
                 SyncCoordinator::BeginResult::Started);

        std::array<SyncCoordinator::BeginResult, 2> results {
            SyncCoordinator::BeginResult::Invalid, SyncCoordinator::BeginResult::Invalid };
        std::array<SyncCoordinator::Lease, 2> leases;
        std::array<QString, 2> errors;
        auto startCritical = [&](int index) {
            QThread *thread = QThread::create([&, index, path] {
                Database workerDb;
                workerDb.open(path);
                results[index] = coordinator.beginCritical(SyncCoordinator::State::EpochSwitch, &leases[index],
                                                           3000, &errors[index], &workerDb);
            });
            thread->start();
            return thread;
        };
        QThread *first = startCritical(0);
        QThread *second = startCritical(1);
        QTest::qWait(150);
        coordinator.end(normal, &db);
        first->wait();
        second->wait();
        delete first;
        delete second;

        int started = 0;
        for (const auto &result : results)
            if (result == SyncCoordinator::BeginResult::Started)
                ++started;
        QCOMPARE(started, 1);
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::EpochSwitch);
        for (int i = 0; i < 2; ++i) {
            if (results[i] == SyncCoordinator::BeginResult::Started) {
                QVERIFY(coordinator.endCritical(leases[i], &db));
            }
        }
        QCOMPARE(coordinator.status().state, SyncCoordinator::State::Idle);
    }

    void legacyGuardRecognizesEpochStates()
    {
        Database db;
        QString error;
        QVERIFY2(db.open(dbPath(u"guard"_s), &error), qPrintable(error));
        QVERIFY(LegacySyncGuard::check(db).allowed());

        QVERIFY(db.setMeta(EpochActivation::StateVersionKey, u"1"_s));
        QVERIFY(db.setMeta(EpochActivation::CurrentKey, u"0"_s));
        QVERIFY(LegacySyncGuard::check(db).allowed());

        QVERIFY(db.setMeta(EpochActivation::CurrentKey, u"1"_s));
        QCOMPARE(LegacySyncGuard::check(db).reason, LegacySyncGuard::Reason::EpochActive);
        QVERIFY(db.setMeta(EpochActivation::CurrentKey, u"0"_s));

        QVERIFY(db.setMeta(SyncCoordinator::StateKey, u"syncing_nextcloud"_s));
        QVERIFY(LegacySyncGuard::check(db).allowed());
        QVERIFY(db.setMeta(SyncCoordinator::StateKey, u"migrating"_s));
        QCOMPARE(LegacySyncGuard::check(db).reason, LegacySyncGuard::Reason::SyncCoordinatorCritical);
        QVERIFY(db.setMeta(SyncCoordinator::StateKey, u"unknown"_s));
        QCOMPARE(LegacySyncGuard::check(db).reason, LegacySyncGuard::Reason::SyncCoordinatorInvalid);
        QVERIFY(db.setMeta(SyncCoordinator::StateKey, QString()));

        QVERIFY(db.setMeta(EpochActivation::CurrentKey, u"abc"_s));
        QCOMPARE(LegacySyncGuard::check(db).reason, LegacySyncGuard::Reason::EpochStateInvalid);
    }
};

QTEST_GUILESS_MAIN(TestEpoch)
#include "tst_epoch.moc"
