// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The list of a lesson's tasks, after the lesson and (prepare) before it: go through the
// running tasks (tick what is done, add points), write down new tasks, put a task on pause;
// before it mark what is due and add what I plan (only for me). Used by the trial's window
// (IdeaLessonSheet, with IdeaModel) and by the real "+ Stunde" and "Vorbereiten" (NoteEditor,
// with PracticeAdapter, phase 3): one list, not two. It works on a copy; draft() says what
// it holds.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

ColumnLayout {
    id: list

    property var demo
    property string studentId
    property bool prepare: false
    property var s: null
    property bool tasksShown: true
    //! Points of one's own without a task (the trial); the real lesson has none
    property bool extraAllowed: true
    //! The trial only: "Alle abhaken" (the real window: D-03 rejects it)
    property bool tickAllAllowed: true
    //! The trial only: what is added while preparing gets the lock (the real one: D-05)
    property bool prepareLocks: true
    //! Preparing may pause and resume (the trial); the real window: no state changes (D-27)
    property bool prepareStates: true
    readonly property bool statesLocked: (prepare && !prepareStates) || ticksOnly
    //! An ended lesson (decision 18.12.2026, A): ticks and "geschafft" only, nothing new
    property bool ticksOnly: false
    //! The real lesson window: "dran" can be set and taken back there too (D-09, OP-60)
    property bool marksAllowed: false
    property string newTitle
    property string newExtra
    //! Counts up when tasks come, go or change their group
    property int rev: 0
    readonly property alias tasksModel: tasksM
    readonly property alias pointsModel: pointsM

    function count(test) {
        rev
        let n = 0
        for (let i = 0; i < tasksM.count; ++i)
            if (test(tasksM.get(i)))
                ++n
        return n
    }
    readonly property int dueCount: count(t => t.phase === "run" && t.baseDue && !t.isNew)
    readonly property int openCount: count(t => t.phase === "run" && !t.isNew)
    readonly property int newCount: count(t => t.isNew)
    readonly property int pausedCount: count(t => t.phase === "pause")
    readonly property bool allTicked: count(t => t.phase === "run" && !t.isNew && !t.ticked) === 0

    //! Fills the list from the student's tasks: after the lesson, or (\a asPrepare) before it
    function load(asPrepare) {
        prepare = asPrepare
        s = demo.student(studentId)
        tasksShown = demo.showsTasks(s)
        tasksM.clear()
        pointsM.clear()
        extraM.clear()
        newTitle = ""
        newExtra = ""
        const dueIds = s.prepared ? s.prepared.due : []
        const first = s.name.split(" ")[0]
        for (const t of s.tasks) {
            if (t.state === "done")
                continue
            const due = dueIds.indexOf(t.id) >= 0
            // base…: what the window loaded, so that saving sends only its own changes (round 3)
            tasksM.append({ tid: t.id, title: t.title, phase: t.state, ticked: false, due: due, baseDue: due, until: t.until,
                            baseTitle: t.title, basePhase: t.state, baseUntil: t.until,
                            open: !asPrepare && due && t.points.some(p => p.priv && !p.done),
                            status: demo.status(s, t),
                            fbText: s.coupled && t.feedback ? qsTrId("idea.fb.of").arg(first).arg(demo.feedbackText(t.feedback)) : "",
                            isNew: false, pending: "", pendingPriv: asPrepare && prepareLocks,
                            oldDone: t.points.filter(p => p.done).length })
            for (const p of t.points)
                pointsM.append({ pid: p.id, tid: t.id, text: p.text, done: p.done, priv: p.priv, isNew: false, hidden: p.done,
                                 baseText: p.text, baseDone: p.done, basePriv: p.priv })
        }
        for (const e of s.extra)
            extraM.append({ text: e, done: false })
        rev++
    }
    function setTask(index, role, value) {
        tasksM.setProperty(index, role, value)
        if (role !== "pending" && role !== "open")
            rev++
    }
    function addPoint(index) {
        const t = tasksM.get(index)
        const text = t.pending.trim()
        if (text === "")
            return
        pointsM.append({ pid: demo.newId(), tid: t.tid, text: text, done: false, priv: t.pendingPriv, isNew: true, hidden: false,
                         baseText: "", baseDone: false, basePriv: false })
        tasksM.setProperty(index, "pending", "")
    }
    function addTask() {
        const title = newTitle.trim()
        if (title === "")
            return
        tasksM.append({ tid: demo.newId(), title: title, phase: "run", ticked: false, due: false, baseDue: false, until: "", open: true,
                        baseTitle: title, basePhase: "run", baseUntil: "",
                        status: "", fbText: "", isNew: true, pending: "", pendingPriv: false, oldDone: 0 })
        newTitle = ""
        rev++
    }
    function removeTask(index) {
        const tid = tasksM.get(index).tid
        for (let i = pointsM.count - 1; i >= 0; --i)
            if (pointsM.get(i).tid === tid)
                pointsM.remove(i)
        tasksM.remove(index)
        rev++
    }
    function addExtra() {
        const text = newExtra.trim()
        if (text === "")
            return
        extraM.append({ text: text, done: false })
        newExtra = ""
    }
    function tickAll() {
        const to = !allTicked
        for (let i = 0; i < tasksM.count; ++i)
            if (tasksM.get(i).phase === "run" && !tasksM.get(i).isNew)
                tasksM.setProperty(i, "ticked", to)
        rev++
    }
    //! What the list shows now, without changing anything (draft() takes in what is still typed):
    //! the window compares it with the loaded state to know whether something changed
    function snapshot() {
        const out = [newTitle, newExtra]
        for (let i = 0; i < tasksM.count; ++i) {
            const t = tasksM.get(i)
            out.push([t.tid, t.title, t.phase, t.until, t.ticked, t.due, t.pending].join("|"))
        }
        for (let k = 0; k < pointsM.count; ++k) {
            const p = pointsM.get(k)
            out.push([p.pid, p.text, p.done, p.priv].join("|"))
        }
        return out.join("\n")
    }
    //! What the list holds, for IdeaModel or the real lesson. What is still in a line to type counts too
    function draft() {
        for (let i = 0; i < tasksM.count; ++i)
            addPoint(i)
        addTask()
        addExtra()
        const tasks = []
        for (let i = 0; i < tasksM.count; ++i) {
            const t = tasksM.get(i)
            const points = []
            for (let k = 0; k < pointsM.count; ++k) {
                const p = pointsM.get(k)
                if (p.tid === t.tid)
                    points.push({ id: p.pid, text: p.text, done: p.done, priv: p.priv, isNew: p.isNew,
                                  baseText: p.baseText, baseDone: p.baseDone, basePriv: p.basePriv })
            }
            tasks.push({ id: t.tid, title: t.title, ticked: t.ticked, state: t.phase, until: t.until, isNew: t.isNew,
                         due: t.due, baseDue: t.baseDue, points: points, baseTitle: t.baseTitle, baseState: t.basePhase, baseUntil: t.baseUntil })
        }
        const extra = []
        for (let i = 0; i < extraM.count; ++i)
            extra.push({ text: extraM.get(i).text, done: extraM.get(i).done })
        return { tasks: tasks, extra: extra }
    }

    Layout.fillWidth: true
    spacing: 16

    ListModel { id: tasksM }
    ListModel { id: pointsM }
    ListModel { id: extraM }

    // Prepared for this lesson: at the top
    SectionLabel {
        visible: list.tasksShown && !list.prepare && list.dueCount > 0
        text: qsTrId("idea.section.prepared")
    }
    Card {
        visible: list.tasksShown && !list.prepare && list.dueCount > 0
        Layout.fillWidth: true
        padding: 14
        spacing: 12
        Repeater {
            model: tasksM
            IdeaTaskEdit {
                required property var model
                // As loaded: a task whose mark is taken back does not jump into the other card
                visible: model.phase === "run" && model.baseDue && !model.isNew
                win: list
            }
        }
    }

    RowLayout {
        visible: list.tasksShown && list.openCount - (list.prepare ? 0 : list.dueCount) > 0
        Layout.fillWidth: true
        SectionLabel {
            Layout.fillWidth: true
            text: !list.prepare && list.dueCount > 0 ? qsTrId("idea.section.also") : qsTrId("idea.section.running")
        }
        IdeaLink {
            visible: list.tickAllAllowed && !list.prepare && list.openCount >= 3
            iconName: "check"
            text: list.allTicked ? qsTrId("idea.tick.none") : qsTrId("idea.tick.all")
            onClicked: list.tickAll()
        }
    }
    Card {
        visible: list.tasksShown && list.openCount - (list.prepare ? 0 : list.dueCount) > 0
        Layout.fillWidth: true
        padding: 14
        spacing: 12
        Repeater {
            model: tasksM
            IdeaTaskEdit {
                required property var model
                visible: model.phase === "run" && !model.isNew && (list.prepare || !model.baseDue)
                win: list
            }
        }
    }

    // New tasks (after the lesson)
    SectionLabel {
        visible: list.tasksShown && !list.prepare && list.newCount > 0
        text: qsTrId("idea.section.new")
    }
    Card {
        visible: list.tasksShown && !list.prepare && list.newCount > 0
        Layout.fillWidth: true
        padding: 14
        spacing: 12
        Repeater {
            model: tasksM
            IdeaTaskEdit {
                required property var model
                visible: model.isNew
                win: list
            }
        }
    }
    RowLayout {
        visible: list.tasksShown && !list.prepare && !list.ticksOnly
        Layout.fillWidth: true
        spacing: 6
        InputField {
            placeholder: list.newCount + list.openCount > 0 ? qsTrId("idea.task.another") : qsTrId("idea.task.add")
            text: list.newTitle
            onEdited: value => list.newTitle = value
            onAccepted: list.addTask()
        }
        IconButton {
            focusPolicy: Qt.TabFocus
            Layout.alignment: Qt.AlignVCenter
            iconName: "plus"
            enabled: list.newTitle.trim() !== ""
            opacity: enabled ? 1 : 0.4
            text: qsTrId("idea.task.add_button")
            onClicked: list.addTask()
        }
    }

    // On pause: they stay in view, but nobody is asked about them
    SectionLabel {
        visible: list.tasksShown && list.pausedCount > 0
        text: qsTrId("idea.section.paused")
    }
    Card {
        visible: list.tasksShown && list.pausedCount > 0
        Layout.fillWidth: true
        padding: 14
        spacing: 12
        Repeater {
            model: tasksM
            ColumnLayout {
                id: pausedTask
                required property int index
                required property var model
                visible: model.phase === "pause"
                Layout.fillWidth: true
                spacing: 6
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: pausedTask.model.title
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                }
                // Preparing changes no state (D-27): the pause is only shown
                DateField {
                    label: qsTrId("idea.pause.until")
                    allowEmpty: true
                    locked: list.statesLocked
                    date: pausedTask.model.until
                    onPicked: value => list.setTask(pausedTask.index, "until", value)
                }
                IdeaLink {
                    visible: !list.statesLocked
                    iconName: "play"
                    text: qsTrId("idea.resume")
                    Accessible.name: qsTrId("idea.resume.name").arg(pausedTask.model.title)
                    onClicked: list.setTask(pausedTask.index, "phase", "run")
                }
            }
        }
    }

    // Points of my own that belong to no task
    SectionLabel {
        visible: list.extraAllowed && ((list.prepare && list.tasksShown) || extraM.count > 0)
        text: qsTrId("idea.section.extra")
    }
    Card {
        visible: extraM.count > 0
        Layout.fillWidth: true
        padding: 14
        spacing: 8
        Repeater {
            model: extraM
            IdeaPoint {
                required property int index
                required property var model
                text: model.text
                done: model.done
                priv: true
                tickable: !list.prepare
                onToggled: extraM.setProperty(index, "done", !model.done)
            }
        }
    }
    RowLayout {
        visible: list.extraAllowed && list.prepare && list.tasksShown
        Layout.fillWidth: true
        spacing: 6
        InputField {
            wrap: true
            placeholder: qsTrId("idea.extra.add")
            text: list.newExtra
            onEdited: value => list.newExtra = value
            onAccepted: list.addExtra()
        }
        IconButton {
            focusPolicy: Qt.TabFocus
            Layout.alignment: Qt.AlignVCenter
            iconName: "plus"
            enabled: list.newExtra.trim() !== ""
            opacity: enabled ? 1 : 0.4
            text: qsTrId("idea.extra.add_button")
            onClicked: list.addExtra()
        }
    }

}
