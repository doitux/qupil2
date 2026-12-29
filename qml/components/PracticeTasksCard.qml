// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The lesson card's tasks in test mode (phase 3, schema 9): the running tasks with their
// open points, the done points folded into one line, the student's newest feedback as fill
// bars, "⋯" for the task's menu (edit, pause until about, finish, delete). Below: paused
// tasks whose pause is over, "Neue Aufgabe", and chips that unfold the planned, paused and
// finished tasks. A conflict of two devices is shown here only (decision 17.12.2026).
// The grip on the right moves a task: the list order is the priority.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Card {
    id: card
    objectName: "practiceTasksCard"

    //! Tasks of this lesson card, every state: [{ id, title, state (run, pause, done, plan),
    //! until, finished, feedback, points: [{ id, text, done, priv }] }]
    property var tasks: []
    //! Data.practiceCardInfo: managed, coupled, since, conflict, pauseOver
    property var info: ({})
    //! An ended lesson: the tasks to read, nothing to add or change (OP-02)
    property bool readOnly: false
    //! "Stunde nachtragen" may be offered (a single lesson: its window has the tasks)
    property bool catchUp: true
    readonly property var running: tasks.filter(t => t.state === "run")
    readonly property var planned: tasks.filter(t => t.state === "plan")
    readonly property var paused: tasks.filter(t => t.state === "pause")
    readonly property var finished: tasks.filter(t => t.state === "done")
    readonly property var pauseOver: tasks.filter(t => (info.pauseOver || []).indexOf(t.id) >= 0)
    //! Task ids whose points are unfolded
    property var opened: ({})
    //! Which of the chips is unfolded: "plan", "pause", "done" or ""
    property string shownGroup
    signal addRequested()
    signal editRequested(string taskId)
    signal moveRequested(string taskId, int delta)
    signal menuRequested(string taskId, Item anchor)
    signal stateRequested(string taskId, string state)
    signal chooseRequested()
    //! The lesson saved but not closed: open its window to close it
    signal closeRequested()
    //! An ended lesson: a lesson before the end to enter (decision 18.12.2026)
    signal catchUpRequested()

    function toggle(taskId) {
        const next = Object.assign({}, opened)
        if (next[taskId])
            delete next[taskId]
        else
            next[taskId] = true
        opened = next
    }

    // ---------------------------------------------------------------- drag to reorder
    // Same interaction as the programme list of an event: grab the handle on the
    // right, the lifted task follows, the others make room. Arrow keys and the
    // accessibility increase/decrease actions move the focused task as well.
    property int dragIndex: -1
    property int dropIndex: -1
    property real dragOffset: 0
    property real dragStartY: 0
    property real dragStartContentY: 0
    property real dragPointerY: 0
    property real dragHeight: 0
    property Item dragFlick: null

    function findFlick() {
        for (let p = card.parent; p; p = p.parent)
            if (p.interactive !== undefined && p.contentY !== undefined && p.contentHeight !== undefined)
                return p
        return null
    }
    function startDrag(index, sceneY) {
        if (dragIndex >= 0 || running.length < 2)
            return
        const row = taskRows.itemAt(index)
        if (!row)
            return
        dragFlick = findFlick()
        if (dragFlick)
            dragFlick.interactive = false
        dragHeight = row.height
        dragStartY = dragPointerY = sceneY
        dragStartContentY = dragFlick ? dragFlick.contentY : 0
        dragOffset = 0
        dropIndex = index
        dragIndex = index
    }
    function dragTo(sceneY) {
        if (dragIndex < 0)
            return
        dragPointerY = sceneY
        updateDrag()
    }
    function updateDrag() {
        const row = taskRows.itemAt(dragIndex)
        if (!row)
            return
        const scrollDelta = dragFlick ? dragFlick.contentY - dragStartContentY : 0
        const offset = dragPointerY - dragStartY + scrollDelta
        dragOffset = Math.max(-row.y, Math.min(card.height - row.y - row.height, offset))
        const top = row.y + dragOffset
        const bottom = top + row.height
        let place = 0
        for (let i = 0; i < running.length; ++i) {
            const other = taskRows.itemAt(i)
            if (i === dragIndex || !other)
                continue
            const middle = other.y + other.height / 2
            if (i < dragIndex ? top >= middle : bottom > middle)
                ++place
        }
        dropIndex = place
    }
    function shiftFor(index) {
        if (dragIndex < 0 || index === dragIndex)
            return 0
        if (index > dragIndex && index <= dropIndex)
            return -dragHeight
        if (index < dragIndex && index >= dropIndex)
            return dragHeight
        return 0
    }
    //! Moves running task \a from to the place of running task \a to; paused, planned and
    //! finished tasks keep their places in between (the whole list is the order)
    function moveTo(from, to) {
        const task = running[from]
        const target = running[to]
        if (!task || !target || from === to)
            return
        const at = id => tasks.findIndex(t => t.id === id)
        moveRequested(task.id, at(target.id) - at(task.id))
    }
    function moveTaskBy(index, delta) {
        moveTo(index, index + delta)
    }
    function resetDrag() {
        if (dragFlick)
            dragFlick.interactive = true
        dragFlick = null
        dragIndex = -1
        dropIndex = -1
        dragOffset = 0
    }
    function dropDrag() {
        if (dragIndex < 0)
            return
        const from = dragIndex
        const to = dropIndex
        resetDrag()
        moveTo(from, to)
    }
    onTasksChanged: resetDrag()

    Timer {
        // Scrolls the page along near its top or bottom edge while dragging
        interval: 16
        repeat: true
        running: card.dragIndex >= 0 && card.dragFlick !== null
        onTriggered: {
            const f = card.dragFlick
            if (!f)
                return
            const top = f.mapToItem(null, 0, 0).y
            const edge = 56
            let step = 0
            if (card.dragPointerY < top + edge)
                step = -Math.ceil((top + edge - card.dragPointerY) / 6)
            else if (card.dragPointerY > top + f.height - edge)
                step = Math.ceil((card.dragPointerY - (top + f.height - edge)) / 6)
            if (step === 0)
                return
            const y = Math.max(0, Math.min(f.contentHeight - f.height, f.contentY + step))
            if (y !== f.contentY) {
                f.contentY = y
                card.updateDrag()
            }
        }
    }

    spacing: 8

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Icon {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            name: "plan"
            color: Theme.accentText
        }
        Text {
            text: qsTrId("idea.tasks.heading")
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 16
            font.weight: Font.ExtraBold
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        Text {
            Accessible.role: Accessible.StaticText
            Accessible.name: text
            visible: (card.info.since || "") !== ""
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
            text: qsTrId("practice.since").arg(Data.formatDate(card.info.since || "", true))
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
        }
        Item { visible: (card.info.since || "") === ""; Layout.fillWidth: true }
    }

    // The days the student practised since the last lesson (his app; decision 24.12.2026)
    ColumnLayout {
        id: practisedDays
        readonly property var days: (card.info.practised || {}).days || []
        objectName: "practisedDays"
        visible: days.length > 0
        Layout.fillWidth: true
        spacing: 1
        Accessible.role: Accessible.StaticText
        Accessible.name: daysTitle.text + ", " + daysList.text
        Text {
            id: daysTitle
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("practice.days", practisedDays.days.length)
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 14
            font.weight: Font.Bold
            Accessible.ignored: true
        }
        Text {
            id: daysList
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("practice.days.list").arg((card.info.practised || {}).text || "")
                                              .arg(Data.formatDate((card.info.practised || {}).since || ""))
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
            Accessible.ignored: true
        }
    }

    // Two devices closed differently: shown here only, the teacher chooses
    Rectangle {
        visible: !!card.info.conflict
        Layout.fillWidth: true
        implicitHeight: conflictRow.implicitHeight + 20
        radius: Theme.radiusSmall
        color: Theme.accentSoft
        RowLayout {
            id: conflictRow
            x: 12
            y: 10
            width: parent.width - 24
            spacing: 8
            Text {
                Accessible.role: Accessible.StaticText
                Accessible.name: text
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                // An ended lesson: shown, not chosen here (decision A, review round 4)
                text: qsTrId(card.readOnly ? "practice.conflict.read_only" : "practice.conflict.hint")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 14
            }
            IdeaLink {
                visible: !card.readOnly
                text: qsTrId("practice.conflict.choose")
                onClicked: card.chooseRequested()
            }
        }
    }

    // Saved, not closed: a gentle hint (roadmap phase 3), nothing more
    RowLayout {
        visible: (card.info.unclosed || "") !== ""
        Layout.fillWidth: true
        spacing: 8
        Icon {
            Layout.preferredWidth: 15
            Layout.preferredHeight: 15
            name: "clock"
            color: Theme.icon
        }
        Text {
            Accessible.role: Accessible.StaticText
            Accessible.name: text
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("practice.unclosed").arg(Data.formatDate(card.info.unclosed || "", true))
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
        }
        // Also for an ended lesson: a lesson before the end may still be closed (decision A)
        IdeaLink {
            text: qsTrId("practice.lesson.complete.short")
            Accessible.name: qsTrId("practice.unclosed.close")
            onClicked: card.closeRequested()
        }
    }

    Text {
        visible: card.running.length === 0
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTrId("task.none")
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 14
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }

    Repeater {
        id: taskRows
        model: card.running
        delegate: Item {
            id: taskItem
            required property var modelData
            required property int index
            readonly property bool dragged: card.dragIndex === index
            readonly property int openPoints: (modelData.points || []).filter(p => !p.done).length
            Layout.fillWidth: true
            implicitHeight: taskLine.implicitHeight
            z: dragged ? 10 : 0
            scale: dragged ? 1.02 : 1
            Behavior on scale { NumberAnimation { duration: 120 } }
            transform: Translate {
                y: taskItem.dragged ? card.dragOffset : card.shiftFor(taskItem.index)
                Behavior on y {
                    enabled: !taskItem.dragged
                    NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
                }
            }

            // Lifted card while dragging; reaches further right to cover the controls
            Rectangle {
                visible: taskItem.dragged
                anchors.fill: parent
                anchors.leftMargin: -5
                anchors.topMargin: -5
                anchors.bottomMargin: -5
                anchors.rightMargin: -16
                radius: Theme.radiusSmall
                color: Theme.dark ? Theme.surfaceAlt : Theme.surface
                border.width: 1
                border.color: Theme.border
                z: -1
            }

            PointHandler {
                id: taskTracker
                onPointChanged: if (active && taskItem.dragged) card.dragTo(point.scenePosition.y)
                onActiveChanged: if (!active && taskItem.dragged) card.dropDrag()
            }

            RowLayout {
                id: taskLine
                anchors.left: parent.left
                anchors.right: parent.right
                // Sit closer to the card edge than the text column; the targets still fit inside
                anchors.rightMargin: -14
                spacing: 2

                IdeaTask {
                    Layout.fillWidth: true
                    title: taskItem.modelData.title
                    status: taskItem.openPoints > 0 ? qsTrId("idea.points_open", taskItem.openPoints) : ""
                    feedback: taskItem.modelData.feedback || null
                    feedbackNone: card.info.coupled ? qsTrId("idea.fb.none") : ""
                    points: taskItem.modelData.points || []
                    foldDone: true
                    open: card.opened[taskItem.modelData.id] === true
                    menuable: !card.readOnly
                    onToggled: card.toggle(taskItem.modelData.id)
                    onMenu: anchor => card.menuRequested(taskItem.modelData.id, anchor)
                }

                // Handle: drags at once (mouse and finger); arrow keys move it too
                Item {
                    id: grip
                    visible: card.running.length > 1 && !card.readOnly
                    Layout.alignment: Qt.AlignTop
                    implicitWidth: 40
                    implicitHeight: 40
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTrId("idea.task.reorder").arg(taskItem.modelData.title)
                    Accessible.onIncreaseAction: card.moveTaskBy(taskItem.index, 1)
                    Accessible.onDecreaseAction: card.moveTaskBy(taskItem.index, -1)
                    Keys.onUpPressed: card.moveTaskBy(taskItem.index, -1)
                    Keys.onDownPressed: card.moveTaskBy(taskItem.index, 1)
                    HoverHandler {
                        id: gripHover
                        cursorShape: taskItem.dragged ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    }
                    Tip { text: qsTrId("idea.task.reorder").arg(taskItem.modelData.title) }
                    TapHandler {
                        onPressedChanged: {
                            if (pressed)
                                card.startDrag(taskItem.index, point.scenePosition.y)
                            else if (taskItem.dragged && !taskTracker.active)
                                card.dropDrag()
                        }
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: width / 2
                        color: Theme.text
                        opacity: taskItem.dragged ? 0.12 : gripHover.hovered ? 0.05 : 0
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: width / 2
                        color: "transparent"
                        border.width: grip.activeFocus ? 2 : 0
                        border.color: Theme.accentText
                    }
                    Icon {
                        anchors.centerIn: parent
                        width: 20
                        height: 20
                        name: "grip"
                        color: taskItem.dragged ? Theme.accentText : Theme.icon
                    }
                }
            }
        }
    }

    // A pause whose "until about" has come: nothing resumes by itself (D-20, D-31)
    Repeater {
        model: card.pauseOver
        Rectangle {
            id: overRow
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: overLine.implicitHeight + 16
            radius: Theme.radiusSmall
            color: Theme.surfaceSunken
            RowLayout {
                id: overLine
                x: 12
                y: 8
                width: parent.width - 24
                spacing: 8
                Icon {
                    Layout.preferredWidth: 16
                    Layout.preferredHeight: 16
                    name: "clock"
                    color: Theme.icon
                }
                Text {
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTrId("practice.pause.over").arg(overRow.modelData.title)
                    color: Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                }
                IdeaLink {
                    visible: !card.readOnly
                    text: qsTrId("idea.resume")
                    Accessible.name: qsTrId("idea.resume.name").arg(overRow.modelData.title)
                    onClicked: card.stateRequested(overRow.modelData.id, "run")
                }
            }
        }
    }

    IdeaLink {
        visible: !card.readOnly
        iconName: "plus"
        text: qsTrId("idea.task.add")
        onClicked: card.addRequested()
    }
    // "Stunde nachtragen" (decision 18.12.2026): also a lesson that was never saved
    IdeaLink {
        visible: card.readOnly && card.catchUp
        iconName: "plus"
        text: qsTrId("practice.catch_up")
        Accessible.name: qsTrId("practice.catch_up.name")
        onClicked: card.catchUpRequested()
    }
    Text {
        visible: card.readOnly
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTrId("practice.read_only")
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 13
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }

    Rectangle {
        visible: card.planned.length + card.paused.length + card.finished.length > 0
        Layout.fillWidth: true
        Layout.topMargin: 2
        implicitHeight: 1
        color: Theme.divider
    }

    // Planned, paused, finished: chips that unfold their tasks
    Flow {
        visible: card.planned.length + card.paused.length + card.finished.length > 0
        Layout.fillWidth: true
        spacing: 8
        Repeater {
            model: [{ key: "plan", label: qsTrId("practice.group.planned"), count: card.planned.length },
                    { key: "pause", label: qsTrId("practice.group.paused"), count: card.paused.length },
                    { key: "done", label: qsTrId("practice.group.finished"), count: card.finished.length }]
            Chip {
                required property var modelData
                visible: modelData.count > 0
                kind: "filter"
                text: modelData.label + "  " + modelData.count
                selected: card.shownGroup === modelData.key
                onClicked: card.shownGroup = card.shownGroup === modelData.key ? "" : modelData.key
            }
        }
    }

    Repeater {
        model: card.shownGroup === "plan" ? card.planned : card.shownGroup === "pause" ? card.paused
                                                       : card.shownGroup === "done" ? card.finished : []
        RowLayout {
            id: restRow
            required property var modelData
            Layout.fillWidth: true
            Layout.leftMargin: 4
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: restRow.modelData.title
                    color: card.shownGroup === "done" ? Theme.textMuted : Theme.text
                    font.family: Theme.fontFamily
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
                Text {
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                    visible: text !== ""
                    text: card.shownGroup === "pause" && restRow.modelData.until
                          ? qsTrId("idea.until").arg(Data.formatDate(restRow.modelData.until))
                          : card.shownGroup === "done" && restRow.modelData.finished
                            ? qsTrId("practice.finished_on").arg(Data.formatDate(restRow.modelData.finished)) : ""
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                }
            }
            // Finished: "Wieder aufnehmen" only while no closing showed it finished (B1)
            IdeaLink {
                visible: !card.readOnly && (card.shownGroup !== "done" || !!restRow.modelData.reopenable)
                iconName: "play"
                text: card.shownGroup === "plan" ? qsTrId("practice.start")
                      : card.shownGroup === "done" ? qsTrId("practice.reopen") : qsTrId("idea.resume")
                Accessible.name: text + ": " + restRow.modelData.title
                onClicked: card.stateRequested(restRow.modelData.id, "run")
            }
            IconButton {
                id: restMenu
                visible: !card.readOnly
                size: 40
                iconSize: 18
                quiet: true
                iconName: "more"
                text: qsTrId("practice.task.menu").arg(restRow.modelData.title)
                onClicked: card.menuRequested(restRow.modelData.id, restMenu)
            }
        }
    }
}
