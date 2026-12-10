// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "V9HistoryGate.h"

using namespace Qt::StringLiterals;

namespace Qupil {

// RED phase: the structural checks are intentionally not implemented yet.
V9HistoryGate::Result V9HistoryGate::check(const Context &, const Packet &)
{
    return { false, Reason::InvalidContext, u"V9 history gate is not implemented."_s };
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
