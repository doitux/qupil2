// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "BookletInbox.h"

#include "AnswerMerge.h"
#include "Booklet.h"

#include <QDate>
#include <QMap>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Qupil::Booklet {

namespace {

struct Name
{
    QString device;
    qint64 ms = 0;
};

Name parse(const QString &file)
{
    // fb-<device>-<ms>.qupil
    const QString core = file.mid(3, file.size() - 3 - int(qstrlen(FileSuffix)));
    const qsizetype dash = core.lastIndexOf(u'-');
    return {core.left(dash), core.mid(dash + 1).toLongLong()};
}

//! The parts of an answer that are said, each with its time; empty when nothing is said or with a
//! value nobody can choose (as "nothing chosen" it would take a good answer away)
QJsonObject said(const QJsonObject &theirs, int most)
{
    constexpr double farthest = 9007199254740992.0;   // 2^53: after it a number has no "a little later"
    const auto whole = [&theirs](const QString &part) {
        const QJsonValue v = theirs.value(part);
        return v.isUndefined() || (v.isDouble() && v.toDouble() == v.toInt(-1));
    };
    if (!whole(u"practised"_s) || !whole(u"works"_s) || (theirs.contains(u"done"_s) && !theirs.value(u"done"_s).isBool()))
        return {};
    for (const QString &part : answerParts())
        if (saidAt(theirs, part) >= farthest)
            return {};
    const int practised = theirs.value(u"practised"_s).toInt();
    const int works = theirs.value(u"works"_s).toInt();
    if (practised < 0 || practised > most || works < 0 || works > 3)
        return {};
    return mergeAnswers({theirs});
}

} // namespace

Inbox collect(const QByteArray &key, const QHash<QString, QByteArray> &files, const QJsonObject &known)
{
    Inbox inbox;
    inbox.feedback = known.value(u"feedback"_s).toObject();
    inbox.questions = known.value(u"questions"_s).toArray();

    // Newest file per device
    QMap<QString, QString> newest;   // device -> file
    for (auto it = files.constBegin(); it != files.constEnd(); ++it) {
        if (!isFeedbackFileName(it.key()))
            continue;
        const Name n = parse(it.key());
        const auto current = newest.constFind(n.device);
        if (current == newest.constEnd()) {
            newest.insert(n.device, it.key());
        } else if (parse(*current).ms < n.ms) {
            inbox.superseded.append(*current);
            newest.insert(n.device, it.key());
        } else {
            inbox.superseded.append(it.key());
        }
    }

    QSet<QString> questionIds;
    for (const QJsonValue &q : std::as_const(inbox.questions))
        questionIds.insert(q.toObject().value(u"id"_s).toString());

    for (const QString &file : std::as_const(newest)) {
        const auto content = open(key, Purpose::Feedback, files.value(file));
        if (!content) {
            inbox.unreadable.append(file);
            continue;
        }
        QJsonObject device{{u"device"_s, parse(file).device.left(32)}, {u"at"_s, double(parse(file).ms)}};
        if (const double since = content->value(u"since"_s).toDouble(); since > 0)
            device.insert(u"since"_s, since);
        if (const double left = content->value(u"left"_s).toDouble(); left > 0)
            device.insert(u"left"_s, left);
        inbox.devices.append(device);
        const QJsonObject feedback = content->value(u"feedback"_s).toObject();
        for (auto it = feedback.constBegin(); it != feedback.constEnd(); ++it) {
            const QJsonObject theirs = it.value().toObject();
            // A name with a round in it: the task model (OldAppName.h)
            if (it.key().contains(u'~')) {
                QJsonObject answer = theirs;
                if (answer.contains(u"practiced"_s))
                    answer.insert(u"practised"_s, answer.take(u"practiced"_s));
                answer = said(answer, 3);
                if (!answer.isEmpty() && it.key().size() <= 64) {
                    answer.insert(u"name"_s, it.key());
                    inbox.answers.append(answer);
                }
                continue;
            }
            const QJsonObject mine = inbox.feedback.value(it.key()).toObject();
            if (theirs.isEmpty())
                continue;
            if (mine.isEmpty() || theirs.value(u"at"_s).toDouble() > mine.value(u"at"_s).toDouble()) {
                // Only the fields the app writes; values in range. What it does not mention stays
                // as it is: a device that never saw the other answer does not take it away
                const auto of = [&theirs, &mine](const QString &part) { return theirs.contains(part) ? theirs.value(part) : mine.value(part); };
                QJsonObject clean;
                clean.insert(u"practiced"_s, std::clamp(of(u"practiced"_s).toInt(), 0, 3));
                clean.insert(u"works"_s, std::clamp(of(u"works"_s).toInt(), 0, 3));
                clean.insert(u"done"_s, of(u"done"_s).toBool());
                clean.insert(u"at"_s, theirs.value(u"at"_s).toDouble());
                if (clean != mine) {
                    inbox.feedback.insert(it.key(), clean);
                    inbox.changed = true;
                }
            }
        }
        for (const QJsonValue &v : content->value(u"answers"_s).toArray()) {
            const QJsonObject theirs = v.toObject();
            const QString task = theirs.value(u"task"_s).toString();
            const QString round = theirs.value(u"round"_s).toString();
            QJsonObject answer = said(theirs, 4);   // 4: not at all
            if (answer.isEmpty() || task.isEmpty() || round.isEmpty() || task.size() > 64 || round.size() > 64)
                continue;
            answer.insert(u"task"_s, task);
            answer.insert(u"round"_s, round);
            inbox.answers.append(answer);
        }
        const QJsonObject days = content->value(u"days"_s).toObject();
        for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
            const QJsonObject theirs = it.value().toObject();
            const double at = theirs.value(u"at"_s).toDouble();
            if (QDate::fromString(it.key(), Qt::ISODate).toString(Qt::ISODate) != it.key()
                || at <= inbox.days.value(it.key()).toObject().value(u"at"_s).toDouble())
                continue;
            inbox.days.insert(it.key(), QJsonObject{{u"on"_s, theirs.value(u"on"_s).toBool()}, {u"at"_s, at}});
        }
        for (const QJsonValue &v : content->value(u"questions"_s).toArray()) {
            const QJsonObject q = v.toObject();
            const QString id = q.value(u"id"_s).toString();
            const QString text = q.value(u"text"_s).toString().trimmed().left(1000);
            if (id.isEmpty() || text.isEmpty() || questionIds.contains(id))
                continue;
            questionIds.insert(id);
            inbox.questions.append(QJsonObject{{u"id"_s, id.left(32)},
                                               {u"text"_s, text},
                                               {u"task"_s, q.value(u"task"_s).toString().left(64)},
                                               {u"at"_s, q.value(u"at"_s).toDouble()}});
            inbox.changed = true;
        }
    }

    // Questions oldest first
    QList<QJsonValue> list(inbox.questions.begin(), inbox.questions.end());
    std::stable_sort(list.begin(), list.end(), [](const QJsonValue &a, const QJsonValue &b) {
        return a.toObject().value(u"at"_s).toDouble() < b.toObject().value(u"at"_s).toDouble();
    });
    inbox.questions = QJsonArray();
    for (const QJsonValue &v : list)
        inbox.questions.append(v);
    inbox.superseded.sort();
    return inbox;
}

} // namespace Qupil::Booklet
