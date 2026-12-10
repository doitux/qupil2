// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9HistoryContextProvider.h"

#include "Database.h"

#include <QStringList>

using namespace Qt::StringLiterals;

namespace Qupil {

const QString V9HistoryContextProvider::FormatVersionKey = u"v9_format_version"_s;
const QString V9HistoryContextProvider::SchemaVersionKey = u"v9_schema_version"_s;
const QString V9HistoryContextProvider::GroupIdKey = u"v9_group_id"_s;
const QString V9HistoryContextProvider::HistoryIdKey = u"v9_history_id"_s;
const QString V9HistoryContextProvider::BaselineIdKey = u"v9_baseline_id"_s;
const QString V9HistoryContextProvider::StateKey = u"v9_state"_s;
const QString V9HistoryContextProvider::ActiveOriginsKey = u"v9_active_origins"_s;
const QString V9HistoryContextProvider::ClosedV8OriginsKey = u"v9_closed_v8_origins"_s;

namespace {

const QString kMissing = u"__qupil_v9_context_missing__"_s;

bool parseCanonicalInt(const QString &value, int expected)
{
    bool ok = false;
    const int parsed = value.toInt(&ok);
    return ok && value == QString::number(parsed) && parsed == expected;
}

bool parseOrigins(const QString &value, QSet<QString> &out, QString *error,
                  V9HistoryContextProvider::Reason *reason, const QString &key)
{
    const QStringList entries = value.split(u'\n');
    for (const QString &entry : entries) {
        if (entry.isEmpty() || entry.trimmed() != entry) {
            *error = u"%1 contains an empty or whitespace-padded origin."_s.arg(key);
            *reason = V9HistoryContextProvider::Reason::InvalidOrigin;
            return false;
        }
        if (out.contains(entry)) {
            *error = u"%1 contains the origin %2 more than once."_s.arg(key, entry);
            *reason = V9HistoryContextProvider::Reason::DuplicateOrigin;
            return false;
        }
        out.insert(entry);
    }
    return true;
}

} // namespace

V9HistoryContextProvider::Result V9HistoryContextProvider::read(Database &db)
{
    Result result;
    const auto reject = [&result](Reason reason, const QString &error) {
        result.loaded = false;
        result.reason = reason;
        result.error = error;
        return result;
    };

    if (db.schemaVersion() != V9HistoryGate::SchemaVersion) {
        return reject(Reason::DatabaseNotV9,
                      u"The database has schema %1, not V9 schema %2."_s
                          .arg(db.schemaVersion())
                          .arg(V9HistoryGate::SchemaVersion));
    }
    if (db.meta(u"schema_version"_s, kMissing) != QString::number(V9HistoryGate::SchemaVersion)) {
        return reject(Reason::InconsistentSchema,
                      u"The stored schema_version does not match the opened V9 schema."_s);
    }

    const QString formatValue = db.meta(FormatVersionKey, kMissing);
    if (formatValue == kMissing || formatValue.isEmpty())
        return reject(Reason::MissingFormatVersion, u"The V9 format version is missing."_s);
    if (!parseCanonicalInt(formatValue, V9HistoryGate::FormatVersion)) {
        return reject(Reason::WrongFormatVersion,
                      u"The V9 format version %1 is not %2."_s
                          .arg(formatValue)
                          .arg(V9HistoryGate::FormatVersion));
    }

    const QString schemaValue = db.meta(SchemaVersionKey, kMissing);
    if (schemaValue == kMissing || schemaValue.isEmpty())
        return reject(Reason::MissingSchemaVersion, u"The V9 schema version is missing."_s);
    if (!parseCanonicalInt(schemaValue, V9HistoryGate::SchemaVersion)) {
        return reject(Reason::WrongSchemaVersion,
                      u"The V9 schema version %1 is not %2."_s
                          .arg(schemaValue)
                          .arg(V9HistoryGate::SchemaVersion));
    }

    const QString groupId = db.meta(GroupIdKey, kMissing);
    if (groupId == kMissing || groupId.isEmpty())
        return reject(Reason::MissingGroupId, u"The V9 context has no group id."_s);
    if (groupId.trimmed() != groupId)
        return reject(Reason::InvalidIdentifier, u"The V9 group id is whitespace-padded."_s);

    const QString historyId = db.meta(HistoryIdKey, kMissing);
    if (historyId == kMissing || historyId.isEmpty())
        return reject(Reason::MissingHistoryId, u"The V9 context has no history id."_s);
    if (historyId.trimmed() != historyId)
        return reject(Reason::InvalidIdentifier, u"The V9 history id is whitespace-padded."_s);

    const QString baselineId = db.meta(BaselineIdKey, kMissing);
    if (baselineId == kMissing || baselineId.isEmpty())
        return reject(Reason::MissingBaselineId, u"The V9 context has no baseline id."_s);
    if (baselineId.trimmed() != baselineId)
        return reject(Reason::InvalidIdentifier, u"The V9 baseline id is whitespace-padded."_s);

    const QString stateValue = db.meta(StateKey, kMissing);
    V9HistoryGate::State state = V9HistoryGate::State::Unknown;
    if (stateValue == u"v8_active"_s)
        state = V9HistoryGate::State::V8Active;
    else if (stateValue == u"migrating"_s)
        state = V9HistoryGate::State::Migrating;
    else if (stateValue == u"v9_active"_s)
        state = V9HistoryGate::State::V9Active;
    else if (stateValue == u"conflict"_s)
        state = V9HistoryGate::State::Conflict;
    else
        return reject(Reason::UnknownState, u"The V9 activation state %1 is unknown."_s.arg(stateValue));

    const QString activeValue = db.meta(ActiveOriginsKey, kMissing);
    if (activeValue == kMissing || activeValue.isEmpty())
        return reject(Reason::MissingActiveOrigins, u"The V9 active origin list is missing or empty."_s);
    QSet<QString> activeOrigins;
    {
        QString parseError;
        Reason parseReason = Reason::None;
        if (!parseOrigins(activeValue, activeOrigins, &parseError, &parseReason, ActiveOriginsKey))
            return reject(parseReason, parseError);
    }
    if (activeOrigins.isEmpty())
        return reject(Reason::MissingActiveOrigins, u"The V9 active origin list is empty."_s);

    const QString closedValue = db.meta(ClosedV8OriginsKey, kMissing);
    if (closedValue == kMissing)
        return reject(Reason::MissingClosedOrigins, u"The closed V8 origin list is missing."_s);
    QSet<QString> closedOrigins;
    if (!closedValue.isEmpty()) {
        QString parseError;
        Reason parseReason = Reason::None;
        if (!parseOrigins(closedValue, closedOrigins, &parseError, &parseReason, ClosedV8OriginsKey))
            return reject(parseReason, parseError);
    }

    for (const QString &origin : activeOrigins) {
        if (closedOrigins.contains(origin)) {
            return reject(Reason::OriginBothActiveAndClosed,
                          u"The origin %1 is listed as active and closed."_s.arg(origin));
        }
    }

    const QString localDevice = db.deviceId();
    if (localDevice.isEmpty() || !activeOrigins.contains(localDevice)) {
        return reject(Reason::LocalDeviceNotActive,
                      u"The local device id is not in the active V9 origin list."_s);
    }

    result.context.formatVersion = V9HistoryGate::FormatVersion;
    result.context.schemaVersion = V9HistoryGate::SchemaVersion;
    result.context.groupId = groupId;
    result.context.historyId = historyId;
    result.context.baselineId = baselineId;
    result.context.state = state;
    result.context.activeOrigins = activeOrigins;
    result.context.closedV8Origins = closedOrigins;
    result.loaded = true;
    result.reason = Reason::None;
    result.error.clear();
    return result;
}

QString V9HistoryContextProvider::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"loaded"_s;
    case Reason::DatabaseNotV9: return u"database is not V9"_s;
    case Reason::InconsistentSchema: return u"stored schema is inconsistent"_s;
    case Reason::MissingFormatVersion: return u"missing V9 format version"_s;
    case Reason::WrongFormatVersion: return u"wrong V9 format version"_s;
    case Reason::MissingSchemaVersion: return u"missing V9 schema version"_s;
    case Reason::WrongSchemaVersion: return u"wrong V9 schema version"_s;
    case Reason::MissingGroupId: return u"missing group id"_s;
    case Reason::MissingHistoryId: return u"missing history id"_s;
    case Reason::MissingBaselineId: return u"missing baseline id"_s;
    case Reason::InvalidIdentifier: return u"invalid identifier"_s;
    case Reason::UnknownState: return u"unknown activation state"_s;
    case Reason::MissingActiveOrigins: return u"missing active origin list"_s;
    case Reason::MissingClosedOrigins: return u"missing closed V8 origin list"_s;
    case Reason::InvalidOrigin: return u"invalid origin entry"_s;
    case Reason::DuplicateOrigin: return u"duplicate origin entry"_s;
    case Reason::OriginBothActiveAndClosed: return u"origin is both active and closed"_s;
    case Reason::LocalDeviceNotActive: return u"local device is not an active V9 origin"_s;
    }
    return u"unknown context rejection"_s;
}

} // namespace Qupil
