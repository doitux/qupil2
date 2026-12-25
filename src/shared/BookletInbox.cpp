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
    const auto whole = [&theirs](const QString &part) {
        const QJsonValue v = theirs.value(part);
        return v.isUndefined() || (v.isDouble() && v.toDouble() == v.toInt(-1));
    };
    if (!whole(u"practised"_s) || !whole(u"works"_s) || (theirs.contains(u"done"_s) && !theirs.value(u"done"_s).isBool()))
        return {};
    for (const QString &part : answerParts())
        if (saidAt(theirs, part) >= FarthestTime)
            return {};
    const int practised = theirs.value(u"practised"_s).toInt();
    const int works = theirs.value(u"works"_s).toInt();
    if (practised < 0 || practised > most || works < 0 || works > 3)
        return {};
    QJsonObject own = theirs;
    own.remove(u"seen"_s);   // says something about others' words only
    return mergeAnswers({own});
}

//! An answer in the book of today (format 1, one time for the whole answer): only the fields the
//! app writes, values in range, and the parts it holds; an app of now adds when each was said
QJsonObject plainAnswer(const QJsonObject &theirs)
{
    QJsonObject answer = fromOldApp(theirs);
    answer.remove(u"seen"_s);
    for (const QString &part : {u"practised"_s, u"works"_s})
        if (answer.contains(part))
            answer.insert(part, std::clamp(answer.value(part).toInt(), 0, 3));
    for (const QString &part : answerParts())
        if (saidAt(answer, part) >= FarthestTime)
            return {};
    return mergeAnswers({answer});
}

//! What counts of all devices' answers to a task in the book of today, and what the teacher's Qupil
//! has (\a mine, with one time only). With all files there (\a complete) they say every part
//! themselves, as long as they are as new as that; what none of them says stays as it is. With one
//! missing just now a part counts only when it is newer than all that is known, or nobody had said it
QJsonObject withWhatIsKnown(const QList<QJsonObject> &said, const QJsonObject &mine, bool complete)
{
    const QJsonObject merged = mergeAnswers(said);
    const double known = mine.value(u"at"_s).toDouble();
    if (merged.isEmpty() || merged.value(u"at"_s).toDouble() < known)
        return mine;
    QJsonObject answer = toOldApp(merged);
    answer.remove(u"times"_s);
    answer.remove(u"seen"_s);
    for (const QString &part : answerParts()) {
        const QString field = part == u"practised" ? u"practiced"_s : part;
        if (mine.contains(field) && (complete ? !merged.contains(part) : saidAt(merged, part) <= known))
            answer.insert(field, mine.value(field));
    }
    return answer;
}

} // namespace

Inbox collect(const QByteArray &key, const QHash<QString, QByteArray> &files, const QJsonObject &known, bool complete)
{
    Inbox inbox;
    inbox.feedback = known.value(u"feedback"_s).toObject();
    inbox.questions = known.value(u"questions"_s).toArray();

    // The files of each device, by the time in the name
    QMap<QString, QMap<qint64, QString>> devices;
    for (auto it = files.constBegin(); it != files.constEnd(); ++it) {
        if (!isFeedbackFileName(it.key()))
            continue;
        const Name n = parse(it.key());
        devices[n.device].insert(n.ms, it.key());
    }
    // Every file that can be read is read, whatever its name says about its age (a clock can be put
    // back). The newest of them holds the device's whole state: only what is older than that one
    // can go. A newer one that cannot be read replaces nothing
    struct Read
    {
        QString file;
        QJsonObject content;
        qsizetype newest = 0;   // where the device's newest readable file is in the list
    };
    QList<Read> contents;
    for (const QMap<qint64, QString> &ofDevice : std::as_const(devices)) {
        QStringList older, damaged;
        QString newest;
        for (const QString &file : ofDevice) {
            const auto content = open(key, Purpose::Feedback, files.value(file));
            if (!content) {
                damaged.append(file);
                continue;
            }
            if (!newest.isEmpty())
                older.append(newest);
            older += damaged;
            damaged.clear();
            newest = file;
            contents.append({file, *content});
        }
        inbox.superseded += older;
        inbox.unreadable += damaged;
        if (newest.isEmpty()) {
            inbox.unread.append(parse(ofDevice.first()).device.left(32));
            continue;
        }
        for (Read &r : contents)
            if (parse(r.file).device == parse(newest).device)
                r.newest = contents.size() - 1;
        const QJsonObject &content = contents.constLast().content;
        QJsonObject device{{u"device"_s, parse(newest).device.left(32)}, {u"at"_s, double(parse(newest).ms)}};
        if (const double since = content.value(u"since"_s).toDouble(); since > 0)
            device.insert(u"since"_s, since);
        if (const double left = content.value(u"left"_s).toDouble(); left > 0)
            device.insert(u"left"_s, left);
        inbox.devices.append(device);
    }

    QSet<QString> questionIds;
    for (const QJsonValue &q : std::as_const(inbox.questions))
        questionIds.insert(q.toObject().value(u"id"_s).toString());

    QMap<QString, QList<QJsonObject>> plain;   // task of the book of today -> what the devices said
    for (const auto &[file, content, newest] : std::as_const(contents)) {
        const QJsonObject feedback = content.value(u"feedback"_s).toObject();
        for (auto it = feedback.constBegin(); it != feedback.constEnd(); ++it) {
            const QJsonObject theirs = it.value().toObject();
            // A name with a round in it: the task model (OldAppName.h)
            if (it.key().contains(u'~')) {
                QJsonObject answer = said(fromOldApp(theirs), 3);
                if (!answer.isEmpty() && it.key().size() <= 64) {
                    answer.insert(u"name"_s, it.key());
                    inbox.answers.append(answer);
                }
                continue;
            }
            if (const QJsonObject answer = plainAnswer(theirs); !answer.isEmpty())
                plain[it.key()].append(answer);
        }
        for (const QJsonValue &v : content.value(u"answers"_s).toArray()) {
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
        const QJsonObject days = content.value(u"days"_s).toObject();
        for (auto it = days.constBegin(); it != days.constEnd(); ++it) {
            const QJsonObject theirs = wordOfADay(it.value().toObject());
            if (theirs.isEmpty() || QDate::fromString(it.key(), Qt::ISODate).toString(Qt::ISODate) != it.key()
                || theirs.value(u"at"_s).toDouble() <= inbox.days.value(it.key()).toObject().value(u"at"_s).toDouble())
                continue;
            inbox.days.insert(it.key(), theirs);
        }
        for (const QJsonValue &v : content.value(u"questions"_s).toArray()) {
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

    complete = complete && inbox.unreadable.isEmpty();
    for (auto it = plain.constBegin(); it != plain.constEnd(); ++it) {
        const QJsonObject mine = inbox.feedback.value(it.key()).toObject();
        const QJsonObject merged = withWhatIsKnown(it.value(), mine, complete);
        if (merged != mine) {
            inbox.feedback.insert(it.key(), merged);
            inbox.changed = true;
        }
    }

    // With a file missing, a word that is not taken now may count once that one is there. Usually the
    // device's newest file says it too; when it does not (the app started anew on the device), the
    // file that does has to stay. The task model stores every word, so nothing waits there
    if (!complete) {
        for (const Read &r : std::as_const(contents)) {
            const QJsonObject theirs = r.content.value(u"feedback"_s).toObject();
            const QJsonObject later = contents.at(r.newest).content.value(u"feedback"_s).toObject();
            for (auto it = theirs.constBegin(); it != theirs.constEnd(); ++it) {
                if (it.key().contains(u'~'))
                    continue;
                const QJsonObject answer = plainAnswer(it.value().toObject());
                const QJsonObject again = plainAnswer(later.value(it.key()).toObject());
                const QJsonObject counts = fromOldApp(inbox.feedback.value(it.key()).toObject());
                for (const QString &part : answerParts())
                    if (saidAt(answer, part) > saidAt(again, part) && answer.value(part) != counts.value(part))
                        inbox.superseded.removeAll(r.file);
            }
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
