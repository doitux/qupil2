// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include "Cutover.h"

#include <QByteArray>
#include <QString>

namespace Qupil {

/*!
    Strict JSON codec for one cutover manifest.

    The codec is shared by local persistence and the conditional remote
    coordination so both use exactly the same field names, limits and policy
    validation. It does not read or write files and does not authenticate the
    manifest.
*/
class CutoverManifestCodec
{
public:
    enum class Status
    {
        Loaded,     //!< complete manifest, parsed and validated
        Malformed,  //!< invalid JSON, missing/extra/wrong fields, duplicate keys, unsupported version
        Invalid,    //!< structurally readable manifest rejected by Cutover::validate/policy
    };

    struct DecodeResult
    {
        Status status = Status::Malformed;
        Cutover::Manifest manifest;
        QString error;

        bool loaded() const { return status == Status::Loaded; }
    };

    //! Maximum serialized manifest size in bytes.
    static constexpr qint64 MaxBytes = 1024 * 1024;

    /*!
        Serializes a manifest. The caller must validate it with the current
        policy before calling this function.
    */
    static QByteArray encode(const Cutover::Manifest &manifest);

    //! Parses and validates a manifest with the caller's current policy.
    static DecodeResult decode(const QByteArray &data, const CutoverPolicy &policy);
};

} // namespace Qupil
