// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include "Cutover.h"

#include <QByteArray>
#include <QString>

#include <functional>

namespace Qupil {

/*!
    Local persistence for one cutover manifest.

    The store serializes a manifest into a versioned JSON object, reads it back
    strictly, validates it with the caller's current CutoverPolicy and writes
    through an atomic local file replacement (QSaveFile by default). It is not a
    server-side lock, does not authenticate the file and does not coordinate
    multiple processes or devices.

    The optional writer is a narrow test seam for simulating a failed local
    write. Production callers should omit it and use the QSaveFile default.
*/
class CutoverManifestStore
{
public:
    enum class LoadStatus
    {
        Missing,    //!< no file at the path: not an approved cutover
        Loaded,     //!< complete manifest, parsed and validated
        Malformed,  //!< invalid JSON, missing/extra/wrong fields, duplicate keys, unsupported version
        Invalid,    //!< structurally readable manifest rejected by Cutover::validate/policy
        ReadError,  //!< the path exists but cannot be read as a regular file
    };

    struct LoadResult
    {
        LoadStatus status = LoadStatus::Missing;
        Cutover::Manifest manifest;
        QString error;

        bool loaded() const { return status == LoadStatus::Loaded; }
    };

    using AtomicWriter = std::function<bool(const QString &path, const QByteArray &data, QString *error)>;

    explicit CutoverManifestStore(QString filePath, AtomicWriter writer = {});

    const QString &filePath() const { return m_filePath; }

    //! Reads and validates the manifest. Missing and corrupt states are kept distinct.
    LoadResult load(const CutoverPolicy &policy) const;

    /*!
        Stores a manifest without weakening the in-memory state machine.

        A missing path may only receive a valid Prepared manifest. A stored
        Prepared may only stay Prepared or become Committed for the same spec.
        A stored Committed stays Committed; it cannot be reset or replaced by
        another generation. Invalid, malformed or unreadable existing files are
        never overwritten. A failed atomic write leaves the previous file intact.
    */
    bool save(const Cutover::Manifest &manifest, const CutoverPolicy &policy, QString *error = nullptr);

private:
    QString m_filePath;
    AtomicWriter m_writer;
};

} // namespace Qupil
