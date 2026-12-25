// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

namespace Qupil::Booklet {

/*!
    What came back from the student app(s) in a student's folder (the teacher's side).

    Every upload of a device holds all that this app has said since it took the booklet; what was
    said before it was coupled again is not in it, and two devices can share a name (one set up from
    the other's backup). All files that can be read are read; the ones older than the newest of those
    can go afterwards (once everything is stored), except one that alone holds the newest word about
    something, and one that cannot be read. A newer one that cannot be read replaces nothing. A device sends its first file
    when it takes the booklet ("since") and a last one when the booklet is removed from
    it ("left"): the teacher sees how many devices have it, never whose they are. Between devices
    (phone and tablet) and against what the teacher already has, the newest word wins for each
    part of an answer (AnswerMerge.h).
*/
struct Inbox
{
    QJsonObject feedback;       // task id -> {practiced, works, done, at, partTimes}: partTimes is
                                // for Qupil only (DataService::bookletContent leaves it out)
    // Format 2: {task, round, practised, works, done, at} and, from an old app beside it, {name,
    // …} – from every device, only the parts it said. Which counts: DataService::applyAnswers
    QJsonArray answers;
    QJsonObject days;           // format 2: ISO day -> {on, at}
    QJsonArray questions;       // {id, text, task, at}, each once, oldest first
    QJsonArray devices;         // {device, at, since?, left?}: one per device that sent anything,
                                // by device; since/left (ms): when it took the booklet / removed it
    QStringList superseded;     // older than the newest readable file of the device, and nothing in
                                // it that no other file says: can be deleted
    QStringList unread;         // devices of which no file could be read: nothing is known of them now
    QStringList unreadable;     // not ours, damaged, or another key: left alone
    bool changed = false;       // anything new compared with \a known
};

//! \a files: name -> content of the folder's fb-*.qupil files that could be fetched; \a known: the
//! feedback and questions the teacher's Qupil has so far ({feedback, questions}); \a oldest (ms): what
//! was said before it keeps no file back (it is stored long since), nor does a damaged file of before
Inbox collect(const QByteArray &key, const QHash<QString, QByteArray> &files, const QJsonObject &known = {}, double oldest = 0);

} // namespace Qupil::Booklet
