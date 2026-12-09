// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "CutoverManifestStore.h"

#include "CutoverManifestCodec.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <utility>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

bool defaultAtomicWrite(const QString &path, const QByteArray &data, QString *error)
{
    QSaveFile file(path);
    // Never fall back to writing the destination directly: a failed write must
    // not destroy the previous valid manifest.
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, u"Cannot open the cutover manifest for writing: %1"_s.arg(file.errorString()));
        return false;
    }
    if (file.write(data) != data.size()) {
        file.cancelWriting();
        setError(error, u"Cannot write the complete cutover manifest: %1"_s.arg(file.errorString()));
        return false;
    }
    if (!file.commit()) {
        setError(error, u"Cannot commit the cutover manifest: %1"_s.arg(file.errorString()));
        return false;
    }
    return true;
}

} // namespace

CutoverManifestStore::CutoverManifestStore(QString filePath, AtomicWriter writer)
    : m_filePath(std::move(filePath))
    , m_writer(writer ? std::move(writer) : defaultAtomicWrite)
{
}

CutoverManifestStore::LoadResult CutoverManifestStore::load(const CutoverPolicy &policy) const
{
    LoadResult result;
    const QFileInfo info(m_filePath);
    if (info.isSymLink()) {
        result.status = LoadStatus::ReadError;
        result.error = u"The cutover manifest is a symbolic link; symbolic links are not supported."_s;
        return result;
    }
    if (!info.exists()) {
        result.status = LoadStatus::Missing;
        return result;
    }
    if (!info.isFile()) {
        result.status = LoadStatus::ReadError;
        result.error = u"The cutover manifest path is not a regular file."_s;
        return result;
    }

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.status = LoadStatus::ReadError;
        result.error = u"Cannot read the cutover manifest: %1"_s.arg(file.errorString());
        return result;
    }
    if (file.size() > CutoverManifestCodec::MaxBytes) {
        result.status = LoadStatus::Malformed;
        result.error = u"The cutover manifest is unreasonably large."_s;
        return result;
    }
    // Read one byte past the limit so a file that grew after the size query is
    // still detected without allocating its full size.
    const QByteArray data = file.read(CutoverManifestCodec::MaxBytes + 1);
    if (file.error() != QFile::NoError) {
        result.status = LoadStatus::ReadError;
        result.error = u"Cannot read the complete cutover manifest: %1"_s.arg(file.errorString());
        return result;
    }
    if (data.size() > CutoverManifestCodec::MaxBytes) {
        result.status = LoadStatus::Malformed;
        result.error = u"The cutover manifest is unreasonably large."_s;
        return result;
    }

    const CutoverManifestCodec::DecodeResult decoded = CutoverManifestCodec::decode(data, policy);
    switch (decoded.status) {
    case CutoverManifestCodec::Status::Loaded:
        result.status = LoadStatus::Loaded;
        result.manifest = decoded.manifest;
        return result;
    case CutoverManifestCodec::Status::Malformed:
        result.status = LoadStatus::Malformed;
        result.error = decoded.error;
        return result;
    case CutoverManifestCodec::Status::Invalid:
        result.status = LoadStatus::Invalid;
        result.error = decoded.error;
        return result;
    }
    result.status = LoadStatus::ReadError;
    result.error = u"Unexpected cutover manifest decoder state."_s;
    return result;
}

bool CutoverManifestStore::save(const Cutover::Manifest &manifest, const CutoverPolicy &policy,
                                QString *error)
{
    if (error)
        error->clear();
    if (!Cutover::validate(manifest, policy, error))
        return false;

    const QByteArray data = CutoverManifestCodec::encode(manifest);
    if (data.size() > CutoverManifestCodec::MaxBytes) {
        setError(error, u"The serialized cutover manifest is too large."_s);
        return false;
    }

    const LoadResult existing = load(policy);
    if (existing.status == LoadStatus::Missing) {
        if (manifest.state != Cutover::State::Prepared) {
            setError(error, u"A committed cutover cannot be created without a stored prepared manifest."_s);
            return false;
        }
    } else if (existing.status != LoadStatus::Loaded) {
        setError(error, u"The existing cutover manifest is not usable; refusing to overwrite: %1"_s
                            .arg(existing.error));
        return false;
    } else {
        if (existing.manifest.spec != manifest.spec) {
            setError(error, u"Another cutover generation or a different spec is already stored."_s);
            return false;
        }
        if (existing.manifest.state == Cutover::State::Committed
            && manifest.state == Cutover::State::Prepared) {
            setError(error, u"A committed cutover cannot be reset to prepared."_s);
            return false;
        }
        if (existing.manifest.state == manifest.state)
            return true;
        if (existing.manifest.state != Cutover::State::Prepared
            || manifest.state != Cutover::State::Committed) {
            setError(error, u"Unsupported local cutover state transition."_s);
            return false;
        }
    }

    if (!m_writer) {
        setError(error, u"No local manifest writer is configured."_s);
        return false;
    }
    return m_writer(m_filePath, data, error);
}

} // namespace Qupil
