// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The lesson card's tasks in test mode: additive practice tasks stored in the isolated
// test-mode database (practice_task / task_point). A tap unfolds the points; the pencil
// opens the editor; "Neue Aufgabe" creates one on this lesson card. The grip on the
// right moves a task: the list order is the priority, the most important task is on top.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Card {
    id: card
    objectName: "practiceTasksCard"

    //! Tasks of this lesson card: [{ id, title, points: [{ id, text, done, priv }] }]
    property var tasks: []
    //! Task ids whose points are unfolded
    property var opened: ({})
    //! The lesson of this card was already finished today
    property bool completedToday: false
    signal addRequested()
    signal editRequested(string taskId)
    signal moveRequested(string taskId, int delta)
    signal completeRequested()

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
        if (dragIndex >= 0 || tasks.length < 2)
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
        for (let i = 0; i < tasks.length; ++i) {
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
    function moveTaskBy(index, delta) {
        const task = tasks[index]
        const to = index + delta
        if (!task || to < 0 || to >= tasks.length)
            return
        moveRequested(task.id, delta)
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
        const task = tasks[from]
        const taskId = task ? task.id : ""
        resetDrag()
        if (taskId !== "" && to >= 0 && to < tasks.length && from !== to)
            moveRequested(taskId, to - from)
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
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("idea.tasks.heading")
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 16
            font.weight: Font.ExtraBold
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }

    Text {
        visible: card.tasks.length === 0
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
        model: card.tasks || []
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
                    points: taskItem.modelData.points || []
                    open: card.opened[taskItem.modelData.id] === true
                    editable: true
                    onToggled: card.toggle(taskItem.modelData.id)
                    onEdit: card.editRequested(taskItem.modelData.id)
                }

                // Handle: drags at once (mouse and finger); arrow keys move it too
                Item {
                    id: grip
                    visible: card.tasks.length > 1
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

    IdeaLink {
        iconName: "plus"
        text: qsTrId("idea.task.add")
        onClicked: card.addRequested()
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 2
        implicitHeight: 1
        color: Theme.border
    }

    ActionButton {
        visible: !card.completedToday
        Layout.fillWidth: true
        kind: "secondary"
        iconName: "check"
        text: qsTrId("practice.lesson.complete")
        onClicked: card.completeRequested()
    }

    RowLayout {
        visible: card.completedToday
        Layout.fillWidth: true
        spacing: 8
        Icon {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            name: "check"
            color: Theme.accentText
            strokeWidth: 2.4
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("practice.lesson.completed")
            color: Theme.accentText
            font.family: Theme.fontFamily
            font.pixelSize: 14
            font.weight: Font.DemiBold
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }
}
