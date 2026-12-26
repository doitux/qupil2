// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>
#include <QUuid>

#include <utility>

namespace Qupil::Booklet {

//! The name of a task for a student app from before the task model: a new one in every round, so
//! the app starts without an answer and its answer says which round it is for. Short enough for
//! BookletInbox (64 characters). Both apps use it: the student's one finds what it stored under
//! this name before it was updated. The whole id of the round goes in, short (22 characters):
//! the start of an id is little more than its time, two of the same instant would look alike
inline QString oldAppName(const QString &task, const QString &round)
{
    const QUuid id(round);
    return task + u'~' + (id.isNull() ? round.left(27)
                                      : QString::fromLatin1(id.toRfc4122().toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals)));
}

//! The task and the round of such a name; empty when it is none
inline std::pair<QString, QString> taskAndRoundOf(const QString &oldAppName)
{
    const qsizetype at = oldAppName.indexOf(u'~');
    if (at <= 0)
        return {};
    const QString task = oldAppName.left(at);
    const QString round = oldAppName.mid(at + 1);
    const auto bytes = QByteArray::fromBase64Encoding(round.toLatin1(), QByteArray::Base64UrlEncoding | QByteArray::AbortOnBase64DecodingErrors);
    const QUuid id = round.size() == 22 && bytes ? QUuid::fromRfc4122(*bytes) : QUuid();
    return { task, id.isNull() ? round : id.toString(QUuid::WithoutBraces) };
}

} // namespace Qupil::Booklet
