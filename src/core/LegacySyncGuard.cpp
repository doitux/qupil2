// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "LegacySyncGuard.h"

using namespace Qt::StringLiterals;

namespace Qupil {

LegacySyncGuard::Result LegacySyncGuard::check(Database &)
{
    // Stub for the RED phase: the guard does not inspect the database yet.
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
    case Reason::SchemaReadFailed: return u"database schema could not be inspected"_s;
    }
    return u"unknown"_s;
}

} // namespace Qupil
