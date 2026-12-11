// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "StudentArchiveConsistency.h"

#include "Crypto.h"

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

QString pairId(int revision, const QString &contentHash, const QString &internalHash)
{
    const QByteArray canonical = QByteArrayLiteral("qupil-student-archive-pair-v1")
                                 + QByteArray::number(revision) + '|' + contentHash.toUtf8() + '|'
                                 + internalHash.toUtf8();
    return QString::fromLatin1(Crypto::hash(canonical, 32).toHex());
}

StudentArchiveConsistency::Result fail(const QString &error)
{
    return { StudentArchiveConsistency::Status::Inconsistent, error };
}

} // namespace

StudentArchiveConsistency::Pair StudentArchiveConsistency::make(int revision, const QString &packedContent,
                                                                const QString &packedInternal)
{
    Pair pair;
    pair.revision = revision;
    pair.contentHash = contentHash(packedContent);
    pair.internalHash = contentHash(packedInternal);
    pair.pairId = pairId(revision, pair.contentHash, pair.internalHash);
    return pair;
}

QString StudentArchiveConsistency::contentHash(const QString &packedText)
{
    return QString::fromLatin1(Crypto::hash(packedText.toUtf8(), 32).toHex());
}

StudentArchiveConsistency::Result StudentArchiveConsistency::check(const QVariantMap &row)
{
    const QVariant formatValue = row.value(u"format_version"_s);
    if (!formatValue.isValid() || formatValue.isNull())
        return { Status::Legacy, {} };
    const QString formatText = formatValue.toString();
    bool formatOk = false;
    const qlonglong format = formatText.toLongLong(&formatOk);
    if (!formatOk || QString::number(format) != formatText)
        return { Status::Unsupported, u"unsupported student archive format %1"_s.arg(formatText) };
    if (format == 0)
        return { Status::Legacy, {} };
    if (format != 2)
        return { Status::Unsupported, u"unsupported student archive format %1"_s.arg(format) };

    const QString content = row.value(u"content"_s).toString();
    const QString internal = row.value(u"internal_content"_s).toString();
    if (content.isEmpty() || internal.isEmpty())
        return fail(u"one of the two student archive versions is missing"_s);

    const int revision = row.value(u"archive_revision"_s).toInt(0);
    if (revision < 1)
        return fail(u"the student archive revision is missing"_s);

    const QString storedContentHash = row.value(u"archive_content_hash"_s).toString();
    const QString storedInternalHash = row.value(u"archive_internal_hash"_s).toString();
    if (storedContentHash.isEmpty() || storedInternalHash.isEmpty())
        return fail(u"the student archive content hashes are missing"_s);

    const QString actualContentHash = contentHash(content);
    const QString actualInternalHash = contentHash(internal);
    if (storedContentHash != actualContentHash || storedInternalHash != actualInternalHash)
        return fail(u"a student archive version does not match its recorded hash"_s);

    const QString expectedPair = pairId(revision, actualContentHash, actualInternalHash);
    if (row.value(u"archive_pair_id"_s).toString() != expectedPair)
        return fail(u"the student archive versions do not belong to the same revision"_s);

    return { Status::Complete, {} };
}

QString StudentArchiveConsistency::statusText(Status status)
{
    switch (status) {
    case Status::Legacy: return u"legacy single archive"_s;
    case Status::Complete: return u"complete pair"_s;
    case Status::Inconsistent: return u"inconsistent archive pair"_s;
    case Status::Unsupported: return u"unsupported archive format"_s;
    }
    return u"unknown"_s;
}

} // namespace Qupil
