// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QObject>
#include <QUrl>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

namespace Qupil {
class Store;
}

/*!
    Everything the screens read and change, available in QML as the singleton "Data".

    Reads return plain lists/maps for QML. Bind them to "revision" so they
    re-evaluate after any change, also changes that come in from other devices:
        property var lessons: { Data.revision; return Data.lessonsOn(day) }
    All writes go through the Store, so they are recorded for sync.

    Group lessons: notes and pieces exist once per student; copies made
    "for all students" share a group_key and are edited and deleted together
    when forAll is true.
*/
class Practice;

class DataService : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Data)
    QML_SINGLETON

    Q_PROPERTY(int revision READ revision NOTIFY changed FINAL)

public:
    DataService(Qupil::Store *store, QObject *parent);
    ~DataService() override;

    static DataService *instance();
    static DataService *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    int revision() const { return m_revision; }

    // ------------------------------------------------------------ lessons and schedule
    //! Active lessons with a fixed time on a weekday (0 = Monday), with their students
    Q_INVOKABLE QVariantList lessonsOn(int weekday) const;
    Q_INVOKABLE QVariantList irregularLessons() const;
    //! Number of lessons per weekday, Monday first
    Q_INVOKABLE QVariantList lessonCountPerWeekday() const;
    Q_INVOKABLE QVariantMap lesson(const QString &id) const;
    //! Name generated from type, time, location and students (Qupil 1.x rule)
    Q_INVOKABLE QString autoLessonName(int kind, bool irregular, const QString &start, const QString &end,
                                       const QString &location, const QStringList &studentIds) const;
    /*!
        Creates (empty id) or saves a lesson incl. its students. Students who leave
        keep their notes and pieces under the old lesson name. Returns an error text
        or an empty string; the new id is in lastId.
        From a form: loaded and studentsLoaded are what it showed when it was opened; what its
        user left as it was is not written back (OP-108).
    */
    Q_INVOKABLE QString saveLesson(const QString &id, const QVariantMap &fields, const QStringList &studentIds,
                                   const QVariantMap &loaded = {}, const QStringList &studentsLoaded = {});
    Q_INVOKABLE bool deleteLesson(const QString &id);
    Q_PROPERTY(QString lastId READ lastId FINAL)
    QString lastId() const { return m_lastId; }

    // ------------------------------------------------------------ students
    //! All students, sorted by surname; filter matches names and instrument
    Q_INVOKABLE QVariantList students(const QString &filter = {}) const;
    Q_INVOKABLE QVariantMap student(const QString &id) const;
    Q_INVOKABLE QString createStudent(const QVariantMap &fields);
    //! Removes the student with lessons history, notes, pieces and activities
    Q_INVOKABLE bool deleteStudent(const QString &id);
    //! What of the fields a form sends its user changed, against the record as the form loaded it
    /*! Saves what the user of a form changed (OP-108): \a loaded is what it would have sent when it was
        opened. Returns "error" (empty: saved) and, when fields that belong together (Schema::together)
        were changed here and elsewhere, "now": those of the record, for the form to show */
    Q_INVOKABLE QVariantMap saveForm(const QString &entity, const QString &id, const QVariantMap &loaded, const QVariantMap &fields);
    Q_INVOKABLE static QVariantMap changedFields(const QVariantMap &loaded, const QVariantMap &fields);
    //! The student has tasks, lessons or answers of schema 9: not deleted until the archive holds
    //! them (phase 5, S1)
    Q_INVOKABLE bool hasPracticeData(const QString &studentId) const;

    // ------------------------------------------------------------ single lessons kept together
    /*!
        A student with individual lessons on two (or more) days can have them kept together:
        the memberships share a key (membership.shared_key), and notes, plans and pieces of
        any of them show for all. Nothing is copied or moved; a new note or plan belongs to
        the membership whose weekday is its date. Only weekly individual lessons.
    */
    //! The memberships kept together with this one (same student and key), this one first
    Q_INVOKABLE QStringList together(const QString &membershipId) const;
    //! Active weekly individual lessons of a student not kept together yet (other than \a exceptLessonId):
    //! membership id, lesson_id, weekday, start_time, end_time, location, day ("Monday, 15:00")
    Q_INVOKABLE QVariantList togetherCandidates(const QString &studentId, const QString &exceptLessonId = {}) const;
    //! Keeps these memberships together (on) or separate again (off: the whole group of the first)
    Q_INVOKABLE bool keepTogether(const QStringList &membershipIds, bool on);
    //! "Keep separate" on the student's page: the offer does not come again for these lessons
    Q_INVOKABLE bool keepSeparate(const QString &studentId, const QStringList &membershipIds);

    // ------------------------------------------------------------ notes and pieces
    Q_INVOKABLE QVariantList notes(const QString &membershipId) const;
    Q_INVOKABLE QString addNote(const QString &membershipId, const QString &date, const QString &content, bool forAll);
    //! Changes a note from a window that loaded \a loaded (its stored text then; \a loadedPrivate: the
    //! switch "Nur für mich" was on then); goes through the
    //! gate (gateAllows): refused when the note is gone or got text "Nur für mich" meanwhile
    Q_INVOKABLE bool updateNote(const QString &id, const QString &date, const QString &content, bool forAll,
                                const QString &loaded, bool loadedPrivate);
    /*!
        A whole note "Nur für mich" (D-35; test mode, schema 9: the field exists only there).
        Only a note of the lesson's student, and not in group lessons yet (phase 7).
    */
    Q_INVOKABLE bool setNoteVisibility(const QString &membershipId, const QString &id, bool onlyForMe);
    //! A note made from one "Nur für mich" (a copy, a plan) stays private: the whole-note switch
    //! where it is allowed, else as a range; false if neither can keep it private (review round 4)
    Q_INVOKABLE bool keepNotePrivate(const QString &membershipId, const QString &id);
    /*!
        The gate (decision 19.12.2026): every save of a note or plan from a window passes here.
        The last change wins (Leitlinien §3), except: the row \a id is gone; it got a range "Nur
        für mich" since the window loaded \a loaded, or (a note) it has the switch now, did not
        when the window loaded it (\a loadedPrivate) and its text differs; or (with \a forAll)
        another copy has such text the window does not show (S1, S4). Real data know no ranges
        and no switch: there only the first part counts.
    */
    Q_INVOKABLE bool gateAllows(const QString &entity, const QString &id, bool forAll, const QString &loaded,
                                bool loadedPrivate) const;
    //! Why the gate refuses: "" (it does not), "gone" (the row is deleted), "private" (the row got
    //! a range "Nur für mich" since \a loaded, or the switch with another text while the window
    //! loaded it public), "copy" (another copy has such text the window does not show – it would
    //! be lost, S1); for the window's message
    Q_INVOKABLE QString gateRefusal(const QString &entity, const QString &id, bool forAll, const QString &loaded,
                                    bool loadedPrivate) const;
    //! A text taken from note \a noteId (a copy, a plan from it) is kept private: the note is
    //! private now, got a range since \a loaded, or is gone (test mode only; real data: false)
    Q_INVOKABLE bool sourceNowPrivate(const QString &noteId, const QString &loaded) const;
    //! \a current differs from \a loaded and has a range "Nur für mich" (test mode only)
    Q_INVOKABLE bool changedToPrivate(const QString &current, const QString &loaded) const;
    Q_INVOKABLE bool deleteNote(const QString &id, bool forAll);

    // ------------------------------------------------------------ lesson plans
    /*!
        Plans of a membership, earliest first: notes written before a lesson for its date,
        one point per line. Each with "points" (the lines), "shared" (copies in the group),
        "time" (the lesson's start), "when" (e.g. "heute, 14:00"), "today" and "due" (the lesson has begun or is past:
        time to turn the plan into a note).
    */
    Q_INVOKABLE QVariantList plans(const QString &membershipId) const;
    //! Memberships with a plan for that day (yyyy-MM-dd) or for a coming day (from today on)
    Q_INVOKABLE QStringList plannedOn(const QString &date) const;
    //! Blocks of a note or plan (NoteFormat::blocks): [{title, heading (one line, plain),
    //! body (the lines below it), more (how many), text}]
    Q_INVOKABLE QVariantList blocks(const QString &content) const;
    /*!
        Date of the next lesson of a membership (yyyy-MM-dd): after \a after if given, never
        before today, and not today once today's lesson has begun.
    */
    Q_INVOKABLE QString nextLessonDate(const QString &membershipId, const QString &after = {}) const;
    //! An ended lesson: its last lesson day before the end ("Stunde nachtragen"); "" if none
    Q_INVOKABLE QString lastLessonBeforeEnd(const QString &membershipId) const;
    //! New plan (empty id; added to one that exists for that date) or changed one; returns its id.
    //! A changed one goes through the gate with \a loaded (its stored text when the window loaded it)
    Q_INVOKABLE QString savePlan(const QString &membershipId, const QString &id, const QString &date,
                                 const QString &content, bool forAll, const QString &loaded);
    Q_INVOKABLE bool deletePlan(const QString &id, bool forAll);
    //! Moves a plan to the next lesson (added to a plan there); returns the new date, empty on error
    Q_INVOKABLE QString postponePlan(const QString &id, bool forAll);
    /*!
        After the lesson: \a noteContent becomes the note of the plan's date (for all
        students if \a forAll), \a rest (what was not covered) stays a plan for the next
        lesson; nothing left: the plan is gone. Returns the note's id, empty on error.
    */
    //! \a loaded: the plan's content as the sheet loaded it (a plan made private meanwhile is refused)
    Q_INVOKABLE QString planToNote(const QString &planId, const QString &noteContent, const QString &rest, bool forAll,
                                   const QString &loaded);

    //! stateFilter -1 = all
    Q_INVOKABLE QVariantList pieces(const QString &membershipId, int stateFilter = -1) const;
    //! Count per state (index = state) plus "all" at index 5
    Q_INVOKABLE QVariantList pieceCounts(const QString &membershipId) const;
    Q_INVOKABLE QString addPiece(const QString &membershipId, const QVariantMap &fields, bool forAll);
    Q_INVOKABLE bool updatePiece(const QString &id, const QVariantMap &fields, bool forAll);
    Q_INVOKABLE bool deletePiece(const QString &id, bool forAll);
    //! How many students currently share notes/pieces of this membership's lesson
    Q_INVOKABLE int groupSize(const QString &membershipId) const;
    //! Whom "for all" reaches when this note, plan or piece is changed or deleted: who has it, not who is new since
    Q_INVOKABLE int reached(const QString &entity, const QString &id) const;
    Q_INVOKABLE QStringList composers() const;

    Q_INVOKABLE QVariantList activities(const QString &studentId) const;
    Q_INVOKABLE QVariantList loans(const QString &studentId) const;

    // ------------------------------------------------------------ events
    Q_INVOKABLE QVariantList events() const;
    Q_INVOKABLE QVariantMap event(const QString &id) const;
    //! Pieces "ready to perform" not yet in this event, one entry per group piece
    Q_INVOKABLE QVariantList readyPieces(const QString &eventId) const;
    //! The students who play a piece (its copies in their lessons, current lessons
    //! first): piece_id, membership_id, student_id, name
    Q_INVOKABLE QVariantList pieceCopies(const QString &groupKey) const;
    Q_INVOKABLE bool deleteEvent(const QString &id);
    Q_INVOKABLE bool addToProgramme(const QString &eventId, const QStringList &pieceIds);
    Q_INVOKABLE bool addExternal(const QString &eventId, const QVariantMap &fields);
    Q_INVOKABLE bool removeFromProgramme(const QString &itemId);
    Q_INVOKABLE bool reorderProgramme(const QString &eventId, const QStringList &itemIds);
    /*!
        Planned (0) or done (1). When done, optionally enters the event as an
        activity for every performer and marks the performed pieces finished.
    */
    Q_INVOKABLE bool setEventState(const QString &id, int state, bool addActivities, bool finishPieces);

    // ------------------------------------------------------------ notices
    //! Birthdays from today on (days ahead), with age and days until
    /*!
        Birthdays from daysBack days ago to daysAhead days ahead, in order of the date:
        days < 0 had their birthday, 0 today, > 0 coming. greeted: "Gratuliert" was ticked
        for that birthday.
    */
    Q_INVOKABLE QVariantList birthdays(int daysAhead, int daysBack = 0) const;
    /*!
        A student's birthday as it matters for the lesson (Qupil::Birthday): kind "today" or
        "past" (since the last lesson), with date, turns, days and forename; empty when
        there is none, when it was ticked off (greetBirthday) or birthdays are switched off.
    */
    Q_INVOKABLE QVariantMap birthdayNote(const QString &studentId) const;
    //! "Congratulated": the birthday note of the student is gone until the next birthday
    Q_INVOKABLE void greetBirthday(const QString &studentId);
    //! mode 0: shown on the start page; 1: every lesson; 2: lessons of one student
    Q_INVOKABLE QVariantList reminders() const;
    //! Active lessons to choose for a lesson reminder: id, name, kind, weekday, time, minutes,
    //! title (the student for an individual lesson with an automatic name, the first names of a
    //! small group, else the name), students (full names), initials, day ("Di"), dayLong, label
    Q_INVOKABLE QVariantList reminderLessons() const;
    Q_INVOKABLE QVariantList recitalCandidates() const;
    /*!
        Students who should play in an ensemble (ensemble_expected) but have no
        ongoing ensemble activity: { candidates: [...], active: n }
    */
    Q_INVOKABLE QVariantMap ensembleCandidates() const;

    // ------------------------------------------------------------ practice book (DataServiceTasks.cpp)
    /*!
        Students coupled with the practice book app get tasks instead of shared notes: one
        record each, title and hints (one per line), kind 0 practise / 1 to-do. A task belongs
        to the lesson of its date; an open one moves on to the next lesson (since: the lesson
        it was first given in). Notes stay private as they are.
    */
    //! The active coupling of a student ({} when not coupled). With two of them: the one that takes
    //! answers, else the newest, with what both say of the student (allow_*, practice_days)
    Q_INVOKABLE QVariantMap coupling(const QString &studentId) const;
    Q_INVOKABLE bool isCoupled(const QString &studentId) const;
    //! What the teacher lets the student send: \a what is allow_feedback, allow_questions or allow_days
    Q_INVOKABLE bool allowInBooklet(const QString &studentId, const QString &what, bool allowed);
    //! A new coupling of the student ("" when it cannot be saved)
    QString startCoupling(const QString &studentId, QVariantMap fields);
    //! Ends these couplings of the student; \a confirmed: their links are known to be gone
    bool endCouplings(const QString &studentId, const QStringList &ids, bool confirmed);
    /*!
        Every coupling of the student whose share may still work: the active one and ended
        ones whose share was not confirmed gone (ended without the Nextcloud). Newest first.
    */
    QVariantList openLinks(const QString &studentId) const;
    //! Coupled, or ended without confirming that the link is gone: the student is not deleted (D-33)
    Q_INVOKABLE bool linkMayRemain(const QString &studentId) const;
    //! All active couplings (the booklets to write)
    QVariantList couplings() const;
    //! All tasks of a student, in all their lessons
    QVariantList studentTasks(const QString &studentId) const;
    //! Tasks of a membership (and those kept together with it), newest lesson first:
    //! id, date, since, title, hints (list), kind, position, closed, feedback (map), shared
    Q_INVOKABLE QVariantList tasks(const QString &membershipId) const;
    Q_INVOKABLE QVariantList tasksOn(const QString &membershipId, const QString &date) const;
    //! Open tasks of earlier lessons (they move on to the lesson of \a date when it is saved)
    Q_INVOKABLE QVariantList openTasksBefore(const QString &membershipId, const QString &date) const;
    /*!
        The tasks of the lesson on \a date as the editor has them, in this order: maps with
        id (empty: new), title, hints (list or text, one per line), kind, closed (bool).
        loaded: the tasks as the editor showed them; those of that date missing from the list are
        deleted, and of the others only what was changed is written (OP-110). Open ones of
        earlier lessons in the list move to this date. forAll: new tasks for every student of the group
        (each their own, with its own feedback), changes to all copies.
    */
    Q_INVOKABLE bool saveTasks(const QString &membershipId, const QString &date, const QVariantList &tasks, bool forAll,
                               const QVariantList &loaded = {});
    //! Done (today) or open again
    Q_INVOKABLE bool closeTask(const QString &id, bool closed);
    Q_INVOKABLE bool deleteTask(const QString &id, bool forAll);
    /*!
        After the lesson, for a coupled student: what was covered of the plan becomes tasks of
        the plan's lesson (a block: its heading the title, its lines the hints; a plain point:
        a task of its own), the rest stays planned for the next lesson.
    */
    //! \a loaded: the plan's content as the sheet loaded it; a plan changed meanwhile is refused
    //! (it may have been marked private elsewhere, review round 5)
    Q_INVOKABLE bool planToTasks(const QString &planId, const QString &covered, const QString &rest, bool forAll,
                                 const QString &privateNote, const QString &loaded);
    //! Blocks of a plan or note as tasks for the editor: [{ title, hints }] (a block: its
    //! heading and lines; plain points: one task each)
    Q_INVOKABLE QVariantList blocksAsTasks(const QString &content) const;
    //! Tasks back into plan blocks (heading bold, hints as lines, an empty line between)
    Q_INVOKABLE QString tasksAsBlocks(const QVariantList &tasks) const;
    //! What is left of a plan after the lesson: planned for the next lesson (empty: the plan goes)
    //! (through the gate with \a loaded, the plan as the window loaded it)
    Q_INVOKABLE bool finishPlan(const QString &planId, const QString &rest, bool forAll, const QString &loaded);
    //! Adds \a text to the note of that lesson (a new note if there is none)
    Q_INVOKABLE bool appendToNote(const QString &membershipId, const QString &date, const QString &text, bool forAll);
    //! The student's questions from the practice book, newest first: id, text, at (ms),
    //! date (ISO), read (bool)
    Q_INVOKABLE QVariantList questions(const QString &studentId) const;
    //! As they are stored, oldest first, of all the student's couplings: once each, read when one says so
    QJsonArray storedQuestions(const QString &studentId, bool ofEndedToo = false) const;
    //! Those not marked as read yet, oldest first
    Q_INVOKABLE QVariantList openQuestions(const QString &studentId) const;
    //! Marks the question with this id as read, without an id all questions of the student
    //! (they stay in the practice book sheet)
    Q_INVOKABLE bool markQuestionsRead(const QString &studentId, const QString &questionId = {});
    //! The devices that have this student's booklet, as far as they said so:
    //! { connected, left (counts), since, leftDate, lastAnswer (ISO dates, "" unknown) }.
    //! Kept on this device only (each of the teacher's devices reads it from the folder).
    Q_INVOKABLE QVariantMap couplingDevices(const QString &studentId) const;
    //! \a unread: devices whose files cannot be read just now, they stay as they are known
    //! \a couplingId: which of the student's couplings; empty: the newest
    bool setCouplingDevices(const QString &studentId, const QVariantList &devices, const QStringList &unread = {}, const QString &couplingId = {});
    //! The student's answers from the practice book: feedback per task id ({practiced,
    //! works, done, at} as BookletInbox puts it together from all devices; an older one than
    //! the stored never wins) and questions (they replace the stored ones; what is marked as
    //! read here stays so). True only when something new was stored; \a kept: false when it
    //! could not be stored – then no file it came in may be deleted
    bool applyFeedback(const QString &studentId, const QVariantMap &feedback, const QVariantList &questions, bool *kept = nullptr);
    /*!
        What the student's practice book shows (format 1, docs/student-app.md): the next
        lessons, open tasks with the student's answers,
        pieces in progress or ready, coming events the student plays in. Never notes, other
        students, contact data. Empty when the student is not coupled. couplingId: the folder it
        is for, when the student has two couplings; empty: the newest.
    */
    QJsonObject bookletContent(const QString &studentId, const QString &couplingId = {}) const;
    /*!
        The same for the task model of schema 9 (format 2, "Das läuft"): per card the tasks of
        the published state with their public points, the round answers belong to, the answers of
        that round and the practice days. Only from Practice::studentState(). Empty when the
        student is not coupled, on schema 8, or when bookletReady() is false.
    */
    QJsonObject practiceBooklet(const QString &studentId, const QString &couplingId = {}) const;
    //! What goes into the student's folder, one file per format, the one new student apps read
    //! first. Empty: nothing is written now
    QList<QJsonObject> bookletContents(const QString &studentId, const QString &couplingId = {}) const;
    //! False while a card's state cannot be told (a broken chain of closings): the files the
    //! student has stay as they are, never an empty one instead (OP-10)
    bool bookletReady(const QString &studentId) const;
    /*!
        The student's answers in the task model: \a answers ({task, round, practised, works,
        done, at}; from old apps {name} instead of task and round) of all devices together. Per
        part the newest word counts, a missing part says nothing; they go to their round or
        nowhere. \a days ({ISO day: {on, at}}): the days the
        student practised, the newer word per day counts. Every answer is stored, whichever
        came first; true when what is shown changed. \a kept as with applyFeedback(), false also
        when an answer is for a task or a lesson this device has not heard of yet
    */
    bool applyAnswers(const QString &studentId, const QVariantList &answers, const QVariantMap &days, bool *kept = nullptr);
    //! The days marked as practised since the last lesson of the card:
    //! { since (ISO day of that lesson, "" none), days (ISO days, oldest first) }
    Q_INVOKABLE QVariantMap practiceDays(const QString &studentId, const QString &cardId) const;   // {since, days (ISO), text}
    //! For the pop-up at the start of a lesson: what the student answered in the practice book
    //! (open tasks with an answer, unread questions of the last two weeks), one line each; "" if nothing
    QString bookletSummary(const QString &studentId) const;

    // ------------------------------------------------------------ sheet music library
    //! mode 0 all, 1 available, 2 lent; filter matches author, title, publisher, borrower
    Q_INVOKABLE QVariantList libraryItems(int mode = 0, const QString &filter = {}) const;
    //! Index for new sheet music: one more than the highest
    Q_INVOKABLE int nextLibraryNumber() const;
    Q_INVOKABLE int lentCount() const;
    //! \a since: the day it was lent (empty: today; undoing a return keeps the old day)
    Q_INVOKABLE bool lendLibraryItem(const QString &itemId, const QString &studentId, const QString &since = {});
    Q_INVOKABLE bool returnLibraryItem(const QString &itemId);
    Q_INVOKABLE QStringList libraryAuthors() const;
    Q_INVOKABLE QStringList libraryPublishers() const;

    // ------------------------------------------------------------ instruments
    /*!
        Students with their instruments: { students: [...], byInstrument: [...],
        bySize: [...], rentalCount, nextSizeCount }
    */
    Q_INVOKABLE QVariantMap instrumentOverview() const;

    // ------------------------------------------------------------ address book import (CSV)
    /*!
        Reads a CSV file: { headers, count, error, suggested: { field: column } } with the
        fields forename, surname, birthday, street, zip, city, email, phone, mobile.
        error: "open" or "separator".
    */
    Q_INVOKABLE QVariantMap readCsv(const QUrl &file, bool utf8) const;
    //! One new student per row; mapping: field → column (-1 = not imported). Returns how many.
    Q_INVOKABLE int importCsv(const QUrl &file, bool utf8, const QVariantMap &mapping);

    // ------------------------------------------------------------ archives (read-only records)
    Q_INVOKABLE QVariantList studentArchive() const;
    Q_INVOKABLE QVariantList eventArchive() const;

    // ------------------------------------------------------------ settings and lists
    Q_INVOKABLE QVariant setting(const QString &key, const QVariant &fallback = {}) const;
    Q_INVOKABLE bool setSetting(const QString &key, const QVariant &value);
    //! JSON list settings: genres, locations, instrument_sizes
    Q_INVOKABLE QStringList listSetting(const QString &key) const;
    Q_INVOKABLE QStringList instrumentNames() const;
    //! The instruments offered for students (the list in this order)
    Q_INVOKABLE QStringList instrumentChoices() const;
    Q_INVOKABLE bool setInstrumentChoices(const QStringList &names);
    //! Default lists in the UI language if this database has none yet
    Q_INVOKABLE void ensureDefaults();

    // ------------------------------------------------------------ additive practice tasks
    //! True only in the isolated test-mode database (schema 9); productive schema 8 stays off
    Q_INVOKABLE bool practiceTasksAvailable() const;
    //! Tasks of a lesson card (membership) with their points, in display order
    Q_INVOKABLE QVariantList practiceTasks(const QString &membershipId) const;
    //! Creates (id empty) or updates a task and its points; returns the task id or empty
    Q_INVOKABLE QString savePracticeTask(const QString &studentId, const QString &membershipId,
                                         const QString &id, const QString &title, const QVariantList &points,
                                         const QVariantMap &base = QVariantMap());
    //! Moves one practice task one step up/down on its lesson card (order = priority)
    Q_INVOKABLE bool movePracticeTask(const QString &membershipId, const QString &id, int delta);
    //! Removes one practice task with its points (tombstones)
    Q_INVOKABLE bool deletePracticeTask(const QString &membershipId, const QString &id);
    //! Finishes the lesson of a card on \a date: documents the current task/point state as an
    //! immutable history entry. Returns the entry id; repeating the same card and day returns
    //! the existing id without creating a second entry.
    Q_INVOKABLE QString completePracticeLesson(const QString &studentId, const QString &membershipId,
                                               const QString &date, const QString &entryId = QString());
    //! \a text with every part marked "Nur für mich" where ranges are on (test mode); unchanged
    //! on real notes
    Q_INVOKABLE QString markedPrivate(const QString &text) const;
    //! \a text has a range "Nur für mich" (test mode; real notes have none)
    Q_INVOKABLE bool hasPrivate(const QString &text) const;
    //! Finished lessons of a lesson card, newest first:
    //! id, student_id, membership_id, date, completed_at, tasks [{ id, title, position, points }]
    Q_INVOKABLE QVariantList practiceLessons(const QString &membershipId) const;

    // ------------------------------------------------------------ teacher screen, phase 3 (test mode)
    /*!
        What the task card of a lesson needs besides the tasks: { available, enabled ("Aufgaben
        verwenden"), managed (task management active: card on or the student coupled), coupled,
        since (the day of the lesson that began the running round), conflict (two devices closed
        differently), pauseOver (ids of paused tasks whose "until about" has come), unclosed (the
        day of a lesson saved in the window but not closed, today or before) }.
    */
    Q_INVOKABLE QVariantMap practiceCardInfo(const QString &membershipId) const;
    //! "Aufgaben verwenden" of the lesson's card (D-36)
    Q_INVOKABLE bool setPracticeTasksEnabled(const QString &membershipId, bool on);
    /*!
        The history of the lesson's card for its student, newest first (Practice::history),
        each entry with its date, the lesson's note ({ id, content, private }) and
        "correctable" (only the newest lesson can be corrected, decision 17.12.2026).
    */
    Q_INVOKABLE QVariantList practiceHistory(const QString &membershipId) const;
    /*!
        A deliberate state change from the task card: \a state "run", "pause" (with an "until
        about" day or empty), "done" or "plan". Only a task of the lesson's card.
    */
    Q_INVOKABLE bool setPracticeTaskState(const QString &membershipId, const QString &taskId, const QString &state,
                                          const QString &until = {});
    /*!
        The lesson of a card on a day as "+ Stunde" and "Vorbereiten" see it: { entry_id, state
        (0 prepared, 1 held, 2 cancelled; -1 none yet), closed (closed for the student), due (ids
        of tasks planned for it), note_id, plan_id, prepared (only prepared, not written down) }. \a entryId "new": another lesson on a day
        whose lesson is closed (OP-59), with the marks standing then.
    */
    Q_INVOKABLE QVariantMap practiceLesson(const QString &membershipId, const QString &date,
                                           const QString &entryId = QString()) const;
    /*!
        Saves the window "+ Stunde" (decision 17.12.2026: "Speichern" only saves, "Stunde
        abschließen" publishes). \a draft: { tasks: [{ id (empty or "new:…" for a new task),
        title, ticked (finished), state ("run" or "pause"), until, points: [{ id (empty for a
        new point), text, done, priv }] }] }. The changes are applied in one batch; \a noteId
        (the lesson's note, may be empty) is linked to the lesson. With \a close the lesson is
        closed (Practice::closeLesson). \a entryId: the lesson the window was opened for (two
        lessons on one day stay two, I-15); empty: the lesson of that day, or a new one. A
        lesson after the end of the student's membership gets nothing. Returns the lesson's
        entry id, empty on failure.
    */
    Q_INVOKABLE QString savePracticeLesson(const QString &studentId, const QString &membershipId, const QString &date,
                                           const QVariantMap &draft, const QString &noteId, bool close,
                                           const QString &entryId = {});
    //! "Vorbereiten": the tasks planned for the lesson on \a date and the plan linked to it
    Q_INVOKABLE bool savePracticePreparation(const QString &membershipId, const QString &date, const QStringList &due,
                                             const QString &planId, const QString &entryId = QString(),
                                             const QVariant &loadedDue = QVariant());
    /*!
        The cards of what is prepared (OP-58): the plans() of the lesson, each with { tasks (the
        chosen tasks in the shape of blocks(), with id and points: the open ones), entry (the prepared
        lesson), next ("lesson": today or before, "Stunde daraus machen"; "postpone": the lesson
        of that day is closed; "": only prepared) }. A preparation with chosen tasks and no text
        is a card of its own (id empty). Without task management: plans() as they are.
    */
    Q_INVOKABLE QVariantList practicePreparations(const QString &membershipId) const;
    //! Moves a preparation (its text \a planId, may be empty, and the prepared lesson of \a date
    //! with its marks) to the next lesson; returns the new date, empty on failure
    Q_INVOKABLE QString postponePreparation(const QString &membershipId, const QString &date, const QString &planId);
    //! Discards a preparation: its text and the prepared lesson with the marks chosen for it
    Q_INVOKABLE bool discardPreparation(const QString &membershipId, const QString &date, const QString &planId);
    //! Whether discarding takes the marks ("dran") away too: only from a lesson not written down
    //! yet (what the question before it says, OP-87)
    Q_INVOKABLE bool discardClearsMarks(const QString &membershipId, const QString &date) const;
    //! \a more below the note \a text, as a plan joins another (an empty line between blocks)
    Q_INVOKABLE QString joinedNote(const QString &text, const QString &more) const;
    /*!
        "Stunde daraus machen" for a lesson that has a note (question 1 A, 22.12.2026): \a content
        (the note with what was taken over below it) becomes the note, \a rest stays planned for
        the next lesson. Both through the gate, both or neither.
    */
    Q_INVOKABLE bool planIntoNote(const QString &planId, const QString &noteId, const QString &content, const QString &rest,
                                  const QString &loadedPlan, const QString &loadedNote, bool loadedPrivate);
    //! A correction of the newest lesson (A1): only \a additions marked as really given come in
    Q_INVOKABLE QString correctPracticeLesson(const QString &studentId, const QString &membershipId,
                                              const QStringList &additions);
    /*!
        What a correction can add (A1): public tasks and points of the card that the newest
        lesson did not give, each { id, kind ("task" or "point"), title (of the task), text,
        task_id, new_task (the task itself was not given: a point needs its task) }.
        The teacher marks which were really given in that lesson.
    */
    Q_INVOKABLE QVariantList practiceCorrectionCandidates(const QString &membershipId) const;
    /*!
        Two devices closed differently: the versions to choose from, newest first, each
        { id, closed_at, date, lines } (lines as in the history); empty without a conflict.
    */
    Q_INVOKABLE QVariantList practiceConflict(const QString &membershipId) const;
    Q_INVOKABLE QString choosePracticeVersion(const QString &studentId, const QString &membershipId,
                                              const QString &closingId);

    // ------------------------------------------------------------ generic
    Q_INVOKABLE QVariantMap get(const QString &entity, const QString &id) const;
    //! Membership with its lesson and the students currently in that lesson
    Q_INVOKABLE QVariantMap membershipInfo(const QString &membershipId) const;
    Q_INVOKABLE QString create(const QString &entity, const QVariantMap &fields);
    Q_INVOKABLE bool update(const QString &entity, const QString &id, const QVariantMap &fields);
    Q_INVOKABLE bool remove(const QString &entity, const QString &id);

    // ------------------------------------------------------------ text helpers
    //! Note HTML for display: only the body, colours readable on the current background
    //! A lesson note (also old HTML) as simple HTML for showing or editing; markColor: marked text
    Q_INVOKABLE QString noteHtml(const QString &note, const QString &markColor = {}) const;
    //! A lesson note without formatting, shortened with "…" to maxLength
    Q_INVOKABLE QString plainText(const QString &note, int maxLength = 0) const;
    //! The note as plain text with its lines kept (no markup, no empty lines at the ends)
    Q_INVOKABLE QString plainLines(const QString &note) const;
    //! A note as a message for the student ("Homework of Tue, 17.11.2026" and the text,
    //! lines and empty lines kept, without mark-up): shared through the system's menu
    Q_INVOKABLE QString homeworkText(const QString &note, const QString &date) const;
    //! The homework of note \a noteId as it is now: "" once it is "Nur für mich" or deleted
    //! (sharing from a menu opened before, review round 5)
    Q_INVOKABLE QString shareableHomework(const QString &noteId) const;
    //! "Wed, 07.10.2026" style date in the UI language
    Q_INVOKABLE QString formatDate(const QString &iso, bool withWeekday = false) const;
    //! Today (ISO) and now, as shown: a fixed Tuesday in the screenshots, see Clock
    Q_INVOKABLE QString today() const;
    Q_INVOKABLE QDateTime now() const;
    //! "Wednesday, 14 October" in the UI language
    Q_INVOKABLE QString dayHeading(const QDateTime &when) const;
    Q_INVOKABLE int ageOn(const QString &birthday, const QString &onDate = {}) const;

signals:
    void changed();

private:
    friend class DocumentService;   // documents read the same data
    //! An answer said then for something that is not known here can still find it later (another
    //! device of the teacher made it); after the days answers are kept, it does not
    bool mayStillCome(double saidAt) const;
    friend class BookletService;
    double answersWaitSince() const;   // that long (ms)
    // The practice book: the lessons that count, everything but the tasks (both formats), and
    // format 1 made from the task model for student apps from before it
    QStringList bookletMemberships(const QString &studentId) const;
    QJsonObject bookletFrame(const QVariantMap &coupling, const QStringList &memberships) const;
    QJsonObject practiceBookletForOldApps(const QString &studentId, const QString &couplingId) const;
    QVariantList activeCouplings(const QString &studentId) const;
    //! The active ones, then those that have ended and were there beside them: all say what is the student's
    QVariantList couplingsTogether(const QString &studentId) const;
    //! Whether \a coupling was a new start: \a other had ended, and the device that coupled knew it
    bool startedAfter(const QVariantMap &coupling, const QVariantMap &other) const;
    QVariantMap couplingOfBooklet(const QString &studentId, const QString &couplingId) const;
    friend class Practice;          // the task model of schema 9 works on the same store

    QVariantList rows(const QString &sql, const QVariantList &binds = {}) const;
    QVariant scalar(const QString &sql, const QVariantList &binds = {}) const;
    QVariantList activeMembers(const QString &lessonId) const;
    bool isActiveMember(const QString &lessonId, const QString &studentId) const;
    QVariantMap lessonSummary(const QVariantMap &row, bool withDetails) const;
    QStringList groupCopies(const QString &entity, const QString &id) const;
    QStringList everyCopy(const QString &entity, const QString &id) const;
    QStringList activeMembershipsOfSameLesson(const QString &membershipId) const;
    //! onDate: the day the ages are of (empty: today)
    QString performers(const QString &groupKey, const QString &onDate, qint64 playedAt = 0) const;
    QString performerLine(const QVariantList &people, const QString &onDate) const;
    static bool isPast(const QVariantMap &event);
    qint64 playedAt(const QVariantMap &event) const;
    bool writeChanged(const QString &entity, const QStringList &copies, const QString &date, const QString &content, const QString &loaded);
    QVariantMap programmeRow(const QVariantMap &event, const QVariantMap &item) const;
    QVariantMap planOn(const QString &membershipId, const QString &date, const QString &except) const;
    QString planInto(const QString &membershipId, const QString &date, const QString &except, const QString &text, const QString &groupKey);
    bool keepProgrammes(const QString &studentId);
    bool endMembership(const QString &membershipId, const QString &lessonName);
    //! The lesson of \a card on \a date for a window without a lesson id: the open one first
    QString lessonOfDay(const QString &card, const QString &date) const;
    //! That day's lesson when it is only prepared (not written down, not closed), else empty
    QString preparedLesson(const QString &card, const QString &date) const;
    static bool onlyPrepared(const QVariantMap &entry);
    //! \a planId is a plan of \a student (or empty)
    bool planOf(const QString &planId, const QString &student) const;
    //! The lesson of \a date has begun (without a fixed time: the day is over)
    bool lessonBegun(const QString &membershipId, const QString &date) const;
    //! "heute, 14:00" or the date with the lesson's time
    QString lessonWhen(const QString &membershipId, const QString &date) const;
    //! The marks of a window without tasks deleted meanwhile; \a ok false with one of another card
    QStringList dueOf(const QStringList &due, const QString &card, const QString &student, const QSet<QString> &ours,
                      bool *ok) const;
    //! \a entryId is a lesson (not cancelled) of \a card on \a date
    bool isLessonOf(const QString &entryId, const QString &card, const QString &date) const;
    //! The student no longer has the lesson on \a date (end_date: the first day without)
    static bool lessonEnded(const QVariantMap &membership, const QString &date);
    //! The student does not have the lesson yet on \a date (start_date: the first day with)
    static bool lessonNotYet(const QVariantMap &membership, const QString &date);
    //! The card and student of \a membershipId, and whether its card may change (not ended)
    bool practiceWritable(const QString &membershipId, QString *card, QString *student) const;

    //! The one of together(\a membershipId) whose lesson is on the weekday of \a date (else \a membershipId)
    QString membershipOn(const QString &membershipId, const QString &date) const;
    QString nextDateOf(const QString &membershipId, const QString &after) const;
    //! "?, ?, ?" for an IN (…) with \a n values
    static QString placeholders(qsizetype n);
    //! "Mo 15:00" (short) or "Monday, 15:00"
    QString dayAndTime(int weekday, const QString &time, bool longDay) const;
    QString joinedList(const QStringList &items) const;
    void bump();

    Qupil::Store *m_store;
    Practice *m_practice;   // the schema-9 task model (test mode); owned
    int m_revision = 0;
    //! Reads that failed: lists (rows()) and single records (Store::get)
    int failedReads() const;
    mutable int m_failedReads = 0;
    QString m_lastId;
};
