// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>

namespace Qupil::Booklet {

//! The name of a task for a student app from before the task model: a new one in every round, so
//! the app starts without an answer and its answer says which round it is for. Short enough for
//! BookletInbox (64 characters). Both apps use it: the student's one finds what it stored under
//! this name before it was updated
inline QString oldAppName(const QString &task, const QString &round)
{
    return task + u'~' + round.left(16);
}

} // namespace Qupil::Booklet
