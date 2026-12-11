// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QMutex>
#include <QSet>
#include <QString>
#include <QWaitCondition>

#include <optional>

namespace Qupil {

class Database;

/*!
    One process-wide gate for every operation that reads or writes synchronised
    local data: Nextcloud sync, Wi-Fi sync, migration and epoch switch.

    Normal syncs are serialised: only one holds a lease at a time. A critical
    operation first stops new syncs, waits for running ones and only then runs.
    This prevents a maintenance or epoch switch from overlapping a sync that
    still writes the database.

    The state is mirrored into additive database meta keys. On the next start,
    recover() clears an interrupted normal sync; an interrupted migration or
    epoch switch becomes Conflict (fail closed) instead of being resumed
    blindly.
*/
class SyncCoordinator
{
public:
    enum class State {
        Idle,
        SyncingNextcloud,
        SyncingWifi,
        Migrating,
        EpochSwitch,
        Conflict,
    };

    enum class Activity {
        Nextcloud,
        Wifi,
    };

    enum class BeginResult {
        Started,
        Busy,       //!< another normal sync is running
        Blocked,    //!< a critical operation is requested or running
        Conflict,   //!< the persisted state needs an explicit decision
        Invalid,
        PersistenceFailed, //!< the protection state could not be stored durably
    };

    struct Lease
    {
        quint64 id = 0;
        quint64 owner = 0;   //!< coordinator instance that created the lease
        Activity activity = Activity::Nextcloud;
        bool critical = false;
        bool valid() const { return id != 0 && owner != 0; }
    };

    struct Status
    {
        State state = State::Idle;
        int active = 0;
        bool exclusiveRequested = false;
        QString error;
    };

    static const QString StateKey;       //!< "sync/coordinator_state"
    static const QString SessionKey;     //!< "sync/coordinator_session"
    static const QString SinceKey;       //!< "sync/coordinator_since"

    SyncCoordinator();
    ~SyncCoordinator();

    static SyncCoordinator &instance();

    /*!
        Starts a normal sync. With \a waitMs > 0 it waits for another normal
        sync to finish; otherwise it returns Busy immediately. New syncs are
        refused as soon as a critical operation is requested.
    */
    BeginResult tryBegin(Activity activity, Lease *lease, QString *error = nullptr, Database *db = nullptr,
                         int waitMs = 0);
    //! Releases the lease only for its actual owner; false otherwise.
    bool end(const Lease &lease, Database *db = nullptr);

    /*!
        Requests exclusive access for a critical operation. New syncs are
        blocked immediately. Existing normal syncs are waited for up to
        \a waitMs. On timeout the request is withdrawn and Busy is returned.
    */
    BeginResult beginCritical(State criticalState, Lease *lease, int waitMs = 30000,
                              QString *error = nullptr, Database *db = nullptr);
    //! Releases only the one active critical lease of this coordinator instance.
    bool endCritical(const Lease &lease, Database *db = nullptr);

    //! True only while \a lease is this process's current critical lease.
    bool holdsCriticalLease(const Lease &lease, State expected) const;

    /*!
        Clears a persisted Migrating state that belongs to an interrupted
        migration with exactly \a expectedSession. It also ends this process's
        own matching critical lease, but never a different operation.
    */
    bool clearInterruptedMigration(Database *db, const QString &expectedSession,
                                   QString *error = nullptr);

    Status status() const;

    /*!
        Reads the persisted state after a start. An interrupted normal sync is
        cleared; an interrupted critical operation becomes Conflict.
    */
    bool recover(Database *db, QString *error = nullptr);

    //! Explicit resolution after a conflict, for a later user-guided step.
    bool clearConflict(Database *db, QString *error = nullptr);

    static QString stateName(State state);
    static std::optional<State> stateFromName(const QString &name);

private:
    bool persist(Database *db, State state, const QString &error) const;
    QString noPersistenceError() const;

    mutable QMutex m_mutex;
    QWaitCondition m_idle;
    State m_state = State::Idle;
    quint64 m_nextLease = 1;
    QSet<quint64> m_leases;
    quint64 m_criticalLease = 0;
    bool m_exclusiveRequested = false;
    QString m_error;
    QString m_sessionId;
    quint64 m_instanceToken = 0;
};

} // namespace Qupil
