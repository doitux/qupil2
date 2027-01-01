// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// New or changed lesson note with bold, italic, underline and marking (colour
// chosen under Appearance).
// In group lessons it can be saved for all students of the lesson.
// Also the plan of a lesson (editPlan) and a note made from a plan (fromPlan).
// Test mode with tasks (phase 3): "+ Stunde" is this window with the lesson's tasks above the
// note, "Speichern" (only saves) and "Stunde abschließen" (publishes); "Vorbereiten" is the
// plan with the tasks to mark as due (decisions 17.12.2026). A card without task management
// keeps the plain note window (3A).

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Sheet {
    id: editor

    property string membershipId
    property string noteId
    //! The lesson's tasks above the note (test mode, task management on, a single lesson)
    property bool withTasks: false
    property string studentId
    //! "Nur für mich" (D-35): whole notes and marked ranges, in test mode (schema 9) only –
    //! older devices know neither, so it waits for the release (phase 6)
    readonly property bool privateAllowed: App.testMode && Data.practiceTasksAvailable() && !plan && singleLesson
                                           && groupSize === 1
    property bool notePrivate: false
    //! "Nur für mich" as the window loaded it: only a change in the window is written (another
    //! device may have made the note private meanwhile, S4, review round 5)
    property bool loadedPrivate: false
    //! The note's stored text when the window loaded it: a range "Nur für mich" added elsewhere
    //! meanwhile refuses the old text (S4, round 6)
    property string loadedStored
    //! The plan's stored text when the window loaded it (the gate refuses an old text over a
    //! range "Nur für mich" added elsewhere, or a plan deleted meanwhile; review round 6)
    property string loadedPlan
    //! The lesson of that day is already closed: no second closing (I-09)
    property bool lessonClosed: false
    //! "Vorbereiten" of a lesson that is prepared already: "Verwerfen" also without a text
    property bool preparedLesson: false
    //! The lesson the window was opened for (two on one day stay two, I-15)
    property string lessonEntry
    property string date
    property bool forAll: true
    property var info: ({})
    //! Date of the note whose text a new note started with ("" if none)
    property string copiedFrom
    //! The line above the text instead of the one for a copied note
    property string copiedText
    //! "Neue Notiz aus dieser": the older note and its text as loaded – made private or deleted
    //! meanwhile, the new note is kept private (Data.sourceNowPrivate, review round 6)
    property string copiedSource
    property string copiedLoaded
    //! A lesson plan instead of a note (planId: the plan changed, "" for a new one)
    property bool plan: false
    property string planId
    //! A note made from a plan: the plan, and what stays planned (one point per line)
    property string fromPlanId
    //! The plan's content when the note from it was started (a plan made private meanwhile is refused)
    property string fromPlanLoaded
    property string rest

    readonly property int groupSize: info.groupSize || 1
    //! Whom "for all" reaches: a new note or plan the group, one that is there those who have it
    readonly property bool changes: plan ? planId !== "" : noteId !== ""
    readonly property int reached: {
        if (!changes || Data.revision < 0)
            return groupSize
        return plan ? Data.reached("plan", planId) : Data.reached("note", noteId)
    }
    //! A single lesson (a group with one student now is still a group: its notes are for all, phase 7)
    readonly property bool singleLesson: info.kind === 1
    //! Qupil is quitting: the editor closing then keeps its draft
    property bool quitting: false
    //! Opened again with a draft: the line above the text has no "Clear" ("Cancel" drops it)
    property bool draft: false

    //! The day a new note is for (editLesson); empty: today
    property string dayAsked
    //! edit() called by editPlan, copy or fromPlan: no lesson window (its note must not be
    //! taken over: the plan or the copy is a text of its own)
    property bool notLesson: false
    //! A note from a plan keeps the plan's day (planToNote takes it); in the lesson window and
    //! "Vorbereiten" choosing a day opens that day's lesson (pickDate)
    readonly property bool dateLocked: fromPlanId !== ""
    //! An ended lesson (decision 18.12.2026, A): ticks, "geschafft", the note and closing only
    property bool lessonEnded: false
    //! What the window showed when it was loaded: a new day is chosen only before anything changed
    property string loadedNote
    property string loadedDate
    property string loadedTasks
    //! The note as it stands in the window, as it would be saved
    function currentText() { return formatter.markup() }
    //! For a note or plan that is there: the stored text and no day where the window changed nothing –
    //! then nothing of it is written, another device may have changed it meanwhile (S1)
    function textToSave(stored) { return formatter.markup() === loadedNote ? stored : formatter.markup() }
    function dayToSave() { return date === loadedDate ? "" : date }
    //! Refused at the gate (OP-54) the window closes with the reason; not written, it stays with the text
    function refuse(reason, text) {
        if (reason === "")
            notSaved()
        else
            Nav.toast(text)
    }
    function changed() {
        return formatter.markup() !== loadedNote || (withTasks && lessonTasks.snapshot() !== loadedTasks)
    }
    //! The lesson window and "Vorbereiten": choosing a day opens that day's lesson (or plan) in
    //! the same window – before anything was changed, so nothing typed is lost (review round 3)
    function pickDate(value) {
        const day = value || Data.today()
        if (day === date)
            return true
        if (!withTasks) {
            date = day
            return true
        }
        if (changed()) {
            Nav.toast(qsTrId("practice.lesson.date_first"))
            return false
        }
        const member = Data.get("membership", membershipId)
        if (member.end_date && day >= member.end_date) {
            Nav.toast(qsTrId("practice.lesson.date_after_end"))
            return false
        }
        // Nor a day before the lesson began (start_date: the first day with, review round 4)
        if (member.start_date && day < member.start_date) {
            Nav.toast(qsTrId("practice.lesson.date_before_start"))
            return false
        }
        if (plan) {
            const p = Data.plans(membershipId).find(x => x.date === day)
            planId = p ? p.id : ""
            noteText.text = p ? Data.noteHtml(p.content || "", Theme.noteMark) : ""
            date = day
            setupTasks(true)
        } else {
            noteId = ""
            notePrivate = false
            noteText.text = ""
            date = day
            setupTasks(false)
        }
        rememberLoaded()
        return true
    }
    function rememberLoaded() {
        loadedPrivate = notePrivate
        loadedStored = noteId ? (Data.get("note", noteId).content || "") : ""
        loadedPlan = plan && planId ? (Data.get("plan", planId).content || "") : ""
        loadedNote = formatter.markup()
        loadedDate = plan ? (planId ? Data.get("plan", planId).date || "" : "") : noteId ? Data.get("note", noteId).date || "" : ""
        loadedTasks = withTasks ? lessonTasks.snapshot() : ""
    }
    //! The lesson window of an earlier day (a lesson saved but not closed): that lesson
    property string entryAsked
    function editLesson(membership, day, entry) {
        dayAsked = day
        entryAsked = entry || ""
        edit(membership, "")
    }
    function edit(membership, note) {
        membershipId = membership
        noteId = note
        draft = false
        copiedFrom = ""
        copiedText = ""
        copiedSource = ""
        copiedLoaded = ""
        plan = false
        planId = ""
        fromPlanId = ""
        rest = ""
        info = Data.membershipInfo(membership)
        const defaultForAll = Data.setting("save_for_all_students", 1) !== 0
        notePrivate = false
        lessonClosed = false
        if (note) {
            const n = Data.get("note", note)
            notePrivate = n.visibility === 1
            date = n.date || Data.today()
            noteText.text = Data.noteHtml(n.content || "", Theme.noteMark)
            const copies = Data.notes(membership).find(x => x.id === note)
            forAll = defaultForAll && copies !== undefined && copies.shared > 1
        } else {
            date = dayAsked !== "" ? dayAsked : Data.today()
            noteText.text = ""
            forAll = defaultForAll
        }
        dayAsked = ""
        withTasks = false
        preparedLesson = false
        lessonEntry = ""
        if (!notLesson)
            setupTasks(false)
        entryAsked = ""
        open()
        rememberLoaded()
        // With tasks the list comes first: the keyboard stays down until one types
        if (!withTasks)
            noteText.forceActiveFocus()
    }

    //! Test mode: the lesson's tasks come into the window (a new lesson note or the plan)
    function setupTasks(asPrepare) {
        studentId = Data.get("membership", membershipId).student_id || ""
        const member = Data.get("membership", membershipId)
        // Not for a lesson the student has left (end_date: the first day without, OP-02)
        const active = (!member.end_date || member.end_date > date) && (!member.start_date || member.start_date <= date)
        lessonEnded = !!member.end_date && member.end_date <= Data.today()
        withTasks = App.testMode && Data.practiceTasksAvailable() && studentId !== "" && singleLesson && active
                    && (asPrepare || noteId === "") && !!Data.practiceCardInfo(membershipId).managed
        if (!withTasks)
            return
        const lesson = Data.practiceLesson(membershipId, date, entryAsked)
        lessonClosed = !asPrepare && !!lesson.closed
        preparedLesson = asPrepare && !!lesson.prepared
        // "new": another lesson on a day whose lesson is closed (OP-59)
        lessonEntry = lesson.entry_id || (entryAsked === "new" ? "new" : "")
        // "+ Stunde" again the same day: the lesson's note, not a second one
        if (!asPrepare && noteId === "" && lesson.note_id && Data.get("note", lesson.note_id).id) {
            noteId = lesson.note_id
            const n = Data.get("note", noteId)
            noteText.text = Data.noteHtml(n.content || "", Theme.noteMark)
            // A note "Nur für mich" stays so (review phase 3)
            notePrivate = n.visibility === 1
        }
        practiceAdapter.membershipId = membershipId
        practiceAdapter.name = Data.get("student", studentId).forename || ""
        practiceAdapter.date = date
        practiceAdapter.due = lesson.due || []
        lessonTasks.ticksOnly = lessonEnded
        lessonTasks.load(asPrepare)
    }
    //! The lesson window as it looks with tasks, without a test-mode database: for the
    //! keyboard test of every editor sheet (UiTestDialogs, "dialogs-lesson")
    function editLessonPreview(membership) {
        edit(membership, "")
        withTasks = true
        practiceAdapter.membershipId = membership
        practiceAdapter.date = date
        practiceAdapter.due = []
        lessonTasks.load(false)
    }
    //! Saves the tasks of the window (after the note or plan is saved)
    function saveTasks(savedNote, savedPlan, close) {
        const d = practiceAdapter.lessonDraft(lessonTasks.draft())
        if (plan) {
            // Preparing changes no state (D-27): the server leaves ticks and states alone
            d.prepare = true
            const entry = Data.savePracticeLesson(studentId, membershipId, date, d, "", false, lessonEntry)
            if (entry === "" || !Data.savePracticePreparation(membershipId, date, d.due, savedPlan, entry, d.baseDue))
                Nav.toast(qsTrId("practice.prepare.failed"))
            return
        }
        if (Data.savePracticeLesson(studentId, membershipId, date, d, savedNote, close, lessonEntry) === "")
            Nav.toast(close ? qsTrId("practice.lesson.close_failed") : qsTrId("practice.lesson.save_failed"))
        else if (close)
            Nav.toast(qsTrId("practice.lesson.finished"))
    }

    //! New note for today with the text of an older one, to adjust for the next lesson
    function copy(membership, sourceNote) {
        const n = Data.get("note", sourceNote)
        notLesson = true
        edit(membership, "")
        notLesson = false
        // A copy of a note "Nur für mich" is one too
        notePrivate = n.visibility === 1
        copiedSource = sourceNote
        copiedLoaded = n.content || ""
        copiedFrom = n.date || ""
        noteText.text = Data.noteHtml(n.content || "", Theme.noteMark)
        noteText.cursorPosition = noteText.length
    }

    //! The plan for a lesson: \a id, or (empty) the one for \a day (empty: the next lesson), new
    //! if there is none
    function editPlan(membership, id, day) {
        notLesson = true
        edit(membership, "")
        notLesson = false
        plan = true
        const plans = Data.plans(membership)
        let p = id ? plans.find(x => x.id === id) : undefined
        if (!p) {
            date = day || Data.nextLessonDate(membership, "")
            p = plans.find(x => x.date === date)      // one plan per lesson
        }
        if (p) {
            planId = p.id
            date = p.date
            noteText.text = Data.noteHtml(p.content || "", Theme.noteMark)
            forAll = Data.setting("save_for_all_students", 1) !== 0 && p.shared > 1
        }
        noteText.cursorPosition = noteText.length
        setupTasks(true)
        rememberLoaded()
    }

    //! The note made from the ticked points of a plan, to adjust before saving
    function fromPlan(membership, id, content, restContent, restCount, loaded) {
        notLesson = true
        edit(membership, "")
        notLesson = false
        const p = Data.plans(membership).find(x => x.id === id) || {}
        fromPlanId = id
        // What the planning sheet loaded, not the plan now (round 6: compared new with new)
        fromPlanLoaded = loaded !== undefined ? loaded : (p.content || "")
        rest = restContent
        date = p.date || Data.today()
        forAll = (p.shared || 1) > 1
        copiedFrom = date
        copiedText = restCount > 0 ? qsTrId("plan.from", restCount).arg(Data.formatDate(date))
                                   : qsTrId("plan.from_all").arg(Data.formatDate(date))
        noteText.text = Data.noteHtml(content, Theme.noteMark)
        noteText.cursorPosition = noteText.length
    }

    /*!
        "Stunde daraus machen" (OP-58): the lesson window of the preparation's day with what was
        taken over from its text – below the note the lesson has already (question 1 A,
        22.12.2026) – and the marks. \a restContent stays planned for the next lesson. Nothing is
        saved before "Speichern".
    */
    function lessonFromPlan(membership, id, content, restContent, restCount, loaded) {
        const p = Data.plans(membership).find(x => x.id === id) || {}
        editLesson(membership, p.date || Data.today(), "")
        if (!withTasks)
            return
        fromPlanId = id
        fromPlanLoaded = loaded
        rest = restContent
        copiedFrom = date
        copiedText = restCount > 0 ? qsTrId("plan.from", restCount).arg(Data.formatDate(date))
                                   : qsTrId("plan.from_all").arg(Data.formatDate(date))
        noteText.text = Data.noteHtml(noteId ? Data.joinedNote(loadedStored, content) : content, Theme.noteMark)
        noteText.cursorPosition = noteText.length
    }

    //! Opens the editor again with a draft kept by Nav.saveNoteDraft (Main.qml, at the start)
    function restoreDraft(d) {
        edit(d.membershipId, d.noteId && Data.get("note", d.noteId).id ? d.noteId : "")
        draft = true
        plan = !!d.plan
        planId = plan && d.planId && Data.plans(d.membershipId).some(x => x.id === d.planId) ? d.planId : ""
        fromPlanId = !plan && d.fromPlanId && Data.plans(d.membershipId).some(x => x.id === d.fromPlanId) ? d.fromPlanId : ""
        fromPlanLoaded = !fromPlanId ? "" : d.loaded ? d.loaded.fromPlan : ""   // not known: the plan stays
        rest = fromPlanId ? (d.rest || "") : ""
        date = d.date || Data.today()
        // Of one that is deleted meanwhile it becomes a new one, for this student: the others still have theirs
        forAll = !!d.forAll && !(plan ? d.planId && planId === "" : d.noteId && noteId === "")
        if (d.loaded && (noteId || planId)) {
            loadedNote = d.loaded.note
            loadedStored = d.loaded.stored
            loadedPlan = d.loaded.plan
            loadedDate = d.loaded.date
        }
        if (!d.loaded && (noteId || planId)) {
            // Kept by a Qupil that did not note what it had loaded: whether its text was typed or is
            // only older than the stored one, nobody can tell. The same: nothing changed. Another: both
            // stay, the draft becomes one of its own (S1, review round 2 of PR #33)
            const there = Data.get(planId ? "plan" : "note", planId || noteId)
            if ((there.content || "") === d.content) {
                loadedNote = d.content
                loadedStored = noteId ? there.content : ""
                loadedPlan = planId ? there.content : ""
                date = loadedDate = there.date || date
            } else {
                noteId = planId = ""
            }
        }
        noteText.text = Data.noteHtml(d.content || "", Theme.noteMark)
        noteText.cursorPosition = noteText.length
        if ((noteId || planId) && d.content === loadedNote)
            loadedNote = formatter.markup()   // untouched, also if it is written a little differently now
        // The line above the text (as for a note started from an older one), with "Clear"
        copiedText = qsTrId("note.draft_restored").arg(d.savedOn ? Data.formatDate(d.savedOn) : "").arg(d.savedAt || "")
        copiedFrom = date
    }
    // Opened with the sample data: its draft is never kept and never touches the real one, also
    // when test mode ended meanwhile (review round 11)
    property bool fromTestMode: false
    onAboutToShow: fromTestMode = App.testMode
    function keepDraft() {
        if (!opened || leaving || noteText.length === 0 || App.testMode || fromTestMode)
            return
        const now = new Date()
        Nav.saveNoteDraft({
            membershipId: membershipId, noteId: noteId, date: date, forAll: forAll,
            plan: plan, planId: planId, fromPlanId: fromPlanId, rest: rest,
            content: formatter.markup(),
            // What the window had loaded: opened again, only what was typed counts as changed (S1)
            loaded: { note: loadedNote, stored: loadedStored, plan: loadedPlan, date: loadedDate, fromPlan: fromPlanLoaded },
            savedOn: Qt.formatDate(now, "yyyy-MM-dd"), savedAt: Qt.formatTime(now, "hh:mm")
        })
    }
    // Android and iOS may end Qupil in the background: the text is kept as a draft
    Connections {
        target: Qt.application
        function onStateChanged() {
            if (Qt.application.state !== Qt.ApplicationActive)
                editor.keepDraft()
        }
        function onAboutToQuit() {
            editor.keepDraft()
            editor.quitting = true
        }
    }
    // Saved, cancelled or closed: no draft any more
    onClosed: if (!quitting && !fromTestMode) Nav.clearNoteDraft()

    title: withTasks ? (plan ? qsTrId("practice.prepare") : qsTrId("practice.lesson.title"))
                     : plan ? (planId ? qsTrId("plan.edit") : qsTrId("plan.new")) : noteId ? qsTrId("note.edit") : qsTrId("note.new")
    acceptText: plan ? qsTrId("plan.save") : withTasks ? qsTrId("common.save") : qsTrId("note.save")
    canAccept: noteText.length > 0 || withTasks
    // "+ Stunde": "Stunde abschließen" publishes (decision 17.12.2026, Tastatur B)
    secondText: withTasks && !plan && !lessonClosed ? qsTrId("practice.lesson.complete") : ""
    secondShortText: qsTrId("practice.lesson.complete.short")
    onAccepted: {
        // Stored compactly: **bold**, *italic*, ++underlined++, ==marked==
        const content = formatter.markup()
        const shared = forAll && reached > 1
        let savedNote = noteId
        let savedPlan = planId
        // A copy of a note made private or deleted meanwhile is kept private (S4, review round 6)
        if (copiedSource !== "" && !plan && Data.sourceNowPrivate(copiedSource, copiedLoaded))
            notePrivate = true
        if (noteText.length > 0 || !withTasks) {
            if (plan) {
                // Refused at the gate (deleted or marked "Nur für mich" elsewhere meanwhile): nothing
                // else of the window is saved either (review round 6)
                savedPlan = Data.savePlan(membershipId, planId, planId ? dayToSave() : date, planId ? textToSave(loadedPlan) : content, shared, loadedPlan)
                if (savedPlan === "") {
                    // A new plan goes into the one of that day: only its copies can refuse
                    const why = planId !== "" ? Data.gateRefusal("plan", planId, shared, loadedPlan, false) : App.testMode && shared ? "copy" : ""
                    refuse(why, why === "copy" ? qsTrId("plan.copy_private") : qsTrId("plan.changed_elsewhere"))
                    return
                }
            } else if (fromPlanId) {
                // The lesson has a note already: it and the plan together, or neither (OP-58)
                savedNote = noteId === "" ? Data.planToNote(fromPlanId, content, rest, shared, fromPlanLoaded)
                          : Data.planIntoNote(fromPlanId, noteId, content, rest, fromPlanLoaded, loadedStored, loadedPrivate) ? noteId : ""
                if (savedNote === "") {
                    refuse(Data.gateRefusal("plan", fromPlanId, shared, fromPlanLoaded, false)
                           || (noteId !== "" ? Data.gateRefusal("note", noteId, false, loadedStored, loadedPrivate) : ""), qsTrId("note.from_plan.failed"))
                    return
                }
            }
            else if (noteId)
            {
                if (!Data.updateNote(noteId, dayToSave(), textToSave(loadedStored), shared, loadedStored, loadedPrivate)) {
                    const why = Data.gateRefusal("note", noteId, shared, loadedStored, loadedPrivate)
                    refuse(why, why === "copy" ? qsTrId("note.copy_private") : qsTrId("note.changed_elsewhere"))
                    return   // nothing of the window is saved; opened again, it shows the new state
                }
            }
            else {
                savedNote = Data.addNote(membershipId, date, content, shared)
                if (savedNote === "") {
                    notSaved()
                    return
                }
            }
        }
        // "Nur für mich" also for a note made from a plan or a copy; where the switch cannot keep
        // it (a group lesson, two copies) all of it as a range – never public (S4, review round 4)
        if (savedNote && notePrivate) {
            if (!Data.keepNotePrivate(membershipId, savedNote))
                Nav.toast(qsTrId("note.private.failed"))
        } else if (privateAllowed && savedNote && loadedPrivate && !Data.setNoteVisibility(membershipId, savedNote, false)) {
            Nav.toast(qsTrId("note.private.failed"))   // made public in this window, and that failed
        }
        if (withTasks)
            saveTasks(savedNote, savedPlan, secondPending)
    }

    PracticeAdapter { id: practiceAdapter }

    //! Phones: lesson and date in one line, the shorter hint, no "Note" label, so the
    //! text has room above the keyboard
    readonly property bool tight: editor.compact
    // Phones: lesson and date in one line
    RowLayout {
        visible: editor.tight
        Layout.fillWidth: true
        spacing: 10
        Row {
            spacing: -10
            Repeater {
                model: (editor.info.students || []).slice(0, 3)
                delegate: Avatar {
                    required property var modelData
                    size: 28
                    text: modelData.initials
                    seed: modelData.name
                    ring: Theme.surface
                }
            }
        }
        Text {
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: editor.info.lessonName || ""
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 15
            font.weight: Font.Bold
        }
        DateField {
            Layout.preferredWidth: 168
            locked: editor.dateLocked
            date: editor.date
            onPicked: (value) => editor.pickDate(value)
        }
    }
    // Lesson and students the note is for
    Rectangle {
        visible: !editor.tight
        Layout.fillWidth: true
        implicitHeight: lessonRow.implicitHeight + 20
        radius: 14
        color: Theme.surfaceAlt
        RowLayout {
            id: lessonRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: 12
            spacing: 10
            Row {
                spacing: -10
                Repeater {
                    model: (editor.info.students || []).slice(0, 4)
                    delegate: Avatar {
                        required property var modelData
                        size: 32
                        text: modelData.initials
                        seed: modelData.name
                        ring: Theme.surfaceAlt
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: editor.info.lessonName || ""
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 15
                    font.weight: Font.Bold
                }
                Text {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: Labels.lessonKind(editor.info.kind || 1) + " · "
                          + (editor.groupSize > 1 ? qsTrId("summary.students", editor.groupSize)
                                                  : ((editor.info.students || [])[0] || {}).name || "")
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                }
            }
        }
    }

    DateField {
        visible: !editor.tight
        label: editor.plan ? qsTrId("plan.for_lesson") : qsTrId("common.date")
        locked: editor.dateLocked
        date: editor.date
        onPicked: (value) => editor.pickDate(value)
    }

    // Started from an older note: say so, and offer an empty start. Emptying keeps the
    // focus (and the keyboard) in the note: the line folds away, the cursor is at the start.
    Item {
        id: copiedBar
        property real shown: editor.copiedFrom !== "" ? 1 : 0
        // The date stays while the line folds away
        property string from
        Binding on from {
            when: editor.copiedFrom !== ""
            value: editor.copiedFrom
            restoreMode: Binding.RestoreNone
        }
        Behavior on shown {
            enabled: editor.opened
            NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
        }
        visible: shown > 0
        clip: true
        Layout.fillWidth: true
        // The column's spacing folds away with it (no jump at the end)
        Layout.preferredHeight: shown * (copiedRow.implicitHeight + 16)
        Layout.bottomMargin: -16
        RowLayout {
            id: copiedRow
            width: parent.width
            opacity: copiedBar.shown
            spacing: 10
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: editor.copiedText !== "" ? editor.copiedText
                      : editor.tight ? qsTrId("note.copied_short").arg(Data.formatDate(copiedBar.from))
                                               : qsTrId("note.copied_from").arg(Data.formatDate(copiedBar.from))
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 13
            }
            ActionButton {
                // (not over the note the lesson had before: "Leeren" would take that too)
                visible: !editor.draft && !(editor.fromPlanId !== "" && editor.noteId !== "")
                kind: "quiet"
                iconName: "close"
                text: qsTrId("note.clear")
                // A tap must not take the focus from the note: the keyboard would close
                // and open again, and the sheet jump down and back up with it
                focusPolicy: Qt.TabFocus
                onClicked: {
                    noteText.clear()        // also ends a word the keyboard is still composing
                    noteText.cursorPosition = 0
                    editor.copiedFrom = ""
                    if (!noteText.activeFocus)
                        noteText.forceActiveFocus()
                }
            }
        }
    }

    // Bold, italic, underline, colour: in the bar at the bottom of the sheet (above the
    // keyboard) while the note is edited – right above the text the system's menu for a
    // selection (Ausschneiden, Kopieren …) covered them
    toolbarShown: noteText.activeFocus
    // Each button first ends a word the keyboard is still composing (Android: the
    // underlined word): formatted while composed, it would come back unformatted. Only
    // when there is one (TextTouch.commitComposing: on iOS a commit without one made the
    // keyboard replace a word)
    function commitComposing() {
        if (noteText.preeditText.length > 0)
            Qt.inputMethod.commit()
    }
    toolbar: [
        FormatButton {
            text: "B"
            font.weight: Font.ExtraBold
            checked: formatter.bold
            Accessible.name: qsTrId("format.bold")
            onClicked: { editor.commitComposing(); formatter.toggleBold() }
        },
        FormatButton {
            text: "I"
            font.italic: true
            checked: formatter.italic
            Accessible.name: qsTrId("format.italic")
            onClicked: { editor.commitComposing(); formatter.toggleItalic() }
        },
        FormatButton {
            text: "U"
            font.underline: true
            checked: formatter.underline
            Accessible.name: qsTrId("format.underline")
            onClicked: { editor.commitComposing(); formatter.toggleUnderline() }
        },
        FormatButton {
            checked: formatter.colored
            Accessible.name: qsTrId("format.text_color")
            onClicked: { editor.commitComposing(); formatter.toggleColor(Theme.noteMark) }
            Rectangle {
                anchors.centerIn: parent
                width: 18
                height: 18
                radius: 9
                color: Theme.noteMark
            }
        },
        // A range "Nur für mich" (D-35): stays out of everything that leaves the device
        FormatButton {
            visible: editor.privateAllowed && (!editor.withTasks || noteText.activeFocus)
            checked: formatter.privateRange
            Accessible.name: qsTrId("format.private")
            onClicked: { editor.commitComposing(); formatter.togglePrivate() }
            Icon {
                anchors.centerIn: parent
                width: 18
                height: 18
                name: "lock"
                color: parent.checked ? Theme.textOnInverse : Theme.text
            }
        }
    ]

    Text {
        visible: editor.withTasks && editor.lessonClosed
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTrId("practice.lesson.already_closed")
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 14
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }

    // The lesson's tasks (test mode, phase 3): the same list as in the trial
    IdeaLessonTasks {
        id: lessonTasks
        visible: editor.withTasks
        demo: practiceAdapter
        studentId: editor.studentId
        extraAllowed: false
        // Not in the real window: ticking all at once (D-03) and a lock on what is prepared (D-05)
        tickAllAllowed: false
        prepareLocks: false
        prepareStates: false
        marksAllowed: true
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 8
        FieldLabel { visible: !editor.tight; label: editor.plan ? qsTrId("plan.label") : qsTrId("common.note") }
        TextArea {
            id: noteText
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(168, implicitHeight)
            textFormat: TextEdit.RichText
            wrapMode: TextEdit.Wrap
            padding: 14
            color: Theme.text
            selectedTextColor: Theme.textOnAccent
            selectionColor: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: 16
            selectByMouse: true
            persistentSelection: true
            Accessible.name: qsTrId("common.note")
            background: Rectangle {
                radius: 14
                color: Theme.surface
                border.width: 2
                border.color: noteText.activeFocus ? Theme.accent : Theme.border
            }
            // Own placeholder: it wraps (the built-in one is cut off after one line on a phone)
            Text {
                x: noteText.leftPadding
                y: noteText.topPadding
                width: noteText.width - noteText.leftPadding - noteText.rightPadding
                visible: noteText.length === 0 && noteText.preeditText === ""
                wrapMode: Text.WordWrap
                text: editor.plan ? qsTrId("plan.placeholder") : qsTrId("note.placeholder")
                color: Theme.textMuted
                font: noteText.font
                Accessible.ignored: true
            }
            Accessible.description: noteText.length === 0 ? (editor.plan ? qsTrId("plan.placeholder") : qsTrId("note.placeholder")) : ""

            // Finger gestures: Qupil's own, the same on iPhone, iPad and Android (TextTouch)
            inputMethodHints: (Qt.platform.os === "ios" ? Qt.ImhNone : Qt.ImhNoTextHandles)
            TextTouch { target: noteText }
        }
        Text {
            visible: editor.plan || noteText.length > 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            // How lines and blocks work: in the empty field itself, below it once there is text
            text: editor.plan ? (noteText.length > 0 ? qsTrId("plan.hint.lines") + " " : "") + qsTrId("plan.hint")
                              : qsTrId("note.hint.blocks")
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
        }
        TextFormatter {
            id: formatter
            document: noteText.textDocument
            selectionStart: noteText.selectionStart
            selectionEnd: noteText.selectionEnd
            cursorPosition: noteText.cursorPosition
        }
    }

    SwitchRow {
        visible: editor.privateAllowed
        text: qsTrId("note.only_for_me")
        hint: qsTrId("note.only_for_me.hint")
        checked: editor.notePrivate
        onToggled: editor.notePrivate = checked
    }

    SwitchRow {
        visible: editor.reached > 1
        text: editor.changes ? qsTrId("note.change_for_all", editor.reached) : qsTrId("note.save_for_all", editor.reached)
        hint: qsTrId("note.save_for_all_hint")
        checked: editor.forAll
        onToggled: editor.forAll = checked
    }

    ActionButton {
        focusPolicy: Qt.TabFocus
        visible: editor.plan ? editor.planId !== "" || editor.preparedLesson : editor.noteId !== ""
        Layout.alignment: Qt.AlignLeft
        kind: "quiet"
        iconName: "trash"
        text: editor.plan ? qsTrId("plan.discard") : qsTrId("note.delete")
        onClicked: {
            // With tasks as on its card: the prepared lesson and its marks go too (OP-58)
            if (editor.plan && editor.withTasks) {
                if (!Data.discardPreparation(editor.membershipId, editor.date, editor.planId))
                    Nav.toast(qsTrId("practice.prepare.failed"))
            } else if (editor.plan)
                Data.deletePlan(editor.planId, editor.forAll && editor.reached > 1)
            else
                Data.deleteNote(editor.noteId, editor.forAll && editor.reached > 1)
            editor.dismiss()
        }
    }

    component FormatButton: AbstractButton {
        id: format
        // With the lesson's tasks the bar also holds "Abschließen": the format buttons only
        // while the note itself is edited
        visible: !editor.withTasks || noteText.activeFocus
        implicitWidth: 44
        implicitHeight: 40
        checkable: true
        focusPolicy: Qt.TabFocus
        font.family: Theme.fontFamily
        font.pixelSize: 16
        background: Rectangle {
            radius: 10
            color: format.checked ? Theme.inverse : Theme.surface
            border.width: 1
            border.color: Theme.border
        }
        contentItem: Text {
            text: format.text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: format.checked ? Theme.textOnInverse : Theme.text
            font: format.font
        }
    }
}
