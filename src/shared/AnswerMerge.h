// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>

#include <algorithm>
#include <utility>

/*!
    What counts when several devices answered (format 2). Both apps use this one function, so the
    student sees what the teacher sees.

    An answer: { practised, works, done, at, times: { practised, works, done } } – every part with
    the time it was said. A part that is missing says nothing; "nothing chosen" (0) with a time is
    a word: taken back on purpose. Without "times" (an old student app) all parts have the time
    "at"; "times.old" marks such an answer.

    "seen" stands only in what was put together: { part: time } where a later word is known than
    the one that counts (an old app's nothing beside "not at all"). A new word has to come after it.
*/
namespace Qupil::Booklet {

inline QList<QString> answerParts()
{
    return { QStringLiteral("practised"), QStringLiteral("works"), QStringLiteral("done") };
}

//! 2^53, in ms: from there on a number has no "a little later" any more, no word could follow
inline constexpr double FarthestTime = 9007199254740992.0;

//! Practice days older than that many days are dropped
inline constexpr int DaysKept = 120;

//! An answer in the words of format 1 ("practiced") and back
inline QJsonObject fromOldApp(QJsonObject answer)
{
    if (answer.contains(QStringLiteral("practiced")))
        answer.insert(QStringLiteral("practised"), answer.take(QStringLiteral("practiced")));
    return answer;
}
inline QJsonObject toOldApp(QJsonObject answer)
{
    if (answer.contains(QStringLiteral("practised")))
        answer.insert(QStringLiteral("practiced"), answer.take(QStringLiteral("practised")));
    return answer;
}

//! What was said about a day, { on, at }; empty when that is no yes or no, or has no time a later
//! word can follow (as "not practised" it would take a good word away)
inline QJsonObject wordOfADay(const QJsonObject &said)
{
    const QJsonValue on = said.value(QStringLiteral("on"));
    const double at = said.value(QStringLiteral("at")).toDouble();
    if (!on.isBool() || !(at > 0 && at < FarthestTime))
        return {};
    return { { QStringLiteral("on"), on }, { QStringLiteral("at"), at } };
}

/*!
    Whether the word \a theirs about a practice day counts instead of \a ours: the newer one, and at
    one and the same time (two devices from one backup) "practised". The one rule for all who
    compare: collecting, cleaning up, storing, putting couplings together and the student's app.
*/
inline bool dayCounts(const QJsonObject &theirs, const QJsonObject &ours)
{
    const auto word = [](const QJsonObject &day) {
        return std::pair(day.value(QStringLiteral("at")).toDouble(), day.value(QStringLiteral("on")).toBool());
    };
    return !theirs.isEmpty() && (ours.isEmpty() || word(theirs) > word(ours));
}

//! When \a part was said in \a answer; 0: not at all
inline double saidAt(const QJsonObject &answer, const QString &part)
{
    if (!answer.contains(part))
        return 0;
    const QJsonValue times = answer.value(QStringLiteral("times"));
    return times.isObject() ? times.toObject().value(part).toDouble() : answer.value(QStringLiteral("at")).toDouble();
}

//! The latest time known for \a part, also of a word that does not count just now ("seen"): a new
//! word has to come after it, else it is older than one everybody has
inline double latestKnown(const QJsonObject &answer, const QString &part)
{
    const double seen = answer.value(QStringLiteral("seen")).toObject().value(part).toDouble();
    return std::max(saidAt(answer, part), seen < FarthestTime ? seen : 0);
}

//! Per part the newest word; at the same instant the larger value – the same on every device, in
//! whatever order the answers come
inline QJsonObject mergeAnswers(const QList<QJsonObject> &said)
{
    constexpr int notAtAll = 4;
    struct Word
    {
        double at;
        int value;
        bool old;
    };
    QJsonObject out;
    QJsonObject times;
    QJsonObject seen;
    double newest = 0;
    for (const QString &part : answerParts()) {
        const bool isDone = part == QLatin1String("done");
        QList<Word> words;
        double latest = 0;
        for (const QJsonObject &answer : said) {
            latest = std::max(latest, latestKnown(answer, part));
            const QJsonValue v = answer.value(part);
            if (const double at = saidAt(answer, part); at > 0)
                words.append({ at, v.isBool() ? int(v.toBool()) : v.toInt(),
                               answer.value(QStringLiteral("times")).toObject().value(QStringLiteral("old")).toBool() });
        }
        std::sort(words.begin(), words.end(), [](const Word &a, const Word &b) {
            return a.at != b.at ? a.at < b.at : a.value < b.value;
        });
        Word counts { 0, 0, false };
        for (const Word &w : std::as_const(words)) {
            // An old app does not know "not at all" and shows it as nothing chosen: its nothing
            // does not take it away
            if (part == QLatin1String("practised") && w.old && w.value == 0 && counts.value == notAtAll)
                continue;
            counts = w;
        }
        if (counts.at <= 0)
            continue;
        out.insert(part, isDone ? QJsonValue(counts.value != 0) : QJsonValue(counts.value));
        times.insert(part, counts.at);
        if (latest > counts.at)
            seen.insert(part, latest);
        newest = std::max(newest, counts.at);
    }
    if (out.isEmpty())
        return out;
    out.insert(QStringLiteral("times"), times);
    if (!seen.isEmpty())
        out.insert(QStringLiteral("seen"), seen);
    out.insert(QStringLiteral("at"), newest);
    return out;
}

} // namespace Qupil::Booklet
