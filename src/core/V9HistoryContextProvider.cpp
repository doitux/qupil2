// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9HistoryContextProvider.h"

#include "Database.h"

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

// RED phase: the structural reader is intentionally not implemented yet.
V9HistoryContextProvider::Result V9HistoryContextProvider::read(Database &)
{
    return { false, Reason::DatabaseNotV9, u"V9 history context provider is not implemented."_s, {} };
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
