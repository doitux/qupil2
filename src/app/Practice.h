// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#pragma once

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class DataService;

/*!
    The task model of schema 9 (docs/tasks-model.md): lesson cards, main tasks with points,
    concrete lessons and their immutable closings, the student's feedback per round.

    Only on the guarded test-mode path (schema 9); on a productive database (schema 8) every
    call does nothing and returns an empty or false result. The domain rules are D-01 … D-36
    and I-01 … I-29 of the German concept; the acceptance cases are tests/tst_practice.cpp.
*/
class Practice : public QObject
{
    Q_OBJECT
public:
    enum State { Planned = 0, Active = 1, Paused = 2, Finished = 3 };
    Q_ENUM(State)
    enum Kind { Practise = 0, ToDo = 1 };
    Q_ENUM(Kind)
    enum CloseKind { Closing = 0, Correction = 1, Takeover = 2, Choice = 3, Joined = 4 };
    Q_ENUM(CloseKind)
    enum MoveResult { NotMoved = 0, Moved = 1, Merged = 2, NeedsChoice = 3 };
    Q_ENUM(MoveResult)
    /*!
        "Geübt" (practised): 0 nothing chosen, 1 a little, 2 some, 3 much – the values old
        student apps send – and NotAtAll, the fourth level (decision 17.12.2026). "Klappt"
        (works): 0 nothing chosen, 1 not yet, 2 so-so, 3 well.
    */
    enum Practised { NotChosen = 0, Little = 1, Some = 2, Much = 3, NotAtAll = 4 };
    Q_ENUM(Practised)

    explicit Practice(DataService *data, QObject *parent = nullptr);

    //! True on a schema-9 database (test mode)
    bool available() const;

    // ------------------------------------------------------------ cards (D-30, D-36)
    /*!
        The card of a lesson (membership); made on first use with an id every device
        computes the same (UUIDv5): from the membership's shared_key (linked weekdays),
        for a group lesson from the lesson, otherwise from the membership.
    */
    QString ensureCard(const QString &membershipId);
    //! The card of a lesson, empty if it has none yet
    QString cardOf(const QString &membershipId) const;
    //! False when the lesson names a card that has not (or not all) arrived yet; true without a card
    bool cardIsHere(const QString &membershipId) const;
    /*!
        Links a second single lesson of the same student to the card of \a membershipId
        (D-07): the tasks of its card move over without copies. False for lessons of other
        students, groups, or cards with different "Aufgaben verwenden" (O-14).
    */
    bool linkLessons(const QString &membershipId, const QString &otherMembershipId);
    /*!
        A student moved from one single lesson into another (decision 17.12.2026, variant A):
        the new lesson takes the card along, with its tasks and history. If the new lesson has
        a card of its own with content, both cards are joined (Merged, nothing hidden); when
        their "Aufgaben verwenden" differ, NeedsChoice until \a keepTasksEnabled (0 or 1) says
        which counts. NotMoved for groups (the timetable change itself is never refused).
    */
    int moveStudent(const QString &oldMembershipId, const QString &newMembershipId, int keepTasksEnabled = -1);
    bool setTasksEnabled(const QString &cardId, bool on);
    bool tasksEnabled(const QString &cardId) const;
    //! Task availability: card on or the student coupled (also a pending uncoupling) (I-28)
    bool tasksAvailable(const QString &studentId, const QString &cardId) const;
    //! Task management: the same value today, a separate question (I-28, I-29)
    bool taskManagementActive(const QString &studentId, const QString &cardId) const;

    // ------------------------------------------------------------ tasks and points (D-02 … D-05)
    QString addTask(const QString &cardId, const QString &studentId, const QString &title, int kind = Practise,
                    int state = Active, bool isPrivate = false);
    //! A task for all current members of the card's group: one copy each, one group_key; returns it
    QString addGroupTask(const QString &cardId, const QString &title, int kind = Practise, int state = Active);
    //! The copy of a group task for one student
    QString groupCopy(const QString &groupKey, const QString &studentId) const;
    bool setTaskTitle(const QString &taskId, const QString &title);
    /*!
        A deliberate state change; a pause may have an end day (no automatic resume, D-31).
        A finished task stays finished once a closing has shown it finished (D-02, B1); before
        that, finishing by mistake can be undone.
    */
    bool setTaskState(const QString &taskId, int state, const QString &pausedUntil = {});
    /*!
        Makes a task private, or public again (I-06): making it public publishes only the
        points listed in \a publicPointIds; every other point stays private.
    */
    bool setTaskPrivate(const QString &taskId, bool isPrivate, const QStringList &publicPointIds = {});
    bool moveTask(const QString &taskId, int delta);
    bool removeTask(const QString &taskId);
    QString addPoint(const QString &taskId, const QString &text, bool isPrivate = false);
    bool setPointText(const QString &pointId, const QString &text);
    bool setPointPrivate(const QString &pointId, bool isPrivate);
    bool tickPoint(const QString &pointId, const QString &date);
    bool untickPoint(const QString &pointId);
    bool movePoint(const QString &pointId, int delta);
    bool removePoint(const QString &pointId);
    //! The tasks of a student on a card in the teacher's order, each with "points"
    QVariantList tasks(const QString &cardId, const QString &studentId) const;
    QVariantMap task(const QString &taskId) const;
    QVariantMap point(const QString &pointId) const;

    // ------------------------------------------------------------ lessons and closings (D-06, D-10, D-11)
    //! A concrete lesson on a card; prepared until it is held or cancelled
    QString addLesson(const QString &cardId, const QString &date, const QString &preparation = {});
    bool moveLesson(const QString &entryId, const QString &date);
    bool cancelLesson(const QString &entryId);
    //! \a entryId is cancelled because \a targetId takes its place: that one gets the marks
    //! discarded in between with another preparation
    bool handMarks(const QString &entryId, const QString &targetId);
    QVariantMap lesson(const QString &entryId) const;
    /*!
        "dran" (D-09), read here and nowhere else: the tasks marked for the lesson \a entryId, or
        (empty) for a new one on \a date. A mark stands until the teacher takes it back, also over
        a closing: each lesson keeps only what changed in it, the lessons before it the rest. Finished
        and deleted tasks are not in it; a mark comes back when "geschafft" is taken back
        (question 3 A, 22.12.2026).
    */
    QStringList dueTasks(const QString &cardId, const QString &date, const QString &entryId = {}) const;
    //! Writes the marks of a lesson: only what differs from \a base (what the window loaded). It
    //! counts for this lesson and every later one. \a discarded: gone with the preparation, not
    //! taken back by hand – another preparation that shows the task and moves here brings it
    bool setDue(const QString &entryId, const QStringList &due, const QStringList &base, bool discarded = false);
    /*!
        Closes a held lesson (I-24): deliberate state changes are already applied; per
        student of the card, with active task management the active, student-visible tasks
        get a new round and draft points are published; with resting task management only
        the lesson is recorded. Returns the ids of the closings made; empty when nothing is
        new (closing again, I-09) or the lesson was cancelled.
    */
    QStringList closeLesson(const QString &entryId, const QDateTime &at);
    /*!
        A correction after a closing (I-17, A1): a closing of kind Correction, no new round,
        the original kept. What was given keeps its order and state and gets its current text;
        a task or point withdrawn (private or removed) goes. \a additions are the tasks and
        points the teacher marks as really given in that lesson (a forgotten task or point);
        nothing else new is added. Empty when nothing changed.
    */
    QString correct(const QString &studentId, const QString &cardId, const QDateTime &at,
                    const QStringList &additions = {});
    //! The student's current state on the card: the public state of the newest closing
    QVariantMap currentState(const QString &studentId, const QString &cardId) const;
    //! False when there are closings and none of them counts (a circle without a clear state
    //! before it), or when what the one that counts gave cannot be read. True without closings,
    //! and when the one that counts gave no tasks
    bool stateIsKnown(const QString &studentId, const QString &cardId) const;
    //! The day of the newest lesson held on the card (ISO, "" none). Not the round's: a lesson that
    //! gave nothing to practise begins none
    QString lastLesson(const QString &studentId, const QString &cardId) const;
    //! The day of the first lesson that gave the student the task to work on (ISO, "" none)
    QString givenSince(const QString &studentId, const QString &taskId) const;
    /*!
        What may go to the student now: currentState() without the tasks and points that are
        private or removed since (OP-57). The closings keep them; the student's files are made
        from this only, never from currentState().
    */
    QVariantMap studentState(const QString &studentId, const QString &cardId) const;
    /*!
        The round the student is in on the card: the id of the newest closing with a new round
        on the way back from the closing that counts (roadmap §5.2). A correction or a choice
        is no round of its own; rounds of a version not chosen stay in the history but are
        never the active round. While a conflict is open, the round of the last undisputed
        state counts. Empty before the first round.
    */
    QString activeRound(const QString &studentId, const QString &cardId) const;
    //! A closing: kind, predecessor, new_round, closed_at, public_state, internal_state (parsed)
    QVariantMap closing(const QString &closingId) const;
    //! The closings of a student on a card, oldest first
    QVariantList closings(const QString &studentId, const QString &cardId) const;
    /*!
        Closings that two devices made from the same state (offline) with different content
        and no choice yet: each conflict is { "closings": [ids, newest first] }. Equal content
        is no conflict. While a conflict is open, currentState() is the last undisputed state.
    */
    QVariantList conflicts(const QString &studentId, const QString &cardId) const;
    //! The teacher's choice in a conflict: a closing of kind Choice with \a closingId's state
    QString choose(const QString &studentId, const QString &cardId, const QString &closingId, const QDateTime &at);

    // ------------------------------------------------------------ feedback (I-12)
    /*!
        What a device of the student said for one task in one round (the round is the closing's id),
        kept as it was said. \a times: when each part was said ({ practised, works, done } in ms; a
        part that is missing there was not said; "old": from an app without "not at all"). Without
        \a times all three parts were said at \a at. Every answer is kept, also one that changes
        nothing now; the same one again is taken in already (true, nothing stored).
    */
    bool recordFeedback(const QString &taskId, const QString &studentId, const QString &round, int practised,
                        int works, bool done, qint64 at, const QVariantMap &times = {});
    //! What counts of all that was said for a task in a round (mergeAnswers()); empty: nothing
    QJsonObject answer(const QString &taskId, const QString &studentId, const QString &round) const;
    //! The answers of a student for a task, one per round, oldest round first; per part the newest
    //! word of all devices (AnswerMerge.h)
    QVariantList feedback(const QString &taskId, const QString &studentId) const;
    //! How many of the three bars "practised" fills: not at all 0 … much 3; -1 nothing chosen
    Q_INVOKABLE static int practisedFill(int practised);

    // ------------------------------------------------------------ history (phase 3)
    /*!
        What happened in each lesson of a student on a card, newest first (decision
        17.12.2026, as in the trial): per lesson { id (the lesson's closing), entry_id, date,
        round (the closing's id when it began a round), resting (task management rested),
        corrected_at, lines, original (the lines before a correction), feedback (task id →
        { practised, works, done } of the round) }. A line is { task_id, title, kind (new, on,
        done, paused, resumed), until, private, open (points going on unchanged), changes:
        [{ kind ("+" new, "✓" done), point_id, text, private }] }. Public parts come from
        what was given (the public state), private ones from the internal state; a task or
        point reads as it reads now, one that is gone keeps its words. The history follows
        the closings that count (a version not chosen is not in it).
    */
    QVariantList history(const QString &studentId, const QString &cardId) const;
    //! The newest lesson can be corrected: the closing that counts belongs to a lesson (not a
    //! join or a takeover, after which a correction would attach to nothing)
    bool canCorrect(const QString &studentId, const QString &cardId) const;
    //! B1: "Geschafft" of \a taskId can still be taken back (no closing showed it finished)
    bool canReopen(const QString &taskId) const;
    //! \a studentId still has a lesson with this card (not ended)
    bool stillHasLesson(const QString &card, const QString &studentId) const;
    //! What one closing did against its predecessor (the lines of a version to choose from)
    QVariantList closingLines(const QString &closingId) const;

private:
    QString rootCard(const QString &cardId) const;
    QStringList cardFamily(const QString &cardId) const;
    static QString inFamily(const QString &column, const QStringList &family, QVariantList *binds);
    bool isSingle(const QVariantMap &membership) const;
    QStringList studentsOf(const QString &cardId, const QString &onDate = QString());
    int nextPosition(const QString &table, const QString &where, const QVariantList &binds) const;
    bool updateLive(const QString &table, const QString &id, const QVariantMap &fields);
    bool moveRecord(const QString &table, const QString &id, const QString &scope, const QVariantList &binds, int delta);
    static QVariantMap pointRecord(const QVariantMap &row);
    QVariantMap taskRecord(const QVariantMap &row) const;
    //! What the chain of closings of a student on a card says (one analysis for every use)
    struct Chain
    {
        QVariantList rows;          // newest first, in chain order
        bool conflict = false;      // different ends, or a circle no choice has settled (C1)
        QStringList conflictIds;    // the closings the teacher chooses from
        QVariantMap counts;         // the closing whose state counts now (empty: none is clear)
        QVariantMap continueFrom;   // the predecessor of the next closing or correction
        QStringList alsoSettles;    // other ends with the same content the next closing settles
    };
    Chain chain(const QString &studentId, const QString &cardId) const;
    //! What the student's closings on the card say about which tasks a lesson gave
    struct Given
    {
        QSet<QString> tasks;      // running, not private, in the internal state of a closing that gave tasks
        bool readable = true;     // every internal state could be read
        bool allHere = true;      // no closing before these is missing
    };
    Given givenTasks(const QString &studentId, const QString &card) const;
    //! The card's lessons in their order: by date, on one day the closed ones first
    QVariantList lessonRows(const QString &cardId) const;
    //! What changed in one lesson about "dran" (lesson_entry.dran)
    struct LessonMarks
    {
        enum Change { None, Set, Taken, Dropped };
        QString id;
        QString date;
        int state = 0;
        QStringList set;       // marked here
        QStringList taken;     // taken back here by hand
        QStringList dropped;   // gone here because the preparation was discarded
        bool changed = false;  // to be written
        Change change(const QString &id) const;
    };
    QList<LessonMarks> lessonMarks(const QString &cardId) const;
    bool storeMarks(const QList<LessonMarks> &lessons);
    static QStringList addChanges(QStringList marks, const LessonMarks &l);
    //! The marks standing after the lesson \a until, finished tasks included
    static QStringList standing(const QList<LessonMarks> &lessons, int until);
    static int indexOf(const QList<LessonMarks> &lessons, const QString &entryId);
    static int lastUntil(const QList<LessonMarks> &lessons, const QString &date);
    static LessonMarks::Change lastChange(const QList<LessonMarks> &lessons, const QString &id, int after, int until);
    static QStringList discardedOnTheWay(const QList<LessonMarks> &lessons, int from, int to);
    static void notDiscarded(QList<LessonMarks> &lessons, const QString &date, const QStringList &ids);
    static void settleDay(QList<LessonMarks> &lessons, int at, bool stays);
    static void keepShown(QList<LessonMarks> &lessons, int at);
    static void changeMark(QList<LessonMarks> &lessons, int at, const QString &id, LessonMarks::Change to);
    bool cardHasContent(const QString &cardId) const;
    bool mergeCards(const QString &into, const QString &from);
    QVariantList closingRows(const QString &studentId, const QString &cardId) const;
    static QVariantList heads(const QVariantList &rows);
    static QVariantMap lastUndisputed(const QVariantList &rows, const QVariantList &ends, const QSet<QString> &exclude);
    static QVariantMap stateEntry(const QVariantMap &task, const QVariantList &points, bool round);
    static QVariantMap internalEntry(const QVariantMap &task);
    QVariantList internalState(const QString &cardId, const QString &studentId) const;
    //! The lines of a lesson: what \a row did against \a base (history)
    QVariantList linesOf(const QVariantMap &row, const QVariantMap &base) const;

    //! What is stored of the student's answers for a task: round -> what the devices said
    QHash<QString, QList<QJsonObject>> storedAnswers(const QString &taskId, const QString &studentId) const;

    DataService *m_data;
};
