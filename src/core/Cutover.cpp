// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "Cutover.h"

#include <QSet>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

constexpr int kMaxIdentifierLength = 128;

//! Technical id: lowercase ASCII letters/digits, '-'/'_' inside, alphanumeric ends.
bool validIdentifier(const QString &value)
{
    if (value.isEmpty() || value.size() > kMaxIdentifierLength)
        return false;
    for (int i = 0; i < value.size(); ++i) {
        const ushort code = value.at(i).unicode();
        const bool alphanumeric = (code >= 'a' && code <= 'z') || (code >= '0' && code <= '9');
        const bool separator = code == '-' || code == '_';
        if (!alphanumeric && !separator)
            return false;
        if ((i == 0 || i == value.size() - 1) && !alphanumeric)
            return false;
    }
    return true;
}

} // namespace

bool CutoverSpec::operator==(const CutoverSpec &other) const
{
    if (id != other.id || sourceSchema != other.sourceSchema || targetSchema != other.targetSchema
        || sourceFormat != other.sourceFormat || targetFormat != other.targetFormat
        || coordinatorDevice != other.coordinatorDevice
        || allowedDevices.size() != other.allowedDevices.size()) {
        return false;
    }
    QStringList left = allowedDevices;
    QStringList right = other.allowedDevices;
    left.sort();
    right.sort();
    return left == right;
}

bool CutoverPolicy::supports(int sourceSchema, int targetSchema, int sourceFormat, int targetFormat) const
{
    for (const CutoverTransition &transition : supportedTransitions) {
        if (transition.sourceSchema == sourceSchema && transition.targetSchema == targetSchema
            && transition.sourceFormat == sourceFormat && transition.targetFormat == targetFormat) {
            return true;
        }
    }
    return false;
}

bool Cutover::validate(const Manifest &manifest, const CutoverPolicy &policy, QString *error)
{
    if (error)
        error->clear();
    if (manifest.state != State::Prepared && manifest.state != State::Committed) {
        setError(error, u"Unknown cutover state."_s);
        return false;
    }
    const CutoverSpec &spec = manifest.spec;
    if (!validIdentifier(spec.id)) {
        setError(error, u"The cutover id is missing or invalid."_s);
        return false;
    }
    if (spec.sourceSchema < 1 || spec.targetSchema < 1 || spec.sourceFormat < 1 || spec.targetFormat < 1) {
        setError(error, u"The cutover versions must be positive."_s);
        return false;
    }
    if (spec.targetSchema < spec.sourceSchema || spec.targetFormat < spec.sourceFormat) {
        setError(error, u"A cutover must not downgrade its schema or format."_s);
        return false;
    }
    if (spec.targetSchema == spec.sourceSchema && spec.targetFormat == spec.sourceFormat) {
        setError(error, u"The cutover does not change the schema or the sync format."_s);
        return false;
    }
    if (!validIdentifier(spec.coordinatorDevice)) {
        setError(error, u"The coordinating device is missing or invalid."_s);
        return false;
    }
    if (spec.allowedDevices.isEmpty()) {
        setError(error, u"The cutover has no approved devices."_s);
        return false;
    }

    QSet<QString> devices;
    bool coordinatorFound = false;
    for (const QString &device : spec.allowedDevices) {
        if (!validIdentifier(device)) {
            setError(error, u"The cutover contains an invalid device id."_s);
            return false;
        }
        if (devices.contains(device)) {
            setError(error, u"The cutover contains a duplicate device id."_s);
            return false;
        }
        devices.insert(device);
        coordinatorFound = coordinatorFound || device == spec.coordinatorDevice;
    }
    if (!coordinatorFound) {
        setError(error, u"The coordinating device is not approved for this cutover."_s);
        return false;
    }
    if (!policy.supports(spec.sourceSchema, spec.targetSchema, spec.sourceFormat, spec.targetFormat)) {
        setError(error, u"The schema and sync-format combination is not supported."_s);
        return false;
    }
    return true;
}

bool Cutover::prepare(const CutoverSpec &spec, const CutoverPolicy &policy, QString *error)
{
    if (error)
        error->clear();
    if (m_manifest.state == State::Committed) {
        setError(error, u"A cutover is already committed."_s);
        return false;
    }
    if (m_manifest.state == State::Prepared) {
        if (m_manifest.spec == spec)
            return validate(m_manifest, policy, error);
        setError(error, u"Another cutover generation is already prepared."_s);
        return false;
    }

    const Manifest candidate { spec, State::Prepared };
    if (!validate(candidate, policy, error))
        return false;
    m_manifest = candidate;
    return true;
}

bool Cutover::commit(const CutoverPolicy &policy, const QString &expectedId, QString *error)
{
    if (error)
        error->clear();
    if (m_manifest.state == State::Committed) {
        if (expectedId != m_manifest.spec.id) {
            setError(error, u"A different cutover generation is already committed."_s);
            return false;
        }
        // Repeated commit must not confirm a transition that the current
        // policy no longer supports. validate() does not alter the manifest.
        return validate(m_manifest, policy, error);
    }
    if (m_manifest.state != State::Prepared) {
        setError(error, u"There is no prepared cutover to commit."_s);
        return false;
    }
    if (expectedId.isEmpty() || expectedId != m_manifest.spec.id) {
        setError(error, u"The cutover generation does not match."_s);
        return false;
    }
    if (!validate(m_manifest, policy, error))
        return false;
    m_manifest.state = State::Committed;
    return true;
}

bool Cutover::adopt(const Manifest &manifest, const CutoverPolicy &policy, QString *error)
{
    if (error)
        error->clear();
    if (m_manifest.state != State::Unknown) {
        setError(error, u"A cutover is already loaded."_s);
        return false;
    }
    if (!validate(manifest, policy, error))
        return false;
    m_manifest = manifest;
    return true;
}

} // namespace Qupil
