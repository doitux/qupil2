// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace Qupil {

//! One explicitly supported schema/format transition of a cutover policy
struct CutoverTransition
{
    int sourceSchema = 0;
    int targetSchema = 0;
    int sourceFormat = 0;
    int targetFormat = 0;
};

//! Compatibility policy; no schema or format version is assumed by the component
struct CutoverPolicy
{
    QList<CutoverTransition> supportedTransitions;

    bool supports(int sourceSchema, int targetSchema, int sourceFormat, int targetFormat) const;
};

//! Everything that describes one cutover generation
struct CutoverSpec
{
    QString id;                    //!< unique, path-safe cutover generation
    int sourceSchema = 0;
    int targetSchema = 0;
    int sourceFormat = 0;
    int targetFormat = 0;
    QString coordinatorDevice;     //!< technical device id, not a display name
    QStringList allowedDevices;    //!< technical device ids, not display names

    //! Semantic equality; allowed devices are treated as a set.
    bool operator==(const CutoverSpec &other) const;
    bool operator!=(const CutoverSpec &other) const { return !(*this == other); }
};

/*!
    In-memory cutover manifest and state machine.

    It validates the manifest structure, the configured compatibility policy and
    the transitions Unknown → Prepared → Committed. It proves neither authenticity
    nor atomic storage, permissions or a cross-process/server-side lock. Global
    uniqueness of the id across persisted manifests is also a storage-layer
    requirement, not enforced here. Those are separate integration requirements.
*/
class Cutover
{
public:
    enum class State
    {
        Unknown,
        Prepared,
        Committed,
    };

    struct Manifest
    {
        CutoverSpec spec;
        State state = State::Unknown;
    };

    Cutover() = default;

    State state() const { return m_manifest.state; }
    const Manifest &manifest() const { return m_manifest; }

    //! Creates a prepared generation. Repeated identical preparation is a no-op;
    //! a different generation or a committed generation is rejected.
    bool prepare(const CutoverSpec &spec, const CutoverPolicy &policy, QString *error = nullptr);
    //! Moves a prepared generation to committed. Repeating the same commit is a no-op;
    //! a different generation is rejected.
    bool commit(const CutoverPolicy &policy, const QString &expectedId, QString *error = nullptr);
    //! Loads an already persisted manifest (prepared or committed) without resetting it.
    bool adopt(const Manifest &manifest, const CutoverPolicy &policy, QString *error = nullptr);

    //! Strict validation; Unknown states and incomplete/contradictory manifests fail.
    static bool validate(const Manifest &manifest, const CutoverPolicy &policy, QString *error = nullptr);

private:
    Manifest m_manifest;
};

} // namespace Qupil
