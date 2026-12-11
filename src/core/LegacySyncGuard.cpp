// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "LegacySyncGuard.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>

#include "Database.h"
#include "EpochActivation.h"
#include "Schema.h"
#include "SyncCoordinator.h"

using namespace Qt::StringLiterals;

namespace {

bool sameName(const QString &a, const QString &b)
{
    return a.compare(b, Qt::CaseInsensitive) == 0;
}

QString quoted(const QString &name)
{
    QString escaped = name;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QStringLiteral("\"") + escaped + QStringLiteral("\"");
}

//! Sets \a present when a V9 column exists. False only when the schema cannot be read.
bool hasV9Column(Qupil::Database &db, const QStringList &tables, bool *present, QString *error)
{
    *present = false;
    for (const Qupil::Schema::V9Column &column : Qupil::Schema::v9Columns()) {
        bool tableExists = false;
        for (const QString &table : tables) {
            if (sameName(table, column.table)) {
                tableExists = true;
                break;
            }
        }
        if (!tableExists)
            continue;

        QSqlQuery q(db.connection());
        if (!q.exec(u"PRAGMA table_info(%1)"_s.arg(quoted(column.table)))) {
            *error = q.lastError().text();
            return false;
        }
        while (q.next()) {
            if (sameName(q.value(1).toString(), column.name)) {
                *present = true;
                return true;
            }
        }
    }
    return true;
}

} // namespace

namespace Qupil {

LegacySyncGuard::Result LegacySyncGuard::check(Database &db, const SyncCoordinator::Lease *selfLease)
{
    const auto reject = [](Status status, Reason reason) {
        Result result;
        result.status = status;
        result.reason = reason;
        result.error = u"The legacy V8 sync is disabled for this database: %1."_s.arg(reasonText(reason));
        return result;
    };

    if (!db.isOpen())
        return reject(Status::NotOpen, Reason::DatabaseNotOpen);

    // Read the actual stored state. An in-memory schema version alone is not
    // enough for a guard that must also catch partial or inconsistent states.
    QString storedSchema;
    bool v9Metadata = false;
    {
        QSqlQuery q(db.connection());
        if (!q.exec(u"SELECT key, value FROM meta"_s))
            return reject(Status::Unreadable, Reason::MetaReadFailed);
        while (q.next()) {
            const QString key = q.value(0).toString();
            if (key == u"schema_version")
                storedSchema = q.value(1).toString();
            if (key.startsWith(u"v9_", Qt::CaseInsensitive))
                v9Metadata = true;
        }
    }

    if (storedSchema.isEmpty())
        return reject(Status::Protected, Reason::MissingSchemaVersion);
    for (const QChar c : storedSchema) {
        if (!c.isDigit())
            return reject(Status::Protected, Reason::InvalidSchemaVersion);
    }
    bool ok = false;
    const int storedVersion = storedSchema.toInt(&ok);
    if (!ok || storedVersion <= 0)
        return reject(Status::Protected, Reason::InvalidSchemaVersion);
    if (storedVersion != Schema::Version)
        return reject(Status::Protected, Reason::SchemaNotV8);
    if (db.schemaVersion() != Schema::Version)
        return reject(Status::Protected, Reason::InconsistentSchema);
    if (v9Metadata)
        return reject(Status::Protected, Reason::V9Metadata);

    const QStringList tables = db.connection().tables();
    if (tables.isEmpty())
        return reject(Status::Unreadable, Reason::SchemaReadFailed);
    for (const QString &table : tables) {
        if (sameName(table, u"v8_change_archive"_s))
            return reject(Status::Protected, Reason::V8ArchiveTable);
        if (table.startsWith(u"v9_", Qt::CaseInsensitive))
            return reject(Status::Protected, Reason::V9Table);
    }

    bool v9Column = false;
    QString columnError;
    if (!hasV9Column(db, tables, &v9Column, &columnError)) {
        Result result = reject(Status::Unreadable, Reason::SchemaReadFailed);
        if (!columnError.isEmpty())
            result.error += u" "_s + columnError;
        return result;
    }
    if (v9Column)
        return reject(Status::Protected, Reason::V9Column);

    // The epoch foundation is additive: an unchanged V8 stream may continue
    // while epoch 0 is active and proposals are being collected. A locally
    // active epoch, a contradictory certificate or an unknown epoch number
    // must not be mixed with the legacy transport.
    const QString epochStateVersion = db.meta(EpochActivation::StateVersionKey);
    const QString epochCurrent = db.meta(EpochActivation::CurrentKey);
    const QString epochCertificate = db.meta(EpochActivation::CertificateKey);
    if (!epochStateVersion.isEmpty()
        && epochStateVersion != QString::number(EpochActivation::SnapshotVersion))
        return reject(Status::Protected, Reason::EpochStateInvalid);
    if (epochCurrent.isEmpty()) {
        if (!epochStateVersion.isEmpty() || !epochCertificate.isEmpty())
            return reject(Status::Protected, Reason::EpochStateInvalid);
    } else {
        for (const QChar c : epochCurrent) {
            if (!c.isDigit())
                return reject(Status::Protected, Reason::EpochStateInvalid);
        }
        bool ok = false;
        const int current = epochCurrent.toInt(&ok);
        if (!ok || current < 0)
            return reject(Status::Protected, Reason::EpochStateInvalid);
        if (current > 0)
            return reject(Status::Protected, Reason::EpochActive);
        if (!epochCertificate.isEmpty())
            return reject(Status::Protected, Reason::EpochStateInvalid);
    }

    const QString coordinatorState = db.meta(SyncCoordinator::StateKey);
    if (!coordinatorState.isEmpty()) {
        const auto state = SyncCoordinator::stateFromName(coordinatorState);
        if (!state)
            return reject(Status::Protected, Reason::SyncCoordinatorInvalid);
        if (*state == SyncCoordinator::State::Migrating) {
            // Only the migration that owns the critical lease may pass its own
            // guard. A normal sync never holds such a lease and stays blocked.
            if (!selfLease || !selfLease->critical
                || !SyncCoordinator::instance().holdsCriticalLease(
                    *selfLease, SyncCoordinator::State::Migrating))
                return reject(Status::Protected, Reason::SyncCoordinatorCritical);
        } else if (*state == SyncCoordinator::State::EpochSwitch
                   || *state == SyncCoordinator::State::Conflict) {
            return reject(Status::Protected, Reason::SyncCoordinatorCritical);
        }
    }

    Result result;
    result.status = Status::Allowed;
    result.reason = Reason::None;
    return result;
}

QString LegacySyncGuard::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"allowed"_s;
    case Reason::DatabaseNotOpen: return u"database is not open"_s;
    case Reason::MetaReadFailed: return u"database meta could not be read"_s;
    case Reason::MissingSchemaVersion: return u"schema version is missing"_s;
    case Reason::InvalidSchemaVersion: return u"schema version is invalid"_s;
    case Reason::SchemaNotV8: return u"database schema is not unchanged V8"_s;
    case Reason::InconsistentSchema: return u"stored and opened schema differ"_s;
    case Reason::V9Metadata: return u"V9 migration metadata is present"_s;
    case Reason::V8ArchiveTable: return u"V8 migration archive table is present"_s;
    case Reason::V9Table: return u"V9 table is present"_s;
    case Reason::V9Column: return u"V9 schema column is present"_s;
    case Reason::EpochActive: return u"a newer sync epoch is active"_s;
    case Reason::EpochStateInvalid: return u"the local epoch state is invalid"_s;
    case Reason::SyncCoordinatorCritical: return u"a critical sync operation owns the coordinator"_s;
    case Reason::SyncCoordinatorInvalid: return u"the sync coordinator state is invalid"_s;
    case Reason::SchemaReadFailed: return u"database schema could not be inspected"_s;
    }
    return u"unknown"_s;
}

} // namespace Qupil
