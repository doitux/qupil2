// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include <optional>

#include "Store.h"

namespace Qupil {

/*!
    Path layout for streams inside the existing Nextcloud folder.

    Epoch 0 is the unchanged V8 stream (`changes/`, `devices/`). A later epoch
    lives below `epochs/<n>/` and shares the same `key.json`; old clients never
    list that folder and keep writing epoch 0. FolderSync receives the prefix
    through setStreamPrefix().
*/
struct EpochStreamLayout
{
    QString root = QStringLiteral("Qupil");

    QString prefixForEpoch(int epoch) const;
};

enum class EpochStreamDecision {
    ApplyActive,        //!< the change belongs to the locally active stream
    QuarantineLegacy,   //!< a late change of an older stream: keep, do not apply
    RejectFuture,       //!< a stream this device has not activated yet
};

//! The one rule that keeps old and new change streams apart.
class EpochStreamRouter
{
public:
    explicit EpochStreamRouter(int activeEpoch = 0);

    int activeEpoch() const { return m_activeEpoch; }
    EpochStreamDecision classify(int sourceEpoch) const;

    static QString decisionText(EpochStreamDecision decision);

private:
    int m_activeEpoch = 0;
};

/*!
    Append-only local quarantine for changes from an older stream.

    The quarantine stores the original change payloads, so a later import
    (M3) can inspect and merge them with visible conflicts. It never applies
    them to the active Store. Saving uses QSaveFile, so an interrupted write
    leaves the previous file intact.
*/
class EpochQuarantine
{
public:
    struct Batch
    {
        int sourceEpoch = 0;
        QString receivedAt;
        QList<Change> changes;
    };

    //! A rejected duplicate sequence number, kept with both payloads for M3.
    struct Conflict
    {
        int sourceEpoch = 0;
        QString receivedAt;
        Change existing;
        Change incoming;
        QString reason;
    };

    static constexpr int FormatVersion = 2;

    //! Adds changes; duplicate (origin, seq) pairs are ignored. A different
    //! payload for the same pair is a conflict and is not stored as a change.
    bool append(int sourceEpoch, const QList<Change> &changes, QString *error = nullptr);

    /*!
        Adds changes and persists the quarantine (including a detected conflict)
        before returning. If saving fails, the caller gets false and the
        conflict is not claimed to be durable.
    */
    bool appendAndSave(const QString &path, int sourceEpoch, const QList<Change> &changes,
                       QString *error = nullptr);
    QList<Batch> batches() const { return m_batches; }
    QList<Conflict> conflicts() const { return m_conflicts; }
    int storedChanges() const;
    bool hasConflict() const { return !m_conflicts.isEmpty(); }
    QString conflictText() const { return m_conflictText; }

    QByteArray encode() const;
    static std::optional<EpochQuarantine> decode(const QByteArray &data, QString *error = nullptr);

    bool save(const QString &path, QString *error = nullptr) const;
    static std::optional<EpochQuarantine> load(const QString &path, QString *error = nullptr);

private:
    QList<Batch> m_batches;
    QList<Conflict> m_conflicts;
    QString m_conflictText;
};

} // namespace Qupil
