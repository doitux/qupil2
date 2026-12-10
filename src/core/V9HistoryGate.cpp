// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9HistoryGate.h"

using namespace Qt::StringLiterals;

namespace Qupil {

V9HistoryGate::Result V9HistoryGate::check(const Context &context, const Packet &packet)
{
    const auto reject = [](Reason reason, const QString &error) {
        return Result { false, reason, error };
    };

    // The local context must describe one active V9 history. Anything incomplete
    // or contradictory fails closed before a packet is looked at.
    if (context.formatVersion != FormatVersion)
        return reject(Reason::InvalidContext, u"The local V9 context does not expect format 3."_s);
    if (context.schemaVersion != SchemaVersion)
        return reject(Reason::InvalidContext, u"The local V9 context does not expect schema 9."_s);
    if (context.groupId.isEmpty() || context.historyId.isEmpty() || context.baselineId.isEmpty())
        return reject(Reason::InvalidContext, u"The local V9 context has a missing group, history or baseline id."_s);
    if (context.activeOrigins.isEmpty())
        return reject(Reason::InvalidContext, u"The local V9 context has no active origin."_s);
    for (const QString &origin : context.activeOrigins) {
        if (origin.isEmpty())
            return reject(Reason::InvalidContext, u"The local V9 context contains an empty active origin."_s);
        if (context.closedV8Origins.contains(origin))
            return reject(Reason::InvalidContext, u"The local V9 context marks an origin as active and closed."_s);
    }
    for (const QString &origin : context.closedV8Origins) {
        if (origin.isEmpty())
            return reject(Reason::InvalidContext, u"The local V9 context contains an empty closed V8 origin."_s);
    }
    if (context.state != State::V9Active)
        return reject(Reason::ReceiveNotAllowed, u"The local database is not in the active V9 receive state."_s);

    // The packet envelope must belong to exactly this group, history and baseline.
    if (packet.formatVersion != context.formatVersion) {
        return reject(Reason::WrongFormat,
                      u"Packet format %1 does not match the expected V9 format %2."_s
                          .arg(packet.formatVersion)
                          .arg(context.formatVersion));
    }
    if (packet.schemaVersion != context.schemaVersion) {
        return reject(Reason::WrongSchema,
                      u"Packet schema %1 does not match the expected V9 schema %2."_s
                          .arg(packet.schemaVersion)
                          .arg(context.schemaVersion));
    }
    if (packet.groupId.isEmpty())
        return reject(Reason::MissingGroup, u"The packet does not name its group."_s);
    if (packet.groupId != context.groupId)
        return reject(Reason::WrongGroup, u"The packet belongs to another group."_s);
    if (packet.historyId.isEmpty())
        return reject(Reason::MissingHistory, u"The packet does not name its history."_s);
    if (packet.historyId != context.historyId)
        return reject(Reason::WrongHistory, u"The packet belongs to another history."_s);
    if (packet.baselineId.isEmpty())
        return reject(Reason::MissingBaseline, u"The packet does not name its baseline."_s);
    if (packet.baselineId != context.baselineId)
        return reject(Reason::WrongBaseline, u"The packet belongs to another baseline."_s);
    if (packet.changes.isEmpty())
        return reject(Reason::EmptyPacket, u"The packet contains no changes."_s);

    QSet<QString> seen;
    for (const Change &change : packet.changes) {
        if (change.origin.isEmpty())
            return reject(Reason::MissingOrigin, u"A change has no origin."_s);
        if (context.closedV8Origins.contains(change.origin)) {
            return reject(Reason::ClosedV8Origin,
                          u"A change uses the closed V8 origin %1."_s.arg(change.origin));
        }
        if (!context.activeOrigins.contains(change.origin)) {
            return reject(Reason::InactiveOrigin,
                          u"A change uses origin %1, which is not active in this V9 history."_s
                              .arg(change.origin));
        }
        if (change.seq <= 0)
            return reject(Reason::InvalidSequence, u"A change has a non-positive sequence number."_s);
        const QString key = change.origin + u'|' + QString::number(change.seq);
        if (seen.contains(key)) {
            return reject(Reason::DuplicateSequence,
                          u"A packet contains origin %1 and sequence %2 more than once."_s
                              .arg(change.origin)
                              .arg(change.seq));
        }
        seen.insert(key);
        if (change.entity.isEmpty())
            return reject(Reason::MissingEntity, u"A change has no entity."_s);
        if (change.rowId.isEmpty())
            return reject(Reason::MissingRow, u"A change has no row id."_s);
        if (change.fields.isEmpty())
            return reject(Reason::MissingFields, u"A change has no fields."_s);
        if (change.time <= 0)
            return reject(Reason::InvalidTime, u"A change has no valid hybrid-clock time."_s);

        // A V9 history accepts exactly schema 9. Older values are not V9 history;
        // newer ones are quarantine material for a later, explicit upgrade path.
        if (change.schema == Change::SchemaUnknown)
            return reject(Reason::MissingSchema, u"A change does not name its schema origin."_s);
        if (change.schema < context.schemaVersion) {
            return reject(Reason::UnsupportedSchema,
                          u"A change uses schema origin %1; V9 accepts schema %2."_s
                              .arg(change.schema)
                              .arg(context.schemaVersion));
        }
        if (change.schema > context.schemaVersion) {
            return reject(Reason::NewerSchema,
                          u"A change uses the newer schema origin %1; it is not treated as V9 schema %2."_s
                              .arg(change.schema)
                              .arg(context.schemaVersion));
        }
    }

    return { true, Reason::None, {} };
}

QString V9HistoryGate::reasonText(Reason reason)
{
    switch (reason) {
    case Reason::None: return u"accepted"_s;
    case Reason::InvalidContext: return u"invalid local V9 context"_s;
    case Reason::ReceiveNotAllowed: return u"database is not receiving V9 history"_s;
    case Reason::WrongFormat: return u"wrong packet format"_s;
    case Reason::WrongSchema: return u"wrong packet schema"_s;
    case Reason::MissingGroup: return u"missing group id"_s;
    case Reason::WrongGroup: return u"wrong group id"_s;
    case Reason::MissingHistory: return u"missing history id"_s;
    case Reason::WrongHistory: return u"wrong history id"_s;
    case Reason::MissingBaseline: return u"missing baseline id"_s;
    case Reason::WrongBaseline: return u"wrong baseline id"_s;
    case Reason::EmptyPacket: return u"empty packet"_s;
    case Reason::MissingOrigin: return u"missing origin"_s;
    case Reason::ClosedV8Origin: return u"closed V8 origin"_s;
    case Reason::InactiveOrigin: return u"origin is not active in V9"_s;
    case Reason::InvalidSequence: return u"invalid sequence number"_s;
    case Reason::DuplicateSequence: return u"duplicate origin and sequence"_s;
    case Reason::MissingEntity: return u"missing entity"_s;
    case Reason::MissingRow: return u"missing row id"_s;
    case Reason::MissingFields: return u"missing fields"_s;
    case Reason::InvalidTime: return u"invalid change time"_s;
    case Reason::MissingSchema: return u"missing schema origin"_s;
    case Reason::UnsupportedSchema: return u"unsupported schema origin"_s;
    case Reason::NewerSchema: return u"newer schema origin is not accepted as V9"_s;
    }
    return u"unknown rejection"_s;
}

} // namespace Qupil
