// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QMap>
#include <QMutex>
#include <QQueue>
#include <QSet>
#include <QStringList>
#include <QWaitCondition>

#include <memory>
#include <optional>

#include "FolderSync.h"
#include "WifiSession.h"

//! In-memory RemoteFolder used by the network-free sync tests.
class MemoryFolder : public Qupil::RemoteFolder
{
public:
    QMap<QString, QByteArray> files;
    QSet<QString> folders;
    QSet<QString> hidden;
    bool offline = false;
    bool notFound = false;
    bool failWrites = false;
    bool failReads = false;
    bool corruptNextWrite = false;
    QString err;

    bool makeFolder(const QString &path) override
    {
        if (offline)
            return false;
        folders.insert(path);
        return true;
    }
    std::optional<QStringList> list(const QString &path) override
    {
        if (offline)
            return std::nullopt;
        QStringList names;
        const QString prefix = path + u'/';
        for (const QString &f : folders)
            if (f.startsWith(prefix) && !f.mid(prefix.size()).contains(u'/'))
                names << f.mid(prefix.size()) + u'/';
        for (auto it = files.cbegin(); it != files.cend(); ++it)
            if (it.key().startsWith(prefix) && !it.key().mid(prefix.size()).contains(u'/')
                && !hidden.contains(it.key()))
                names << it.key().mid(prefix.size());
        return names;
    }
    std::optional<QByteArray> read(const QString &path) override
    {
        if (offline || failReads) {
            notFound = false;
            return std::nullopt;
        }
        notFound = !files.contains(path);
        if (notFound)
            return std::nullopt;
        return files.value(path);
    }
    bool write(const QString &path, const QByteArray &data) override
    {
        if (offline || failWrites)
            return false;
        if (corruptNextWrite) {
            corruptNextWrite = false;
            files.insert(path, data + QByteArray("corrupted"));
            return true;
        }
        files.insert(path, data);
        return true;
    }
    bool move(const QString &from, const QString &to) override
    {
        if (offline)
            return false;
        QMap<QString, QByteArray> movedFiles;
        for (auto it = files.cbegin(); it != files.cend(); ++it)
            movedFiles.insert(it.key() == from || it.key().startsWith(from + u'/') ? to + it.key().mid(from.size())
                                                                                    : it.key(),
                              it.value());
        QSet<QString> movedFolders;
        for (const QString &f : std::as_const(folders))
            movedFolders.insert(f == from || f.startsWith(from + u'/') ? to + f.mid(from.size()) : f);
        files = movedFiles;
        folders = movedFolders;
        return true;
    }
    bool remove(const QString &path) override
    {
        if (offline)
            return false;
        files.remove(path);
        return true;
    }
    QString lastError() const override { return err.isEmpty() ? QStringLiteral("offline") : err; }
    bool lastErrorWasNotFound() const override { return notFound; }
};

//! Two connected ends of an in-memory connection (Wi-Fi tests).
struct PipeQueue
{
    QMutex mutex;
    QWaitCondition ready;
    QQueue<QByteArray> frames;
    bool closed = false;
};

class PipeEnd : public Qupil::FrameChannel
{
public:
    PipeEnd(std::shared_ptr<PipeQueue> in, std::shared_ptr<PipeQueue> out)
        : m_in(std::move(in))
        , m_out(std::move(out))
    {
    }
    ~PipeEnd() override
    {
        QMutexLocker lock(&m_out->mutex);
        m_out->closed = true;
        m_out->ready.wakeAll();
    }
    bool send(const QByteArray &frame) override
    {
        QMutexLocker lock(&m_out->mutex);
        if (m_out->closed)
            return false;
        m_out->frames.enqueue(frame);
        m_out->ready.wakeAll();
        return true;
    }
    std::optional<QByteArray> receive() override
    {
        QMutexLocker lock(&m_in->mutex);
        while (m_in->frames.isEmpty() && !m_in->closed) {
            if (!m_in->ready.wait(&m_in->mutex, 10000))
                return std::nullopt;
        }
        if (m_in->frames.isEmpty())
            return std::nullopt;
        return m_in->frames.dequeue();
    }

private:
    std::shared_ptr<PipeQueue> m_in;
    std::shared_ptr<PipeQueue> m_out;
};
