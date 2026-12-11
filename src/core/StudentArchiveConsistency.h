// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>
#include <QVariantMap>

namespace Qupil {

/*!
    Proves that the standard and internal student archive belong to the same
    logical archive state.

    Format 2 stores both packed HTML versions. The pair carries a revision, a
    hash of each packed version and a pair id derived from revision and both
    hashes. A reader can therefore reject a standard version and an internal
    version that arrived from different archive actions.

    Legacy archives (format 0) have no pair and remain readable on the old
    path. Any other format is unsupported and is not presented as complete.
*/
class StudentArchiveConsistency
{
public:
    enum class Status {
        Legacy,        //!< old single archive, no pair fields required
        Complete,      //!< both versions and their pair metadata match
        Inconsistent,  //!< missing, damaged or mixed versions
        Unsupported,   //!< a format this build does not understand
    };

    struct Result
    {
        Status status = Status::Inconsistent;
        QString error;
        bool complete() const { return status == Status::Complete; }
    };

    struct Pair
    {
        int revision = 0;
        QString pairId;
        QString contentHash;
        QString internalHash;
    };

    //! Deterministic metadata for a new pair; \a packedContent is what is stored.
    static Pair make(int revision, const QString &packedContent, const QString &packedInternal);

    //! Checks one student_archive row read from Store/DataService.
    static Result check(const QVariantMap &row);

    //! BLAKE2b-256 of the stored packed text, as lowercase hex.
    static QString contentHash(const QString &packedText);

    static QString statusText(Status status);
};

} // namespace Qupil
