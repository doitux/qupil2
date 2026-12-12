// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "EpochM3.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <limits>

#include "Crypto.h"
#include "Database.h"
#include "EpochStream.h"
#include "FolderSync.h"
#include "Store.h"
#include "SyncCoordinator.h"
#include "V9Baseline.h"

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

const QByteArray kDeviceKind = QByteArrayLiteral("epoch-device");
const QByteArray kObservationKind = QByteArrayLiteral("epoch-baseline");
const QByteArray kCertificateKind = QByteArrayLiteral("epoch-certificate");
//! JSON numbers are doubles. This is the largest exactly representable
//! non-negative integer we accept for sequencing.
constexpr double kMaxSafeSequence = 9007199254740991.0;   // 2^53 - 1
const QString kObservationConflictKey = u"epoch/observation_conflicts"_s;

QString text(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toBase64());
}

QByteArray bytes(const QJsonValue &value)
{
    return QByteArray::fromBase64(value.toString().toLatin1());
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

bool sameBaseline(const EpochBaseline &a, const EpochBaseline &b)
{
    return a.dataHash == b.dataHash && a.versionVectorHash == b.versionVectorHash
           && a.schemaVersion == b.schemaVersion;
}

bool parseSequenceCounter(const QString &text, qint64 *value, QString *error)
{
    if (text.isEmpty()) {
        if (error)
            *error = u"the local observation sequence is empty"_s;
        return false;
    }
    for (const QChar character : text) {
        if (!character.isDigit()) {
            if (error)
                *error = u"the local observation sequence is not a non-negative integer"_s;
            return false;
        }
    }
    bool ok = false;
    const qint64 parsed = text.toLongLong(&ok);
    if (!ok || parsed < 0 || parsed > qint64(kMaxSafeSequence)) {
        if (error)
            *error = u"the local observation sequence is out of range"_s;
        return false;
    }
    *value = parsed;
    return true;
}

QString timestamp()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

bool expectedDevice(const QList<EpochDevice> &devices, const QString &id, const QByteArray &key)
{
    for (const EpochDevice &device : devices)
        if (device.id == id)
            return device.publicKey == key;
    return false;
}

class CriticalEpochLease
{
public:
    CriticalEpochLease(Database *db, QString *error)
        : m_db(db)
    {
        if (!db || !db->isOpen()) {
            m_error = u"the local database is not open"_s;
            return;
        }
        const SyncCoordinator::BeginResult result =
            SyncCoordinator::instance().beginCritical(
                SyncCoordinator::State::EpochSwitch, &m_lease, 0, &m_error, db);
        m_held = result == SyncCoordinator::BeginResult::Started;
    }

    ~CriticalEpochLease()
    {
        if (m_held)
            SyncCoordinator::instance().endCritical(m_lease, m_db);
    }

    bool held() const { return m_held; }
    QString error() const { return m_error; }

private:
    Database *m_db = nullptr;
    SyncCoordinator::Lease m_lease;
    bool m_held = false;
    QString m_error;
};

EpochActivation::Phase activationPhase(const EpochActivation::Status &status)
{
    return status.phase;
}

} // namespace

// ---------------------------------------------------------------------------- announcement

bool EpochDeviceAnnouncement::isValid() const
{
    return !deviceId.isEmpty() && publicKey.size() == Crypto::KeySize && schemaVersion >= 1
           && !createdAt.isEmpty();
}

QJsonObject EpochDeviceAnnouncement::body() const
{
    return {
        { u"v"_s, EpochActivation::SnapshotVersion },
        { u"kind"_s, QString::fromLatin1(kDeviceKind) },
        { u"device"_s, deviceId },
        { u"publicKey"_s, text(publicKey) },
        { u"schemaVersion"_s, schemaVersion },
        { u"appVersion"_s, appVersion },
        { u"capabilities"_s, stringsToJson(EpochIdentity::normalizedCapabilities(capabilities)) },
        { u"createdAt"_s, createdAt },
    };
}

std::optional<EpochDeviceAnnouncement> EpochDeviceAnnouncement::fromBody(const QJsonObject &body,
                                                                        QString *error)
{
    const auto reject = [error](const QString &message) {
        if (error)
            *error = message;
        return std::nullopt;
    };
    if (body.value(u"v"_s).toInt() != EpochActivation::SnapshotVersion
        || body.value(u"kind"_s).toString() != QString::fromLatin1(kDeviceKind))
        return reject(u"the device announcement has an unsupported format"_s);
    EpochDeviceAnnouncement announcement;
    announcement.deviceId = body.value(u"device"_s).toString();
    announcement.publicKey = bytes(body.value(u"publicKey"_s));
    announcement.schemaVersion = body.value(u"schemaVersion"_s).toInt();
    announcement.appVersion = body.value(u"appVersion"_s).toString();
    announcement.capabilities = stringsFromJson(body.value(u"capabilities"_s));
    announcement.createdAt = body.value(u"createdAt"_s).toString();
    if (!announcement.isValid())
        return reject(u"the device announcement is incomplete"_s);
    if (EpochIdentity::canonicalBody(announcement.body()) != EpochIdentity::canonicalBody(body))
        return reject(u"the device announcement is not canonical"_s);
    return announcement;
}

QByteArray EpochDeviceAnnouncement::signedDocument(const EpochIdentity &identity,
                                                   QString *error) const
{
    if (!isValid()) {
        if (error)
            *error = u"the device announcement is incomplete"_s;
        return {};
    }
    if (identity.deviceId != deviceId || identity.publicKey != publicKey) {
        if (error)
            *error = u"the device announcement belongs to another device"_s;
        return {};
    }
    return identity.signBody(body(), error);
}

// ---------------------------------------------------------------------------- bootstrap

const QString EpochBootstrap::MetaKey = u"epoch/bootstrap"_s;

bool EpochBootstrap::addLocal(const EpochIdentity &identity, QString *error)
{
    if (!identity.isValid()) {
        if (error)
            *error = u"the local epoch identity is invalid"_s;
        return false;
    }
    EpochDeviceAnnouncement announcement;
    announcement.deviceId = identity.deviceId;
    announcement.publicKey = identity.publicKey;
    announcement.schemaVersion = identity.schemaVersion;
    announcement.appVersion = identity.appVersion;
    announcement.capabilities = identity.normalizedCapabilities();
    announcement.createdAt = timestamp();
    const QByteArray document = announcement.signedDocument(identity, error);
    if (document.isEmpty())
        return false;
    return addAnnouncement(document, true, error);
}

bool EpochBootstrap::addAnnouncement(const QByteArray &document, bool approve, QString *error)
{
    const auto body = EpochIdentity::verifyDocument(document, error);
    if (!body)
        return false;
    const auto announcement = EpochDeviceAnnouncement::fromBody(*body, error);
    if (!announcement)
        return false;
    if (!announcement->deviceId.isEmpty()
        && (announcement->deviceId != body->value(u"device"_s).toString()
            || announcement->publicKey != bytes(body->value(u"publicKey"_s)))) {
        if (error)
            *error = u"the device announcement identity is inconsistent"_s;
        return false;
    }

    const auto existingApproved = m_approved.constFind(announcement->deviceId);
    const auto existingPending = m_pending.constFind(announcement->deviceId);
    if (existingApproved != m_approved.cend()
        || existingPending != m_pending.cend()) {
        const Entry &existing = existingApproved != m_approved.cend() ? *existingApproved
                                                                       : *existingPending;
        if (existing.announcement.publicKey != announcement->publicKey) {
            if (error)
                *error = u"a device with this id already announced another key"_s;
            return false;
        }
        if (existing.document == document)
            return true;
    }

    Entry entry;
    entry.announcement = *announcement;
    entry.document = document;
    if (approve) {
        m_pending.remove(announcement->deviceId);
        m_approved.insert(announcement->deviceId, entry);
    } else if (existingApproved == m_approved.cend()) {
        m_pending.insert(announcement->deviceId, entry);
    }
    return true;
}

bool EpochBootstrap::approve(const QString &deviceId, const QByteArray &publicKey,
                             QString *error)
{
    const auto approved = m_approved.constFind(deviceId);
    if (approved != m_approved.cend()) {
        if (approved->announcement.publicKey != publicKey) {
            if (error)
                *error = u"the approved device has another key"_s;
            return false;
        }
        return true;
    }
    const auto pending = m_pending.find(deviceId);
    if (pending == m_pending.end()) {
        if (error)
            *error = u"the device has not announced itself"_s;
        return false;
    }
    if (pending->announcement.publicKey != publicKey) {
        if (error)
            *error = u"the announced device key does not match"_s;
        return false;
    }
    m_approved.insert(deviceId, *pending);
    m_pending.erase(pending);
    return true;
}

QList<EpochDevice> EpochBootstrap::approvedDevices() const
{
    QList<EpochDevice> devices;
    for (const Entry &entry : m_approved)
        devices << EpochDevice { entry.announcement.deviceId, entry.announcement.publicKey };
    std::sort(devices.begin(), devices.end(),
              [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
    return devices;
}

QList<EpochDevice> EpochBootstrap::pendingDevices() const
{
    QList<EpochDevice> devices;
    for (const Entry &entry : m_pending)
        devices << EpochDevice { entry.announcement.deviceId, entry.announcement.publicKey };
    std::sort(devices.begin(), devices.end(),
              [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
    return devices;
}

QStringList EpochBootstrap::capabilities(const QString &deviceId) const
{
    const auto approved = m_approved.constFind(deviceId);
    if (approved != m_approved.cend())
        return EpochIdentity::normalizedCapabilities(approved->announcement.capabilities);
    const auto pending = m_pending.constFind(deviceId);
    return pending != m_pending.cend()
               ? EpochIdentity::normalizedCapabilities(pending->announcement.capabilities)
               : QStringList();
}

bool EpochBootstrap::save(Database &db, QString *error) const
{
    QJsonArray approved;
    for (const Entry &entry : m_approved)
        approved.append(text(entry.document));
    QJsonArray pending;
    for (const Entry &entry : m_pending)
        pending.append(text(entry.document));
    const QJsonObject object {
        { u"v"_s, EpochActivation::SnapshotVersion },
        { u"approved"_s, approved },
        { u"pending"_s, pending },
    };
    if (!db.setMeta(MetaKey, QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)))) {
        if (error)
            *error = u"the epoch bootstrap state could not be saved"_s;
        return false;
    }
    return true;
}

std::optional<EpochBootstrap> EpochBootstrap::load(Database &db, QString *error)
{
    const QString stored = db.meta(MetaKey);
    if (stored.isEmpty())
        return EpochBootstrap();
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(stored.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != EpochActivation::SnapshotVersion) {
        if (error)
            *error = u"the epoch bootstrap state is malformed"_s;
        return std::nullopt;
    }
    EpochBootstrap bootstrap;
    const QJsonObject object = document.object();
    for (const QJsonValue &value : object.value(u"approved"_s).toArray()) {
        const QByteArray documentBytes = bytes(value);
        const auto body = EpochIdentity::verifyDocument(documentBytes, error);
        if (!body)
            return std::nullopt;
        const auto announcement = EpochDeviceAnnouncement::fromBody(*body, error);
        if (!announcement || !bootstrap.addAnnouncement(documentBytes, true, error))
            return std::nullopt;
    }
    for (const QJsonValue &value : object.value(u"pending"_s).toArray()) {
        const QByteArray documentBytes = bytes(value);
        const auto body = EpochIdentity::verifyDocument(documentBytes, error);
        if (!body)
            return std::nullopt;
        const auto announcement = EpochDeviceAnnouncement::fromBody(*body, error);
        if (!announcement || !bootstrap.addAnnouncement(documentBytes, false, error))
            return std::nullopt;
    }
    return bootstrap;
}

// ---------------------------------------------------------------------------- observation

bool EpochBaselineObservation::isValid() const
{
    return epoch >= 1 && sequence >= 0 && baseline.isValid()
           && !deviceId.isEmpty() && publicKey.size() == Crypto::KeySize
           && !createdAt.isEmpty() && !nonce.isEmpty();
}

QJsonObject EpochBaselineObservation::body() const
{
    return {
        { u"v"_s, EpochActivation::SnapshotVersion },
        { u"kind"_s, QString::fromLatin1(kObservationKind) },
        { u"device"_s, deviceId },
        { u"publicKey"_s, text(publicKey) },
        { u"epoch"_s, epoch },
        { u"sequence"_s, double(sequence) },
        { u"baseline"_s, baseline.toJson() },
        { u"capabilities"_s, stringsToJson(EpochIdentity::normalizedCapabilities(capabilities)) },
        { u"createdAt"_s, createdAt },
        { u"nonce"_s, nonce },
    };
}

std::optional<EpochBaselineObservation> EpochBaselineObservation::fromBody(const QJsonObject &body,
                                                                           QString *error)
{
    const auto reject = [error](const QString &message) {
        if (error)
            *error = message;
        return std::nullopt;
    };
    if (body.value(u"v"_s).toInt() != EpochActivation::SnapshotVersion
        || body.value(u"kind"_s).toString() != QString::fromLatin1(kObservationKind))
        return reject(u"the baseline observation has an unsupported format"_s);
    EpochBaselineObservation observation;
    observation.deviceId = body.value(u"device"_s).toString();
    observation.publicKey = bytes(body.value(u"publicKey"_s));
    observation.epoch = body.value(u"epoch"_s).toInt();
    const QJsonValue sequenceValue = body.value(u"sequence"_s);
    if (!sequenceValue.isDouble())
        return reject(u"the baseline observation sequence is not a number"_s);
    const double rawSequence = sequenceValue.toDouble();
    if (!std::isfinite(rawSequence) || rawSequence < 0
        || rawSequence > kMaxSafeSequence || std::floor(rawSequence) != rawSequence)
        return reject(u"the baseline observation sequence is invalid"_s);
    observation.sequence = static_cast<qint64>(rawSequence);
    const auto baseline = EpochBaseline::fromJson(body.value(u"baseline"_s).toObject());
    if (!baseline)
        return reject(u"the baseline observation has no valid baseline"_s);
    observation.baseline = *baseline;
    observation.capabilities = stringsFromJson(body.value(u"capabilities"_s));
    observation.createdAt = body.value(u"createdAt"_s).toString();
    observation.nonce = body.value(u"nonce"_s).toString();
    if (!observation.isValid())
        return reject(u"the baseline observation is incomplete"_s);
    if (EpochIdentity::canonicalBody(observation.body()) != EpochIdentity::canonicalBody(body))
        return reject(u"the baseline observation is not canonical"_s);
    return observation;
}

QByteArray EpochBaselineObservation::signedDocument(const EpochIdentity &identity,
                                                    QString *error) const
{
    if (!isValid()) {
        if (error)
            *error = u"the baseline observation is incomplete"_s;
        return {};
    }
    if (identity.deviceId != deviceId || identity.publicKey != publicKey) {
        if (error)
            *error = u"the baseline observation belongs to another device"_s;
        return {};
    }
    return identity.signBody(body(), error);
}

// ---------------------------------------------------------------------------- progress

EpochProgress::EpochProgress(const QList<EpochDevice> &expectedDevices,
                             const QStringList &requiredCapabilities)
{
    setExpectedDevices(expectedDevices);
    setRequiredCapabilities(requiredCapabilities);
}

void EpochProgress::setExpectedDevices(const QList<EpochDevice> &devices)
{
    m_expected = devices;
    std::sort(m_expected.begin(), m_expected.end(),
              [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
}

void EpochProgress::setRequiredCapabilities(const QStringList &capabilities)
{
    m_required = EpochIdentity::normalizedCapabilities(capabilities);
}

bool EpochProgress::addObservation(const QByteArray &document, int epoch, QString *error)
{
    const auto body = EpochIdentity::verifyDocument(document, error);
    if (!body)
        return false;
    const auto observation = EpochBaselineObservation::fromBody(*body, error);
    if (!observation)
        return false;
    if (observation->epoch != epoch) {
        if (error)
            *error = u"the baseline observation belongs to another epoch"_s;
        return false;
    }
    if (!expectedDevice(m_expected, observation->deviceId, observation->publicKey)) {
        if (error)
            *error = u"the baseline observation comes from an unexpected device"_s;
        return false;
    }

    const auto existing = m_latest.constFind(observation->deviceId);
    if (existing == m_latest.cend() || observation->sequence > existing->sequence) {
        m_latest.insert(observation->deviceId, *observation);
        m_latestDocument.insert(observation->deviceId, document);
        return true;
    }
    if (observation->sequence < existing->sequence)
        return true;
    if (existing->baseline.dataHash != observation->baseline.dataHash
        || existing->baseline.versionVectorHash != observation->baseline.versionVectorHash
        || existing->baseline.schemaVersion != observation->baseline.schemaVersion
        || EpochIdentity::normalizedCapabilities(existing->capabilities)
               != EpochIdentity::normalizedCapabilities(observation->capabilities)) {
        m_conflict = true;
        m_conflictText = u"a device published two different observations with the same sequence"_s;
        bool recorded = false;
        for (const ObservationConflict &conflict : std::as_const(m_conflicts)) {
            if (conflict.epoch == epoch && conflict.deviceId == observation->deviceId
                && conflict.sequence == observation->sequence
                && conflict.firstDocument == m_latestDocument.value(observation->deviceId)
                && conflict.secondDocument == document) {
                recorded = true;
                break;
            }
        }
        if (!recorded) {
            ObservationConflict conflict;
            conflict.epoch = epoch;
            conflict.deviceId = observation->deviceId;
            conflict.sequence = observation->sequence;
            conflict.firstDocument = m_latestDocument.value(observation->deviceId);
            conflict.secondDocument = document;
            conflict.reason = m_conflictText;
            m_conflicts << conflict;
        }
        if (error)
            *error = m_conflictText;
        return false;
    }
    return true;
}

int EpochProgress::addObservations(const QList<QByteArray> &documents, int epoch, QString *error)
{
    int accepted = 0;
    for (const QByteArray &document : documents) {
        if (!addObservation(document, epoch, error))
            return -1;
        ++accepted;
    }
    return accepted;
}

EpochProgress::Status EpochProgress::status(const EpochBaseline &localBaseline) const
{
    Status status;
    if (m_conflict) {
        status.phase = Phase::Conflict;
        status.error = m_conflictText;
        return status;
    }
    if (m_expected.isEmpty()) {
        status.phase = Phase::WaitingForDevices;
        status.error = u"the expected device set is empty"_s;
        return status;
    }
    for (const EpochDevice &device : m_expected) {
        const auto observation = m_latest.constFind(device.id);
        if (observation == m_latest.cend())
            status.missingDevices << device.id;
    }
    if (!status.missingDevices.isEmpty()) {
        status.phase = Phase::WaitingForDevices;
        return status;
    }
    for (const EpochDevice &device : m_expected) {
        const auto observation = m_latest.constFind(device.id);
        if (!sameBaseline(observation->baseline, localBaseline))
            status.baselineMismatch << device.id;
    }
    if (!status.baselineMismatch.isEmpty()) {
        status.phase = Phase::WaitingForBaseline;
        return status;
    }
    for (const EpochDevice &device : m_expected) {
        const QStringList capabilities =
            EpochIdentity::normalizedCapabilities(m_latest.value(device.id).capabilities);
        for (const QString &required : m_required) {
            if (!capabilities.contains(required)) {
                status.missingCapabilities << device.id;
                break;
            }
        }
    }
    if (!status.missingCapabilities.isEmpty()) {
        status.phase = Phase::WaitingForCapabilities;
        return status;
    }
    status.phase = Phase::Ready;
    return status;
}

std::optional<EpochBaselineObservation> EpochProgress::latest(const QString &deviceId) const
{
    const auto it = m_latest.constFind(deviceId);
    if (it == m_latest.cend())
        return std::nullopt;
    return *it;
}

// ---------------------------------------------------------------------------- certificate audit

const QString EpochCertificateAudit::MetaKey = u"epoch/certificate_audit"_s;

bool EpochCertificateAudit::observe(int epoch, const QByteArray &certificate,
                                    const QList<EpochDevice> &expectedDevices,
                                    QString *error)
{
    if (hasConflict()) {
        if (error)
            *error = m_reason;
        return false;
    }
    if (epoch < 1 || certificate.isEmpty() || expectedDevices.isEmpty()) {
        if (error)
            *error = u"the certificate audit input is incomplete"_s;
        return false;
    }
    if (!EpochActivation::verifyCertificate(certificate, expectedDevices, epoch, error))
        return false;
    if (m_epoch != epoch) {
        if (m_epoch != 0 && epoch < m_epoch) {
            if (error)
                *error = u"the certificate belongs to an older epoch"_s;
            return false;
        }
        m_epoch = epoch;
        m_acceptedHash.clear();
        m_conflictHash.clear();
        m_reason.clear();
    }
    const QByteArray hash = Crypto::hash(certificate, 32);
    if (m_acceptedHash.isEmpty()) {
        m_acceptedHash = hash;
        return true;
    }
    if (m_acceptedHash == hash)
        return true;
    if (!m_conflictHash.isEmpty()) {
        if (error)
            *error = m_reason;
        return false;
    }
    m_conflictHash = hash;
    m_reason = u"two valid active epoch certificates have different content"_s;
    if (error)
        *error = m_reason;
    return false;
}

bool EpochCertificateAudit::save(Database &db, QString *error) const
{
    const QJsonObject object {
        { u"v"_s, EpochActivation::SnapshotVersion },
        { u"epoch"_s, m_epoch },
        { u"accepted"_s, text(m_acceptedHash) },
        { u"conflict"_s, text(m_conflictHash) },
        { u"reason"_s, m_reason },
    };
    if (!db.setMeta(MetaKey, QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)))) {
        if (error)
            *error = u"the certificate audit state could not be saved"_s;
        return false;
    }
    return true;
}

std::optional<EpochCertificateAudit> EpochCertificateAudit::load(Database &db, QString *error)
{
    const QString stored = db.meta(MetaKey);
    if (stored.isEmpty())
        return EpochCertificateAudit();
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(stored.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != EpochActivation::SnapshotVersion) {
        if (error)
            *error = u"the certificate audit state is malformed"_s;
        return std::nullopt;
    }
    EpochCertificateAudit audit;
    const QJsonObject object = document.object();
    audit.m_epoch = object.value(u"epoch"_s).toInt();
    audit.m_acceptedHash = bytes(object.value(u"accepted"_s));
    audit.m_conflictHash = bytes(object.value(u"conflict"_s));
    audit.m_reason = object.value(u"reason"_s).toString();
    if (audit.m_epoch < 0
        || (audit.m_epoch > 0 && audit.m_acceptedHash.size() != 32)
        || (!audit.m_acceptedHash.isEmpty() && audit.m_acceptedHash.size() != 32)
        || (!audit.m_conflictHash.isEmpty() && audit.m_conflictHash.size() != 32)) {
        if (error)
            *error = u"the certificate audit state is invalid"_s;
        return std::nullopt;
    }
    return audit;
}

// ---------------------------------------------------------------------------- orchestrator

bool EpochProductOrchestrator::loadObservationConflict(int epoch, QString *error)
{
    const QString stored = m_options.db->meta(kObservationConflictKey);
    if (stored.isEmpty())
        return true;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(stored.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()
        || document.object().value(u"v"_s).toInt() != EpochActivation::SnapshotVersion) {
        if (error)
            *error = u"the persisted observation conflicts are malformed"_s;
        return false;
    }
    for (const QJsonValue &value : document.object().value(u"conflicts"_s).toArray()) {
        const QJsonObject object = value.toObject();
        const int conflictEpoch = object.value(u"epoch"_s).toInt(-1);
        const QString device = object.value(u"device"_s).toString();
        const qint64 sequence = object.value(u"sequence"_s).toVariant().toLongLong();
        const QByteArray first = bytes(object.value(u"first"_s));
        const QByteArray second = bytes(object.value(u"second"_s));
        if (conflictEpoch < 0 || device.isEmpty() || sequence < 0 || first.isEmpty()
            || second.isEmpty()) {
            if (error)
                *error = u"the persisted observation conflicts are invalid"_s;
            return false;
        }
        if (conflictEpoch == epoch) {
            m_observationConflict = true;
            m_observationConflictText =
                u"a previously observed baseline conflict for this transition remains unresolved"_s;
        }
    }
    return true;
}

bool EpochProductOrchestrator::saveObservationConflicts(
    int epoch, const QList<EpochProgress::ObservationConflict> &conflicts, QString *error)
{
    QJsonArray stored;
    const QString existing = m_options.db->meta(kObservationConflictKey);
    if (!existing.isEmpty()) {
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(existing.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            if (error)
                *error = u"the persisted observation conflicts are malformed"_s;
            return false;
        }
        stored = document.object().value(u"conflicts"_s).toArray();
    }
    QSet<QString> known;
    for (const QJsonValue &value : std::as_const(stored)) {
        const QJsonObject object = value.toObject();
        known.insert(QString::number(object.value(u"epoch"_s).toInt(-1)) + u'|'
                     + object.value(u"device"_s).toString() + u'|'
                     + object.value(u"sequence"_s).toVariant().toString() + u'|'
                     + object.value(u"first"_s).toString() + u'|'
                     + object.value(u"second"_s).toString());
    }
    for (const EpochProgress::ObservationConflict &conflict : conflicts) {
        const QString key = QString::number(epoch) + u'|' + conflict.deviceId + u'|'
                            + QString::number(conflict.sequence) + u'|'
                            + text(conflict.firstDocument) + u'|' + text(conflict.secondDocument);
        if (known.contains(key))
            continue;
        known.insert(key);
        stored.append(QJsonObject {
            { u"epoch"_s, epoch },
            { u"device"_s, conflict.deviceId },
            { u"sequence"_s, double(conflict.sequence) },
            { u"first"_s, text(conflict.firstDocument) },
            { u"second"_s, text(conflict.secondDocument) },
            { u"reason"_s, conflict.reason },
        });
    }
    const QJsonObject object {
        { u"v"_s, EpochActivation::SnapshotVersion },
        { u"conflicts"_s, stored },
    };
    if (!m_options.db->setMeta(kObservationConflictKey,
                               QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)))) {
        if (error)
            *error = u"the observation conflict could not be persisted"_s;
        return false;
    }
    return true;
}

EpochProductOrchestrator::EpochProductOrchestrator(const Options &options)
    : m_options(options)
{
    if (m_options.db && m_options.db->isOpen()) {
        QString bootstrapError;
        const auto bootstrap = EpochBootstrap::load(*m_options.db, &bootstrapError);
        if (bootstrap)
            m_bootstrap = *bootstrap;
        else
            m_stateError = bootstrapError;
    }
    if (m_options.expectedDevices.isEmpty() && !m_bootstrap.approvedDevices().isEmpty())
        m_options.expectedDevices = m_bootstrap.approvedDevices();
    m_progress.setExpectedDevices(m_options.expectedDevices);
    m_progress.setRequiredCapabilities(m_options.requiredCapabilities);
    m_activation = EpochActivation(m_options.expectedDevices, 0);
}

EpochProductOrchestrator::~EpochProductOrchestrator() = default;

bool EpochProductOrchestrator::enabled() const
{
    return m_options.mode == Mode::ProtectedTest && m_options.db && m_options.db->isOpen();
}

bool EpochProductOrchestrator::stateReady(QString *error) const
{
    if (m_stateError.isEmpty())
        return true;
    if (error)
        *error = m_stateError;
    return false;
}

std::optional<EpochBaseline> EpochProductOrchestrator::currentLocalBaseline(QString *error) const
{
    if (!m_options.db || !m_options.db->isOpen()) {
        if (error)
            *error = u"the local database is not open"_s;
        return std::nullopt;
    }
    Store store(m_options.db);
    const auto snapshot = V9Baseline::capture(store, error);
    if (!snapshot)
        return std::nullopt;
    return snapshot->value;
}

bool EpochProductOrchestrator::baselineIsCurrent(const EpochBaseline &provided,
                                                 QString *error) const
{
    const auto current = currentLocalBaseline(error);
    if (!current)
        return false;
    if (provided.dataHash != current->dataHash
        || provided.versionVectorHash != current->versionVectorHash
        || provided.schemaVersion != current->schemaVersion) {
        if (error)
            *error = u"the supplied baseline no longer matches the current local database state"_s;
        return false;
    }
    return true;
}

bool EpochProductOrchestrator::loadCertificateAudit(QString *error)
{
    const auto audit = EpochCertificateAudit::load(*m_options.db, error);
    if (!audit) {
        if (error && error->isEmpty())
            *error = u"the certificate audit state is unreadable"_s;
        return false;
    }
    m_audit = *audit;
    return true;
}

bool EpochProductOrchestrator::loadActivation(QString *error)
{
    if (m_activationLoaded)
        return true;
    QString loadError;
    const auto loaded = EpochActivation::load(*m_options.db, &loadError);
    if (!loaded) {
        if (!loadError.isEmpty()) {
            if (error)
                *error = loadError;
            return false;
        }
        m_activation = EpochActivation(m_options.expectedDevices, 0);
        m_activationLoaded = true;
        return true;
    }
    m_activation = *loaded;
    QList<EpochDevice> configured = m_options.expectedDevices;
    std::sort(configured.begin(), configured.end(),
              [](const EpochDevice &a, const EpochDevice &b) { return a.id < b.id; });
    if (!m_activation.expectedDevices().isEmpty() && !configured.isEmpty()
        && m_activation.expectedDevices() != configured) {
        if (error)
            *error = u"the expected device set differs from the local epoch state"_s;
        return false;
    }
    if (m_activation.expectedDevices().isEmpty())
        m_activation.setExpectedDevices(m_options.expectedDevices);
    m_activationLoaded = true;
    return true;
}

void EpochProductOrchestrator::updateStatus(const EpochProgress::Status &progress,
                                            const EpochActivation::Status &activation)
{
    m_status = Status();
    m_status.currentEpoch = activation.currentEpoch;
    m_status.candidateEpoch = activation.candidateEpoch;
    m_status.proposalHash = activation.proposalHash;
    m_status.missingDevices = progress.missingDevices;
    m_status.baselineMismatch = progress.baselineMismatch;
    m_status.missingCapabilities = progress.missingCapabilities;

    if (m_audit.hasConflict()) {
        m_status.phase = Phase::CertificateConflict;
        m_status.error = m_audit.conflictText();
        return;
    }
    if (m_options.expectedDevices.isEmpty() && m_activation.expectedDevices().isEmpty()) {
        m_status.phase = Phase::Bootstrap;
        return;
    }
    if (activation.phase == EpochActivation::Phase::Conflict) {
        m_status.phase = Phase::Conflict;
        m_status.error = activation.error;
        return;
    }
    if (activation.phase == EpochActivation::Phase::Active) {
        m_status.phase = Phase::Active;
        return;
    }
    if (progress.phase == EpochProgress::Phase::Conflict) {
        m_status.phase = Phase::Conflict;
        m_status.error = progress.error;
        return;
    }
    switch (progress.phase) {
    case EpochProgress::Phase::WaitingForDevices:
        m_status.phase = Phase::WaitingForDevices;
        m_status.error = progress.error;
        return;
    case EpochProgress::Phase::WaitingForBaseline:
        m_status.phase = Phase::WaitingForBaseline;
        return;
    case EpochProgress::Phase::WaitingForCapabilities:
        m_status.phase = Phase::WaitingForCapabilities;
        return;
    case EpochProgress::Phase::Conflict:
        m_status.phase = Phase::Conflict;
        m_status.error = progress.error;
        return;
    case EpochProgress::Phase::Ready:
        break;
    }

    switch (activationPhase(activation)) {
    case EpochActivation::Phase::Legacy:
        m_status.phase = Phase::BaselineReady;
        break;
    case EpochActivation::Phase::CollectingProposals:
        m_status.phase = Phase::CollectingProposals;
        break;
    case EpochActivation::Phase::CollectingClaims:
        m_status.phase = Phase::CollectingClaims;
        break;
    case EpochActivation::Phase::Ready:
        m_status.phase = Phase::Ready;
        break;
    case EpochActivation::Phase::Active:
        m_status.phase = Phase::Active;
        break;
    case EpochActivation::Phase::Conflict:
        m_status.phase = Phase::Conflict;
        m_status.error = activation.error;
        break;
    }
}

bool EpochProductOrchestrator::publishObservation(const EpochBaseline &baseline,
                                                  const QStringList &capabilities,
                                                  QString *error)
{
    if (!enabled()) {
        if (error)
            *error = u"the protected epoch orchestration is disabled"_s;
        return false;
    }
    if (!stateReady(error))
        return false;
    if (!baseline.isValid()) {
        if (error)
            *error = u"the local epoch baseline is invalid"_s;
        return false;
    }
    CriticalEpochLease lease(m_options.db, error);
    if (!lease.held()) {
        if (error && error->isEmpty())
            *error = lease.error();
        return false;
    }
    if (!loadActivation(error))
        return false;
    if (!baselineIsCurrent(baseline, error))
        return false;
    if (!expectedDevice(m_activation.expectedDevices(), m_options.identity.deviceId,
                        m_options.identity.publicKey)) {
        if (error)
            *error = u"this device is not part of the expected epoch device set"_s;
        return false;
    }
    const int epoch = m_activation.currentEpoch() + 1;
    qint64 previousSequence = 0;
    if (!parseSequenceCounter(m_options.db->meta(u"epoch/observation_sequence"_s, u"0"_s),
                              &previousSequence, error))
        return false;
    if (previousSequence >= qint64(kMaxSafeSequence)) {
        if (error)
            *error = u"the local observation sequence is exhausted"_s;
        return false;
    }
    const qint64 sequence = previousSequence + 1;
    if (!m_options.db->setMeta(u"epoch/observation_sequence"_s, QString::number(sequence))) {
        if (error)
            *error = u"the observation sequence could not be persisted"_s;
        return false;
    }
    EpochBaselineObservation observation;
    observation.epoch = epoch;
    observation.sequence = sequence;
    observation.baseline = baseline;
    observation.capabilities = EpochIdentity::normalizedCapabilities(capabilities);
    observation.deviceId = m_options.identity.deviceId;
    observation.publicKey = m_options.identity.publicKey;
    observation.createdAt = timestamp();
    observation.nonce = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QByteArray document = observation.signedDocument(m_options.identity, error);
    if (document.isEmpty())
        return false;
    EpochRepository repository(m_options.remote, m_options.root);
    return repository.publish(document, nullptr, error);
}

EpochProductOrchestrator::Status EpochProductOrchestrator::refresh(
    const EpochBaseline &localBaseline, const QStringList &localCapabilities, QString *error)
{
    m_localBaseline = localBaseline;
    m_localCapabilities = EpochIdentity::normalizedCapabilities(localCapabilities);
    m_baselineReady = false;
    if (!enabled()) {
        m_status = Status();
        m_status.phase = Phase::Disabled;
        return m_status;
    }
    if (!stateReady(error)) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = error ? *error : m_stateError;
        return m_status;
    }
    if (!localBaseline.isValid()) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = u"the local epoch baseline is invalid"_s;
        if (error)
            *error = m_status.error;
        return m_status;
    }
    CriticalEpochLease lease(m_options.db, error);
    if (!lease.held()) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = error && !error->isEmpty() ? *error : lease.error();
        return m_status;
    }
    if (!baselineIsCurrent(localBaseline, error)) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = error ? *error : u"the supplied baseline is stale"_s;
        return m_status;
    }
    if (!loadActivation(error)) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = error ? *error : u"the local epoch state is unreadable"_s;
        return m_status;
    }
    QString bootstrapError;
    const auto bootstrap = EpochBootstrap::load(*m_options.db, &bootstrapError);
    if (!bootstrap) {
        m_stateError = bootstrapError;
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = bootstrapError;
        if (error)
            *error = bootstrapError;
        return m_status;
    }
    m_bootstrap = *bootstrap;
    m_stateError.clear();
    if (m_activation.expectedDevices().isEmpty() && !m_bootstrap.approvedDevices().isEmpty())
        m_activation.setExpectedDevices(m_bootstrap.approvedDevices());

    const auto audit = EpochCertificateAudit::load(*m_options.db, error);
    if (!audit) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        if (error && error->isEmpty())
            *error = u"the certificate audit state is unreadable"_s;
        m_status.error = error ? *error : QString();
        return m_status;
    }
    m_audit = *audit;
    const int activeEpoch = m_activation.currentEpoch();
    if (activeEpoch > 0) {
        // The locally persisted active certificate is the primary anchor.
        // A manipulable remote store may hide it; that must not turn a
        // competing certificate into the first trusted value.
        const QByteArray localCertificate = m_activation.certificate();
        if (localCertificate.isEmpty()) {
            m_status = Status();
            m_status.phase = Phase::CertificateConflict;
            m_status.error = u"the locally active epoch has no persisted certificate"_s;
            if (error)
                *error = m_status.error;
            return m_status;
        }
        if (!m_audit.observe(activeEpoch, localCertificate,
                             m_activation.expectedDevices(), error)) {
            QString persistError;
            if (!m_audit.save(*m_options.db, &persistError)) {
                m_status = Status();
                m_status.phase = Phase::Conflict;
                m_status.error = persistError;
                if (error)
                    *error = persistError;
                return m_status;
            }
            m_status = Status();
            m_status.phase = Phase::CertificateConflict;
            m_status.error = error ? *error : m_audit.conflictText();
            return m_status;
        }
        if (!m_audit.save(*m_options.db, error)) {
            m_status = Status();
            m_status.phase = Phase::Conflict;
            return m_status;
        }
    }
    // Observations belong to one transition only. Rebuild the gate so a new
    // epoch cannot inherit the previous epoch's baseline readiness.
    m_progress = EpochProgress(m_activation.expectedDevices(),
                               m_options.requiredCapabilities);

    const int targetEpoch = m_activation.currentEpoch() + 1;
    if (!loadObservationConflict(targetEpoch, error)) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = error ? *error : u"the observation conflict state is unreadable"_s;
        return m_status;
    }
    if (m_observationConflict) {
        m_status = Status();
        m_status.phase = Phase::Conflict;
        m_status.error = m_observationConflictText;
        return m_status;
    }
    EpochRepository repository(m_options.remote, m_options.root);
    if (m_options.remote) {
        const auto documents = repository.loadEpoch(targetEpoch, error);
        if (!documents) {
            m_status = Status();
            m_status.phase = Phase::Conflict;
            m_status.error = error ? *error : u"the epoch documents are unreadable"_s;
            return m_status;
        }
        if (m_activation.importDocuments(*documents, error) < 0) {
            m_status = Status();
            m_status.phase = Phase::Conflict;
            m_status.error = error ? *error : u"the epoch documents are invalid"_s;
            return m_status;
        }
        const auto observations = repository.loadObservations(targetEpoch, error);
        if (!observations) {
            m_status = Status();
            m_status.phase = Phase::Conflict;
            m_status.error = error ? *error : u"the epoch observations are unreadable"_s;
            return m_status;
        }
        if (m_progress.addObservations(*observations, targetEpoch, error) < 0) {
            m_observationConflict = true;
            m_observationConflictText = error && !error->isEmpty()
                                            ? *error
                                            : u"the epoch observations contradict each other"_s;
            if (!m_progress.conflicts().isEmpty()
                && !saveObservationConflicts(targetEpoch, m_progress.conflicts(), error)) {
                m_status = Status();
                m_status.phase = Phase::Conflict;
                m_status.error = error ? *error : u"the observation conflict could not be persisted"_s;
                return m_status;
            }
            m_status = Status();
            m_status.phase = Phase::Conflict;
            m_status.error = m_observationConflictText;
            return m_status;
        }
        const int certificateEpoch =
            m_activation.currentEpoch() > 0 ? m_activation.currentEpoch() : targetEpoch;
        const auto certificates = repository.loadCertificates(certificateEpoch, error);
        if (!certificates) {
            m_status = Status();
            m_status.phase = Phase::Conflict;
            m_status.error = error ? *error : u"the epoch certificates are unreadable"_s;
            return m_status;
        }
        for (const QByteArray &envelope : *certificates) {
            const auto body = EpochIdentity::verifyDocument(envelope, error);
            if (!body || body->value(u"kind"_s).toString() != QString::fromLatin1(kCertificateKind)) {
                m_status = Status();
                m_status.phase = Phase::Conflict;
                if (error && error->isEmpty())
                    *error = u"an epoch certificate envelope is invalid"_s;
                m_status.error = error ? *error : QString();
                return m_status;
            }
            const QByteArray certificate = bytes(body->value(u"certificate"_s));
            const QString device = body->value(u"device"_s).toString();
            const QByteArray key = bytes(body->value(u"publicKey"_s));
            if (!expectedDevice(m_activation.expectedDevices(), device, key)
                || body->value(u"epoch"_s).toInt() != certificateEpoch) {
                m_status = Status();
                m_status.phase = Phase::Conflict;
                m_status.error = u"an epoch certificate envelope belongs to another device or epoch"_s;
                if (error)
                    *error = m_status.error;
                return m_status;
            }
            if (!m_audit.observe(certificateEpoch, certificate,
                                 m_activation.expectedDevices(), error)) {
                QString persistError;
                if (!m_audit.save(*m_options.db, &persistError)) {
                    m_status = Status();
                    m_status.phase = Phase::Conflict;
                    m_status.error = persistError;
                    if (error)
                        *error = persistError;
                    return m_status;
                }
                m_status = Status();
                m_status.phase = Phase::CertificateConflict;
                m_status.error = error ? *error : m_audit.conflictText();
                return m_status;
            }
        }
        if (!m_audit.save(*m_options.db, error)) {
            m_status = Status();
            m_status.phase = Phase::Conflict;
            return m_status;
        }
    }

    const EpochActivation::Status activation = m_activation.status();
    const EpochProgress::Status progress = m_progress.status(localBaseline);
    m_baselineReady = progress.phase == EpochProgress::Phase::Ready;
    updateStatus(progress, activation);
    return m_status;
}

bool EpochProductOrchestrator::publishDocument(const QByteArray &document, QString *error)
{
    EpochRepository repository(m_options.remote, m_options.root);
    return repository.publish(document, nullptr, error);
}

bool EpochProductOrchestrator::publishProposal(QString *error)
{
    if (!enabled()) {
        if (error)
            *error = u"the protected epoch orchestration is disabled"_s;
        return false;
    }
    if (!stateReady(error))
        return false;
    CriticalEpochLease lease(m_options.db, error);
    if (!lease.held()) {
        if (error && error->isEmpty())
            *error = lease.error();
        return false;
    }
    if (!loadActivation(error))
        return false;
    if (!loadCertificateAudit(error))
        return false;
    if (m_audit.hasConflict()) {
        if (error)
            *error = m_audit.conflictText();
        return false;
    }
    if (!baselineIsCurrent(m_localBaseline, error))
        return false;
    if (!loadObservationConflict(m_activation.currentEpoch() + 1, error))
        return false;
    if (m_observationConflict) {
        if (error)
            *error = m_observationConflictText;
        return false;
    }
    if (!expectedDevice(m_activation.expectedDevices(), m_options.identity.deviceId,
                        m_options.identity.publicKey)) {
        if (error)
            *error = u"this device is not part of the expected epoch device set"_s;
        return false;
    }
    for (const QByteArray &document : m_activation.documents()) {
        const auto body = EpochIdentity::verifyDocument(document, nullptr);
        if (body && body->value(u"kind"_s).toString() == u"epoch-proposal"_s
            && body->value(u"device"_s).toString() == m_options.identity.deviceId)
            return publishDocument(document, error);
    }
    if (!m_localBaseline.isValid() || !m_baselineReady) {
        if (error)
            *error = u"the baseline gate is not ready for a proposal"_s;
        return false;
    }

    EpochProposal proposal;
    proposal.epoch = m_activation.currentEpoch() + 1;
    proposal.previousEpoch = m_activation.currentEpoch();
    proposal.devices = m_activation.expectedDevices();
    proposal.baseline = m_localBaseline;
    proposal.requiredCapabilities = EpochIdentity::normalizedCapabilities(m_options.requiredCapabilities);
    proposal.proposer = m_options.identity.deviceId;
    proposal.proposerPublicKey = m_options.identity.publicKey;
    proposal.createdAt = timestamp();
    proposal.nonce = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QByteArray document = proposal.signedDocument(m_options.identity, error);
    if (document.isEmpty())
        return false;
    if (!m_activation.addProposalDocument(document, error))
        return false;
    if (!m_activation.save(*m_options.db, error))
        return false;
    m_status.phase = Phase::CollectingProposals;
    return publishDocument(document, error);
}

EpochProductOrchestrator::ClaimResult EpochProductOrchestrator::publishClaim(
    const EpochBaseline &baseline, const QStringList &capabilities)
{
    ClaimResult result;
    if (!enabled()) {
        result.error = u"the protected epoch orchestration is disabled"_s;
        return result;
    }
    if (!stateReady(&result.error))
        return result;
    if (m_status.phase != Phase::Ready && m_status.phase != Phase::CollectingClaims) {
        result.error = u"the epoch is not collecting claims"_s;
        return result;
    }
    CriticalEpochLease lease(m_options.db, &result.error);
    if (!lease.held()) {
        if (result.error.isEmpty())
            result.error = lease.error();
        return result;
    }
    if (!loadCertificateAudit(&result.error))
        return result;
    if (m_audit.hasConflict()) {
        result.error = m_audit.conflictText();
        return result;
    }
    if (!baselineIsCurrent(baseline, &result.error))
        return result;
    result.claim = m_activation.claimDocumentPersisted(
        *m_options.db, m_options.identity, baseline,
        EpochIdentity::normalizedCapabilities(capabilities), &result.error);
    if (result.claim.isEmpty())
        return result;
    result.persisted = true;
    if (!publishDocument(result.claim, &result.error)) {
        result.ok = false;
        return result;
    }
    result.ok = true;
    result.published = true;
    return result;
}

QByteArray EpochProductOrchestrator::certificateEnvelope(const QByteArray &certificate,
                                                         QString *error) const
{
    const QJsonObject body {
        { u"v"_s, EpochActivation::SnapshotVersion },
        { u"kind"_s, QString::fromLatin1(kCertificateKind) },
        { u"device"_s, m_options.identity.deviceId },
        { u"publicKey"_s, text(m_options.identity.publicKey) },
        { u"epoch"_s, m_activation.currentEpoch() },
        { u"certificate"_s, text(certificate) },
    };
    return m_options.identity.signBody(body, error);
}

bool EpochProductOrchestrator::activateAndPublish(QString *error)
{
    if (!enabled()) {
        if (error)
            *error = u"the protected epoch orchestration is disabled"_s;
        return false;
    }
    if (!stateReady(error))
        return false;
    if (m_audit.hasConflict()) {
        if (error)
            *error = m_audit.conflictText();
        return false;
    }
    CriticalEpochLease lease(m_options.db, error);
    if (!lease.held()) {
        if (error && error->isEmpty())
            *error = lease.error();
        return false;
    }
    if (!loadActivation(error))
        return false;
    if (!loadCertificateAudit(error))
        return false;
    if (m_audit.hasConflict()) {
        if (error)
            *error = m_audit.conflictText();
        return false;
    }
    if (!loadObservationConflict(m_activation.currentEpoch() + 1, error))
        return false;
    if (m_observationConflict) {
        if (error)
            *error = m_observationConflictText;
        return false;
    }
    if (!baselineIsCurrent(m_localBaseline, error))
        return false;
    QByteArray certificate;
    if (m_activation.status().phase == EpochActivation::Phase::Active) {
        certificate = m_activation.certificate();
    } else {
        if (m_status.phase != Phase::Ready) {
            if (error)
                *error = u"the epoch is not ready for activation"_s;
            return false;
        }
        if (!m_activation.activatePersisted(*m_options.db, &certificate, error))
            return false;
    }
    // The locally persisted certificate is the audit anchor even if the
    // remote store already showed another certificate or a publish fails.
    const int activeEpoch = m_activation.currentEpoch();
    if (!m_audit.observe(activeEpoch, certificate, m_activation.expectedDevices(), error)) {
        m_audit.save(*m_options.db, nullptr);
        return false;
    }
    if (!m_audit.save(*m_options.db, error)) {
        if (error && error->isEmpty())
            *error = u"the active certificate could not be anchored in the audit"_s;
        return false;
    }
    const QByteArray envelope = certificateEnvelope(certificate, error);
    if (envelope.isEmpty())
        return false;
    if (!publishDocument(envelope, error))
        return false;
    m_status.phase = Phase::Active;
    return true;
}

bool EpochProductOrchestrator::importLegacyChanges(const QString &quarantinePath,
                                                   int sourceEpoch,
                                                   const QList<Change> &changes,
                                                   QString *error)
{
    if (!enabled()) {
        if (error)
            *error = u"the protected epoch orchestration is disabled"_s;
        return false;
    }
    if (!stateReady(error))
        return false;
    CriticalEpochLease lease(m_options.db, error);
    if (!lease.held()) {
        if (error && error->isEmpty())
            *error = lease.error();
        return false;
    }
    const auto loaded = EpochQuarantine::load(quarantinePath, error);
    if (!loaded)
        return false;
    EpochQuarantine quarantine = *loaded;
    return quarantine.appendAndSave(quarantinePath, sourceEpoch, changes, error);
}

} // namespace Qupil
