// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "SyncCoordinator.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QUuid>

#include "Database.h"

using namespace Qt::StringLiterals;

namespace Qupil {

const QString SyncCoordinator::StateKey = u"sync/coordinator_state"_s;
const QString SyncCoordinator::SessionKey = u"sync/coordinator_session"_s;
const QString SyncCoordinator::SinceKey = u"sync/coordinator_since"_s;

SyncCoordinator::SyncCoordinator()
    : m_sessionId(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

SyncCoordinator::~SyncCoordinator() = default;

SyncCoordinator &SyncCoordinator::instance()
{
    static SyncCoordinator coordinator;
    return coordinator;
}

void SyncCoordinator::persist(Database *db, State state, const QString &error) const
{
    if (!db || !db->isOpen())
        return;
    db->setMeta(StateKey, stateName(state));
    db->setMeta(SessionKey, m_sessionId);
    db->setMeta(SinceKey, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!error.isEmpty())
        db->setMeta(u"sync/coordinator_error"_s, error);
    else
        db->setMeta(u"sync/coordinator_error"_s, QString());
}

SyncCoordinator::BeginResult SyncCoordinator::tryBegin(Activity activity, Lease *lease, QString *error,
                                                       Database *db, int waitMs)
{
    if (lease)
        *lease = {};
    QMutexLocker locker(&m_mutex);
    if (m_state == State::Conflict) {
        if (error)
            *error = m_error.isEmpty() ? u"the sync coordinator is in a conflict state"_s : m_error;
        return BeginResult::Conflict;
    }
    if (m_exclusiveRequested || m_state == State::Migrating || m_state == State::EpochSwitch) {
        if (error)
            *error = u"a maintenance or epoch operation owns the sync coordinator"_s;
        return BeginResult::Blocked;
    }
    if (!m_leases.isEmpty()) {
        if (waitMs <= 0) {
            if (error)
                *error = u"another sync is already running"_s;
            return BeginResult::Busy;
        }
        QElapsedTimer timer;
        timer.start();
        while (!m_leases.isEmpty() && !m_exclusiveRequested && m_state != State::Conflict) {
            const int remaining = waitMs - int(timer.elapsed());
            if (remaining <= 0)
                break;
            m_idle.wait(&m_mutex, remaining);
        }
        if (m_state == State::Conflict)
            return BeginResult::Conflict;
        if (m_exclusiveRequested || m_state == State::Migrating || m_state == State::EpochSwitch)
            return BeginResult::Blocked;
        if (!m_leases.isEmpty()) {
            if (error)
                *error = u"another sync is still running"_s;
            return BeginResult::Busy;
        }
    }

    Lease next;
    next.id = m_nextLease++;
    next.activity = activity;
    next.critical = false;
    m_leases.insert(next.id);
    m_state = activity == Activity::Nextcloud ? State::SyncingNextcloud : State::SyncingWifi;
    m_error.clear();
    persist(db, m_state, QString());
    if (lease)
        *lease = next;
    return BeginResult::Started;
}

void SyncCoordinator::end(const Lease &lease, Database *db)
{
    QMutexLocker locker(&m_mutex);
    if (!lease.valid() || !m_leases.remove(lease.id))
        return;
    if (m_leases.isEmpty()) {
        m_state = State::Idle;
        persist(db, m_state, QString());
        m_idle.wakeAll();
    }
}

SyncCoordinator::BeginResult SyncCoordinator::beginCritical(State criticalState, Lease *lease, int waitMs,
                                                            QString *error, Database *db)
{
    if (lease)
        *lease = {};
    if (criticalState != State::Migrating && criticalState != State::EpochSwitch) {
        if (error)
            *error = u"the requested state is not a critical sync state"_s;
        return BeginResult::Invalid;
    }
    QMutexLocker locker(&m_mutex);
    if (m_state == State::Conflict) {
        if (error)
            *error = m_error.isEmpty() ? u"the sync coordinator is in a conflict state"_s : m_error;
        return BeginResult::Conflict;
    }
    if (m_state == State::Migrating || m_state == State::EpochSwitch) {
        if (error)
            *error = u"another critical operation is already running"_s;
        return BeginResult::Blocked;
    }

    m_exclusiveRequested = true;
    QElapsedTimer timer;
    timer.start();
    while (!m_leases.isEmpty()) {
        const int remaining = waitMs - int(timer.elapsed());
        if (remaining <= 0) {
            m_exclusiveRequested = false;
            if (error)
                *error = u"a running sync did not finish in time"_s;
            return BeginResult::Busy;
        }
        m_idle.wait(&m_mutex, remaining);
    }
    m_exclusiveRequested = false;
    m_state = criticalState;
    m_error.clear();
    Lease next;
    next.id = m_nextLease++;
    next.critical = true;
    next.activity = Activity::Nextcloud;
    persist(db, m_state, QString());
    if (lease)
        *lease = next;
    return BeginResult::Started;
}

void SyncCoordinator::endCritical(const Lease &lease, Database *db)
{
    QMutexLocker locker(&m_mutex);
    if (!lease.valid() || !lease.critical || m_state == State::Idle)
        return;
    m_state = State::Idle;
    persist(db, m_state, QString());
    m_idle.wakeAll();
}

SyncCoordinator::Status SyncCoordinator::status() const
{
    QMutexLocker locker(&m_mutex);
    Status status;
    status.state = m_state;
    status.active = int(m_leases.size()) + (m_state == State::Migrating || m_state == State::EpochSwitch ? 1 : 0);
    status.exclusiveRequested = m_exclusiveRequested;
    status.error = m_error;
    return status;
}

bool SyncCoordinator::recover(Database *db, QString *error)
{
    QMutexLocker locker(&m_mutex);
    if (!m_leases.isEmpty() || m_state == State::Migrating || m_state == State::EpochSwitch) {
        if (error)
            *error = u"the sync coordinator is still in use"_s;
        return false;
    }
    const QString stored = db ? db->meta(StateKey) : QString();
    if (stored.isEmpty()) {
        m_state = State::Idle;
        return true;
    }
    const auto state = stateFromName(stored);
    if (!state) {
        m_state = State::Conflict;
        m_error = u"the persisted sync coordinator state is unknown"_s;
        persist(db, m_state, m_error);
        if (error)
            *error = m_error;
        return false;
    }
    switch (*state) {
    case State::Idle:
        m_state = State::Idle;
        m_error.clear();
        return true;
    case State::SyncingNextcloud:
    case State::SyncingWifi:
        // A process cannot survive with an active worker. A stale lease is
        // cleared; no local data was changed by starting the sync alone.
        m_state = State::Idle;
        m_error.clear();
        persist(db, m_state, QString());
        return true;
    case State::Migrating:
    case State::EpochSwitch:
        m_state = State::Conflict;
        m_error = u"a critical sync operation was interrupted"_s;
        persist(db, m_state, m_error);
        if (error)
            *error = m_error;
        return false;
    case State::Conflict:
        m_state = State::Conflict;
        m_error = db && !db->meta(u"sync/coordinator_error"_s).isEmpty()
                      ? db->meta(u"sync/coordinator_error"_s)
                      : u"the sync coordinator is in a conflict state"_s;
        if (error)
            *error = m_error;
        return false;
    }
    return false;
}

bool SyncCoordinator::clearConflict(Database *db, QString *error)
{
    QMutexLocker locker(&m_mutex);
    if (!m_leases.isEmpty() || m_state == State::Migrating || m_state == State::EpochSwitch) {
        if (error)
            *error = u"the sync coordinator is still in use"_s;
        return false;
    }
    m_state = State::Idle;
    m_error.clear();
    persist(db, m_state, QString());
    if (error)
        error->clear();
    return true;
}

QString SyncCoordinator::stateName(State state)
{
    switch (state) {
    case State::Idle: return u"idle"_s;
    case State::SyncingNextcloud: return u"syncing_nextcloud"_s;
    case State::SyncingWifi: return u"syncing_wifi"_s;
    case State::Migrating: return u"migrating"_s;
    case State::EpochSwitch: return u"epoch_switch"_s;
    case State::Conflict: return u"conflict"_s;
    }
    return u"unknown"_s;
}

std::optional<SyncCoordinator::State> SyncCoordinator::stateFromName(const QString &name)
{
    if (name == u"idle"_s)
        return State::Idle;
    if (name == u"syncing_nextcloud"_s)
        return State::SyncingNextcloud;
    if (name == u"syncing_wifi"_s)
        return State::SyncingWifi;
    if (name == u"migrating"_s)
        return State::Migrating;
    if (name == u"epoch_switch"_s)
        return State::EpochSwitch;
    if (name == u"conflict"_s)
        return State::Conflict;
    return std::nullopt;
}

} // namespace Qupil
