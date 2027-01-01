// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// "Lesson of …" for a student coupled with the practice book app (variant A): the tasks
// of the lesson at the top – each a title and one-line hints – and below, folded away,
// the private note (it never goes to the student).
//
// Keyboard: Enter in the title goes to its first hint, Enter in a hint makes the next
// hint, Enter in an empty hint makes a new task. Ctrl/⌘+Enter saves. The bar above the
// keyboard: + Hint, + Task, Private.
// Open tasks of earlier lessons come along ("open since …"): kept, they move to this
// lesson; ticked as done, they stay where they were.
//
// The same editor writes the plan of a coupled student (editPlan): tasks and hints, saved
// as plan blocks (a task: its heading bold, its hints as lines), so that after the lesson
// "Turn into tasks" makes the same tasks again. And it takes the covered part of a plan
// (fromPlan) to adjust before saving; the rest stays planned.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Sheet {
    id: editor

    property string membershipId
    property string date
    property bool forAll: true
    property var info: ({})
    //! The private note of this lesson ("" if none yet)
    property string noteId
    property bool privateOpen: false
    readonly property int groupSize: info.groupSize || 1
    //! Whom "for all" reaches: new tasks and a new plan the group, a plan that is there those who have it
    readonly property int reached: planMode && planId !== "" && Data.revision >= 0 ? Data.reached("plan", planId) : groupSize
    //! Task and hint that last had the focus (the bar adds there)
    property int currentTask: -1
    //! The tasks as loaded: saving writes what was changed and deletes only what was shown (OP-110)
    property var loadedTasks: []
    //! A plan instead of the lesson's tasks (planId: the plan changed, "" for a new one)
    property bool planMode: false
    property string planId
    //! Made from this plan: what is left of it stays planned (planRest)
    property string fromPlanId
    //! The plan's text when the editor took it over (a range "Nur für mich" added elsewhere
    //! meanwhile refuses the save, round 6)
    property string fromPlanLoaded
    property string planRest
    //! The lesson's note and the plan as loaded: a range "Nur für mich" added elsewhere meanwhile
    //! refuses the save (S4, round 6)
    property string noteLoaded
    //! The note's switch "Nur für mich" when the editor loaded it (the gate, decision 19.12.2026)
    property bool noteLoadedPrivate: false
    property string planLoaded
    //! The note and the plan as the window would save them unchanged: then they are not written (S1)
    property string noteShown
    property string planShown
    property string planDate
    //! The plan's blocks with a range "Nur für mich": not shown as tasks, kept when the plan is
    //! saved (round 6: they were lost)
    property var planPrivateBlocks: []
    property string fromText

    function edit(membership, day) {
        membershipId = membership
        info = Data.membershipInfo(membership)
        date = day || Data.today()
        forAll = Data.setting("save_for_all_students", 1) !== 0
        planMode = false
        planId = ""
        fromPlanId = ""
        planRest = ""
        fromText = ""
        load()
        open()
        Qt.callLater(() => focusTitle(tasks.count > carriedCount() ? carriedCount() : 0))
    }

    function load() {
        tasks.clear()
        // Open tasks of earlier lessons first, then those of this lesson
        const earlier = Data.openTasksBefore(membershipId, date), now = Data.tasksOn(membershipId, date)
        for (const t of earlier)
            tasks.append(entry(t, true))
        for (const t of now)
            tasks.append(entry(t, false))
        loadedTasks = earlier.concat(now)
        if (tasks.count === carriedCount())
            tasks.append(blank())
        const note = Data.notes(membershipId).find(n => n.date === date)
        noteId = note ? note.id : ""
        noteLoaded = note ? (note.content || "") : ""
        noteLoadedPrivate = note ? note.visibility === 1 : false
        privateText.text = note ? Data.noteHtml(note.content || "", Theme.noteMark) : ""
        noteShown = formatter.markup()
        privateOpen = noteId !== ""
        currentTask = -1
    }
    //! The tasks of the window, without empty ones. "stays": of an earlier lesson and done, it is closed there
    //! with what was changed in it (DataService::saveTasks)
    function taskList() {
        const list = []
        for (let i = 0; i < tasks.count; ++i) {
            const t = tasks.get(i)
            const hints = []
            for (let h = 0; h < t.hints.count; ++h)
                hints.push(t.hints.get(h).text)
            const stays = t.carried && t.done
            if (!stays && t.title.trim() === "" && hints.every(h => h.trim() === ""))
                continue
            list.push({ id: t.tid, title: t.title, hints: hints, kind: t.kind, closed: t.done, stays: stays })
        }
        return list
    }
    function planContent() {
        return [Data.tasksAsBlocks(taskList())].concat(planPrivateBlocks).filter(x => x.trim() !== "").join("\n\n")
    }
    //! The plan of a coupled student, as tasks
    function editPlan(membership, id) {
        membershipId = membership
        info = Data.membershipInfo(membership)
        planMode = true
        planId = ""
        fromPlanId = ""
        fromText = ""
        privateOpen = false
        const plans = Data.plans(membership)
        let p = id ? plans.find(x => x.id === id) : undefined
        if (!p) {
            date = Data.nextLessonDate(membership, "")
            p = plans.find(x => x.date === date)      // one plan per lesson
        }
        forAll = Data.setting("save_for_all_students", 1) !== 0
        tasks.clear()
        planLoaded = p ? (p.content || "") : ""
        planPrivateBlocks = p ? Data.blocks(p.content || "").filter(b => Data.hasPrivate(b.text)).map(b => Data.markedPrivate(b.text)) : []
        if (p) {
            planId = p.id
            date = p.date
            forAll = forAll && (p.shared || 1) > 1
            for (const t of Data.blocksAsTasks(p.content || ""))
                tasks.append(Object.assign(blank(), { title: t.title, hints: t.hints.map(h => ({ text: h })) }))
        }
        planShown = planContent()
        planDate = p ? p.date : ""
        // "+ Plan" with a plan for that lesson already: a new task at its end to write in
        if (tasks.count === 0 || !id)
            tasks.append(blank())
        currentTask = -1
        open()
        Qt.callLater(() => focusTitle(tasks.count - 1))
    }
    //! The covered part of a plan as new tasks of its lesson, to adjust before saving
    function fromPlan(membership, id, covered, privatePart, rest, loaded) {
        const p = Data.plans(membership).find(x => x.id === id) || {}
        edit(membership, p.date || Data.today())
        fromPlanId = id
        fromPlanLoaded = loaded !== undefined ? loaded : (p.content || "")
        planRest = rest
        forAll = (p.shared || 1) > 1
        fromText = qsTrId("plan.from_all").arg(Data.formatDate(date))
        // A lone empty task goes; the plan's blocks come after the lesson's tasks
        if (tasks.count === 1 && tasks.get(0).tid === "" && tasks.get(0).title === "" && tasks.get(0).hints.count === 0)
            tasks.clear()
        for (const t of Data.blocksAsTasks(covered))
            tasks.append(Object.assign(blank(), { title: t.title, hints: t.hints.map(h => ({ text: h })) }))
        if (tasks.count === 0)
            tasks.append(blank())
        // Marked private: into the note of the lesson
        if (privatePart.trim() !== "") {
            const note = Data.notes(membershipId).find(n => n.date === date)
            // In test mode the block becomes a range "Nur für mich" (S4, review round 3); real notes
            // know no ranges and keep the old way
            const content = (note ? (note.content || "").trim() + "\n\n" : "") + Data.markedPrivate(privatePart.trim())
            privateText.text = Data.noteHtml(content, Theme.noteMark)
            privateOpen = true
        }
    }
    function entry(t, carried) {
        const fb = t.feedback || {}
        return { tid: t.id, title: t.title, kind: t.kind || 0, carried: carried, since: t.since || t.date,
                 done: (t.closed || "") !== "", shared: t.shared || 1, practiced: fb.practiced || 0,
                 works: fb.works || 0, studentDone: !!fb.done,
                 hints: (t.hints || []).map(h => ({ text: h })) }
    }
    function blank() {
        return { tid: "", title: "", kind: 0, carried: false, since: "", done: false, shared: 1,
                 practiced: 0, works: 0, studentDone: false, hints: [] }
    }
    function carriedCount() {
        let n = 0
        for (let i = 0; i < tasks.count; ++i)
            if (tasks.get(i).carried)
                ++n
        return n
    }

    // ---- moving the focus
    function taskItem(index) { return taskRepeater.itemAt(index) }
    function focusTitle(index) {
        const item = taskItem(index)
        if (item)
            item.focusTitle()
    }
    function focusHint(task, hint) {
        const item = taskItem(task)
        if (item)
            Qt.callLater(() => item.focusHint(hint))
    }
    function addHint(task, at) {
        if (task < 0 || task >= tasks.count)
            task = tasks.count - 1
        const hints = tasks.get(task).hints
        const index = at === undefined ? hints.count : at
        hints.insert(index, { text: "" })
        focusHint(task, index)
    }
    function addTask(after) {
        const index = after === undefined || after < 0 ? tasks.count : after + 1
        tasks.insert(index, blank())
        Qt.callLater(() => focusTitle(index))
    }
    function openPrivate() {
        privateOpen = true
        Qt.callLater(() => privateText.forceActiveFocus())
    }

    // Phones and tablets: + Hint, + Task, Private above the keyboard
    toolbarShown: editor.opened && (editor.currentTask >= 0 || privateText.activeFocus)
    toolbar: [
        BarButton {
            iconName: "plus"
            text: qsTrId("task.add_hint")
            enabled: !privateText.activeFocus
            onClicked: editor.addHint(editor.currentTask)
        },
        BarButton {
            iconName: "plus"
            text: qsTrId("task.add")
            onClicked: editor.addTask(editor.currentTask)
        },
        BarButton {
            visible: !editor.planMode
            iconName: "lock"
            text: qsTrId("task.private")
            onClicked: editor.openPrivate()
        }
    ]

    Shortcut {
        sequences: ["Ctrl+Return", "Ctrl+Enter"]
        enabled: editor.opened
        onActivated: editor.accept()
    }

    title: editor.planMode ? (editor.planId ? qsTrId("plan.edit") : qsTrId("plan.new"))
                           : qsTrId("task.lesson_of").arg(Data.formatDate(editor.date, true))
    acceptText: editor.planMode ? qsTrId("plan.save") : qsTrId("task.save")
    canAccept: {
        for (let i = 0; i < tasks.count; ++i)
            if (tasks.get(i).title.trim() !== "" || tasks.get(i).hints.count > 0)
                return true
        return !editor.planMode && (privateText.length > 0 || editor.noteId !== "")
    }
    onAccepted: {
        // Before anything is written, at the gate the saves pass as well (decision 19.12.2026): a
        // plan or note deleted or marked "Nur für mich" elsewhere meanwhile – nothing is saved
        const shared = editor.forAll && editor.reached > 1
        const planRefused = fromPlanId !== "" ? Data.gateRefusal("plan", fromPlanId, shared, fromPlanLoaded, false)
                          : planMode && planId !== "" ? Data.gateRefusal("plan", planId, shared, planLoaded, false) : ""
        if (planRefused !== "") {
            Nav.toast(planRefused === "copy" ? qsTrId("plan.copy_private") : qsTrId("plan.changed_elsewhere"))
            return
        }
        const noteRefused = !planMode && noteId !== "" ? Data.gateRefusal("note", noteId, shared, noteLoaded, noteLoadedPrivate) : ""
        if (noteRefused !== "") {
            Nav.toast(noteRefused === "copy" ? qsTrId("note.copy_private") : qsTrId("note.changed_elsewhere"))
            return
        }
        const list = taskList()
        const all = editor.forAll && editor.reached > 1
        if (editor.planMode) {
            const written = planContent(), there = editor.planId !== ""
            const content = there && written === editor.planShown ? editor.planLoaded : written
            const day = there && editor.date === editor.planDate ? "" : editor.date
            const kept = content.trim() !== "" ? Data.savePlan(editor.membershipId, editor.planId, day, content, all, editor.planLoaded) !== ""
                                               : editor.planId === "" || Data.deletePlan(editor.planId, all)
            if (!kept)
                editor.notSaved()
            return
        }
        // The note first: when the tasks are refused after it, the window stays, and saved again it
        // changes this note instead of making a second one
        const content = formatter.markup()
        if (editor.noteId !== "") {
            // Unchanged it is not written at all: another device may have changed it meanwhile
            if (content !== editor.noteShown
                && (content.trim() === "" ? !Data.deleteNote(editor.noteId, all)
                                          : !Data.updateNote(editor.noteId, "", content, all, editor.noteLoaded, editor.noteLoadedPrivate))) {
                editor.notSaved()
                return
            }
        } else if (content.trim() !== "") {
            editor.noteId = Data.addNote(editor.membershipId, editor.date, content, all)
            if (editor.noteId === "") {
                editor.notSaved()
                return
            }
        }
        if (!Data.saveTasks(editor.membershipId, editor.date, list, all, editor.loadedTasks)) {
            // By its id: the list of notes may be limited to the newest
            const note = editor.noteId !== "" ? Data.get("note", editor.noteId) : ({})
            editor.noteId = note.id || ""
            editor.noteLoaded = note.content || ""
            editor.noteShown = content
            editor.notSaved()
            return
        }
        if (editor.fromPlanId !== "" && !Data.finishPlan(editor.fromPlanId, editor.planRest, all, editor.fromPlanLoaded))
            Nav.toast(qsTrId("plan.changed_elsewhere"))
    }

    // ---- compact head: students, lesson, date in one line
    RowLayout {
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
            text: editor.groupSize > 1 ? (editor.info.lessonName || "") : (((editor.info.students || [])[0] || {}).name || "")
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 15
            font.weight: Font.Bold
        }
        DateField {
            Layout.preferredWidth: 168
            date: editor.date
            onPicked: (value) => {
                editor.date = value || Data.today()
                if (!editor.planMode && editor.fromPlanId === "")
                    editor.load()
            }
        }
    }

    Text {
        visible: editor.fromText !== "" || editor.planMode
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: editor.planMode ? qsTrId("task.plan_hint") : editor.fromText
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 13
    }

    SwitchRow {
        visible: editor.reached > 1
        text: !editor.planMode ? qsTrId("task.for_all", editor.reached)
            : editor.planId !== "" ? qsTrId("note.change_for_all", editor.reached) : qsTrId("note.save_for_all", editor.reached)
        hint: editor.planMode ? qsTrId("note.save_for_all_hint") : qsTrId("task.for_all_hint")
        checked: editor.forAll
        onToggled: editor.forAll = checked
    }

    ListModel { id: tasks }

    // ---- the tasks
    Repeater {
        id: taskRepeater
        model: tasks
        delegate: Rectangle {
            id: taskCard
            required property int index
            required property string tid
            required property string title
            required property int kind
            required property bool carried
            required property string since
            required property bool done
            required property int practiced
            required property int works
            required property bool studentDone
            required property var hints

            function focusTitle() { titleField.forceActiveFocus() }
            function focusHint(h) {
                const item = hintRepeater.itemAt(h)
                if (item)
                    item.focusField()
            }

            objectName: "taskCard" + index
            Layout.fillWidth: true
            implicitHeight: taskColumn.implicitHeight + 24
            radius: 14
            color: Theme.surface
            border.width: 2
            border.color: editor.currentTask === index ? Theme.accent : Theme.border
            opacity: taskCard.carried && taskCard.done ? 0.6 : 1

            ColumnLayout {
                id: taskColumn
                x: 12
                y: 12
                width: parent.width - 24
                spacing: 6

                // From an earlier lesson: say so, and let it be ticked as done
                RowLayout {
                    visible: taskCard.carried
                    Layout.fillWidth: true
                    spacing: 8
                    Rectangle {
                        implicitHeight: 24
                        implicitWidth: sinceText.implicitWidth + 16
                        radius: 8
                        color: Theme.surfaceAlt
                        Text {
                            id: sinceText
                            anchors.centerIn: parent
                            text: qsTrId("task.open_since").arg(Data.formatDate(taskCard.since))
                            color: Theme.accentText
                            font.family: Theme.fontFamily
                            font.pixelSize: 12
                            font.weight: Font.Bold
                        }
                    }
                    Item { Layout.fillWidth: true }
                    CheckBox {
                        text: qsTrId("task.done")
                        checked: taskCard.done
                        font.family: Theme.fontFamily
                        onToggled: tasks.setProperty(taskCard.index, "done", checked)
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    TextField {
                        id: titleField
                        objectName: "taskTitle" + taskCard.index
                        Layout.fillWidth: true
                        text: taskCard.title
                        placeholderText: qsTrId("task.title_placeholder")
                        placeholderTextColor: Theme.textMuted
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 16
                        font.weight: Font.Bold
                        leftPadding: 4
                        background: null
                        // Finger gestures: Qupil's own (TextTouch), not the system's
                        inputMethodHints: (Qt.platform.os === "ios" ? Qt.ImhNone : Qt.ImhNoTextHandles)
                        Accessible.name: qsTrId("task.title")
                        // A finger: select, the menu; a long title is wiped sideways
                        TextTouch { target: titleField }
                        onTextEdited: tasks.setProperty(taskCard.index, "title", text)
                        onActiveFocusChanged: if (activeFocus) editor.currentTask = taskCard.index
                        // Enter: to the first hint (a new one if there is none)
                        onAccepted: {
                            if (taskCard.hints.count === 0)
                                editor.addHint(taskCard.index, 0)
                            else
                                taskCard.focusHint(0)
                        }
                    }
                    // Practise or only to get done (get the music: the student only ticks it)
                    AbstractButton {
                        id: kindButton
                        visible: !editor.planMode
                        implicitWidth: kindLabel.implicitWidth + 16
                        implicitHeight: 28
                        focusPolicy: Qt.TabFocus
                        Accessible.name: kindLabel.text
                        background: Rectangle { radius: 14; color: taskCard.kind === 1 ? Theme.inverse : Theme.surfaceAlt }
                        contentItem: Text {
                            id: kindLabel
                            text: taskCard.kind === 1 ? qsTrId("task.kind.todo") : qsTrId("task.kind.practice")
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: taskCard.kind === 1 ? Theme.textOnInverse : Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: 12
                            font.weight: Font.Bold
                        }
                        onClicked: tasks.setProperty(taskCard.index, "kind", taskCard.kind === 1 ? 0 : 1)
                    }
                    IconButton {
                        iconName: "close"
                        text: qsTrId("task.remove")
                        focusPolicy: Qt.TabFocus
                        onClicked: {
                            tasks.remove(taskCard.index)
                            if (tasks.count === 0)
                                tasks.append(editor.blank())
                            editor.currentTask = -1
                        }
                    }
                }

                // The hints: one line each
                Repeater {
                    id: hintRepeater
                    model: taskCard.hints
                    delegate: RowLayout {
                        id: hintRow
                        required property int index
                        required property string text
                        function focusField() { hintField.forceActiveFocus() }
                        Layout.fillWidth: true
                        spacing: 8
                        // (at the first line of a hint that wraps)
                        Rectangle {
                            implicitWidth: 6; implicitHeight: 6; radius: 3; color: Theme.accentText
                            Layout.leftMargin: 6
                            Layout.alignment: Qt.AlignTop
                            Layout.topMargin: hintField.topPadding + 7
                        }
                        TextField {
                            id: hintField
                            objectName: "taskHint" + taskCard.index + "_" + hintRow.index
                            Layout.fillWidth: true
                            text: hintRow.text
                            placeholderText: qsTrId("task.hint_placeholder")
                            placeholderTextColor: Theme.textMuted
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: 15
                            leftPadding: 2
                            background: Rectangle {
                                color: "transparent"
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: hintField.activeFocus ? Theme.accent : Theme.divider }
                            }
                            // A long hint wraps and the field grows; it stays one hint, and
                            // Enter still goes on to the next one
                            wrapMode: TextInput.Wrap
                            // Finger gestures: Qupil's own (TextTouch), not the system's
                            inputMethodHints: (Qt.platform.os === "ios" ? Qt.ImhNone : Qt.ImhNoTextHandles)
                            Accessible.name: qsTrId("task.hint")
                            TextTouch { target: hintField }
                            onTextEdited: taskCard.hints.setProperty(hintRow.index, "text", text)
                            onActiveFocusChanged: if (activeFocus) editor.currentTask = taskCard.index
                            // Enter: the next hint; in an empty hint: a new task
                            // (Removing the hint destroys this field: everything needed is taken first,
                            // and the removal comes last)
                            onAccepted: {
                                const ed = editor
                                const card = taskCard.index
                                const hints = taskCard.hints
                                const i = hintRow.index
                                if (text.trim() === "") {
                                    ed.addTask(card)
                                    hints.remove(i)
                                } else {
                                    ed.addHint(card, i + 1)
                                }
                            }
                            // Backspace in an empty hint: it goes, the cursor back up
                            Keys.onPressed: (event) => {
                                if (event.key === Qt.Key_Backspace && text === "") {
                                    const ed = editor
                                    const card = taskCard.index
                                    const hints = taskCard.hints
                                    const i = hintRow.index
                                    event.accepted = true
                                    if (i > 0)
                                        ed.focusHint(card, i - 1)
                                    else
                                        ed.focusTitle(card)
                                    hints.remove(i)
                                }
                            }
                        }
                    }
                }

                // What the student answered
                Text {
                    readonly property var parts: {
                        const p = []
                        if (taskCard.kind === 1) {
                            if (taskCard.studentDone) p.push(qsTrId("task.feedback.done"))
                        } else {
                            if (taskCard.practiced > 0) p.push(qsTrId("task.feedback.practiced").arg(Labels.practiced(taskCard.practiced)))
                            if (taskCard.works > 0) p.push(qsTrId("task.feedback.works").arg(Labels.works(taskCard.works)))
                        }
                        return p
                    }
                    visible: parts.length > 0
                    Layout.fillWidth: true
                    Layout.topMargin: 2
                    text: parts.join(" · ")
                    color: Theme.success
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    ActionButton {
        Layout.alignment: Qt.AlignLeft
        kind: "quiet"
        iconName: "plus"
        text: qsTrId("task.add_more")
        focusPolicy: Qt.TabFocus
        onClicked: editor.addTask()
    }

    // ---- the private note: never goes to the student
    ActionButton {
        visible: !editor.privateOpen && !editor.planMode
        Layout.alignment: Qt.AlignLeft
        kind: "quiet"
        iconName: "lock"
        text: qsTrId("task.private_add")
        focusPolicy: Qt.TabFocus
        onClicked: editor.openPrivate()
    }
    ColumnLayout {
        visible: editor.privateOpen && !editor.planMode
        Layout.fillWidth: true
        spacing: 8
        FieldLabel { label: qsTrId("task.private_label") }
        TextArea {
            id: privateText
            objectName: "taskPrivate"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(96, implicitHeight)
            textFormat: TextEdit.RichText
            wrapMode: TextEdit.Wrap
            padding: 14
            color: Theme.text
            selectedTextColor: Theme.textOnAccent
            selectionColor: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: 16
            selectByMouse: true
            Accessible.name: qsTrId("task.private_label")
            background: Rectangle {
                radius: 14
                color: Theme.surface
                border.width: 2
                border.color: privateText.activeFocus ? Theme.accent : Theme.border
            }
            inputMethodHints: (Qt.platform.os === "ios" ? Qt.ImhNone : Qt.ImhNoTextHandles)
            TextTouch { target: privateText }
            onActiveFocusChanged: if (activeFocus) editor.currentTask = -1
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("task.private_hint")
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
        }
        TextFormatter {
            id: formatter
            document: privateText.textDocument
            selectionStart: privateText.selectionStart
            selectionEnd: privateText.selectionEnd
            cursorPosition: privateText.cursorPosition
        }
    }

    ActionButton {
        visible: editor.planMode && editor.planId !== ""
        Layout.alignment: Qt.AlignLeft
        kind: "quiet"
        iconName: "trash"
        text: qsTrId("plan.discard")
        focusPolicy: Qt.TabFocus
        onClicked: {
            Data.deletePlan(editor.planId, editor.forAll && editor.reached > 1)
            editor.dismiss()
        }
    }

    component BarButton: AbstractButton {
        id: bar
        property string iconName
        implicitHeight: 40
        implicitWidth: barRow.implicitWidth + 20
        focusPolicy: Qt.NoFocus
        Accessible.name: text
        opacity: enabled ? 1 : 0.4
        background: Rectangle { radius: 10; color: bar.pressed ? Theme.border : Theme.surface; border.width: 1; border.color: Theme.border }
        contentItem: Item {
            Row {
                id: barRow
                anchors.centerIn: parent
                spacing: 4
                Icon { name: bar.iconName; width: 16; height: 16; color: Theme.text; anchors.verticalCenter: parent.verticalCenter }
                Text {
                    text: bar.text
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }
}
