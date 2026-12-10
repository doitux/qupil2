// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QList>
#include <QSet>
#include <QString>

#include "Store.h"

namespace Qupil {

/*!
    Structural admission check for a received V9 history packet.

    The gate is intentionally pure: it does not write, compact or apply anything.
    A caller must run it before Store::applyRemote() and before any compaction.
    It checks the local V9 context against the packet's group, history and baseline
    identifiers and validates every change's origin, sequence and schema origin.

    This is not a cryptographic group authorization. The transport must authenticate
    the group/history context and the packet content separately (encrypted Nextcloud
    batch, WLAN session) before using this gate.
*/
class V9HistoryGate
{
public:
    //! The one V9 history format and schema this gate understands.
    static constexpr int FormatVersion = 3;
    static constexpr int SchemaVersion = 9;

    enum class State {
        V8Active,   //!< the productive V8 database
        Migrating,  //!< baseline creation or cutover in progress
        V9Active,   //!< the active V9 history may receive packets
        Conflict,   //!< an unresolved conflict blocks reception
        Unknown,
    };

    enum class Reason {
        None,
        InvalidContext,
        ReceiveNotAllowed,
        WrongFormat,
        WrongSchema,
        MissingGroup,
        WrongGroup,
        MissingHistory,
        WrongHistory,
        MissingBaseline,
        WrongBaseline,
        EmptyPacket,
        MissingOrigin,
        ClosedV8Origin,
        InactiveOrigin,
        InvalidSequence,
        DuplicateSequence,
        MissingEntity,
        MissingRow,
        MissingFields,
        InvalidTime,
        MissingSchema,
        UnsupportedSchema,
        NewerSchema,
    };

    struct Context
    {
        int formatVersion = FormatVersion;
        int schemaVersion = SchemaVersion;
        QString groupId;
        QString historyId;
        QString baselineId;
        State state = State::Unknown;
        QSet<QString> activeOrigins;
        QSet<QString> closedV8Origins;
    };

    struct Packet
    {
        int formatVersion = 0;
        int schemaVersion = 0;
        QString groupId;
        QString historyId;
        QString baselineId;
        QList<Change> changes;
    };

    struct Result
    {
        bool accepted = false;
        Reason reason = Reason::None;
        QString error;
    };

    //! Checks a packet before it is applied; no side effects.
    static Result check(const Context &context, const Packet &packet);

    //! Short, stable text for diagnostics and later user guidance.
    static QString reasonText(Reason reason);
};

} // namespace Qupil
