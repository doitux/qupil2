// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// "Try the new idea": change a task in between, without a lesson or its preparation – its
// title, its points (text, done, only for me, away), pause it or take it up again, or
// delete it. Also makes a new task. What comes this way stands in the entry of the next
// lesson (IdeaModel.saveTask). Works on a copy; nothing changes before "Save".

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Sheet {
    id: sheet

    property var demo
    property string studentId
    property string taskId
    property string taskTitle
    property string phase: "run"
    property string until
    property string pending
    property bool pendingPriv: false
    property bool sure: false
    //! Additive practice-task editor: title + points only, no pause/delete or lesson hint
    property bool forPractice: false
    property bool requireTitle: false
    readonly property alias pointsModel: pointsM

    canAccept: !sheet.requireTitle || sheet.taskTitle.trim() !== ""

    property string baseTitle
    property var basePointIds: []
    function start(id) {
        if (visible)
            return
        const s = demo.student(studentId)
        const t = demo.taskOf(s, id)
        taskId = t ? t.id : ""
        taskTitle = t ? t.title : ""
        phase = t ? t.state : "run"
        until = t ? t.until : ""
        pending = ""
        pendingPriv = false
        sure = false
        resetDrag()
        pointsM.clear()
        // What the sheet loaded: saving keeps what another device changed meanwhile (round 3)
        baseTitle = taskTitle
        basePointIds = t ? t.points.map(p => p.id) : []
        if (t)
            for (const p of t.points)
                pointsM.append({ pid: p.id, text: p.text, done: p.done, priv: p.priv,
                                 baseText: p.text, baseDone: p.done, basePriv: p.priv, loaded: true })
        open()
    }
    function addPoint() {
        const text = pending.trim()
        if (text === "")
            return
        pointsM.append({ pid: "", text: text, done: false, priv: pendingPriv, baseText: "", baseDone: false, basePriv: false,
                         loaded: false })
        pending = ""
    }
    function draft() {
        addPoint()
        const points = []
        for (let i = 0; i < pointsM.count; ++i) {
            const p = pointsM.get(i)
            points.push(p.loaded ? { id: p.pid, text: p.text, done: p.done, priv: p.priv,
                                     baseText: p.baseText, baseDone: p.baseDone, basePriv: p.basePriv }
                                 : { id: p.pid, text: p.text, done: p.done, priv: p.priv })
        }
        return { id: taskId, title: taskTitle, state: phase, until: until, points: points,
                 base: { title: baseTitle, pointIds: basePointIds } }
    }

    // ---------------------------------------------------------------- drag to reorder
    // Grab the handle on the right; the lifted point follows, the other points make
    // room. Arrow keys and the accessibility actions move the focused point too.
    property int dragIndex: -1
    property int dropIndex: -1
    property real dragOffset: 0
    property real dragStartY: 0
    property real dragStartContentY: 0
    property real dragPointerY: 0
    property real dragHeight: 0
    property Item dragFlick: null

    function findFlick() {
        for (let p = pointsColumn.parent; p; p = p.parent)
            if (p.interactive !== undefined && p.contentY !== undefined && p.contentHeight !== undefined)
                return p
        return null
    }
    function startDrag(index, sceneY) {
        if (dragIndex >= 0 || pointsM.count < 2)
            return
        const row = pointRows.itemAt(index)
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
        const row = pointRows.itemAt(dragIndex)
        if (!row)
            return
        const scrollDelta = dragFlick ? dragFlick.contentY - dragStartContentY : 0
        const offset = dragPointerY - dragStartY + scrollDelta
        dragOffset = Math.max(-row.y, Math.min(pointsColumn.height - row.y - row.height, offset))
        const top = row.y + dragOffset
        const bottom = top + row.height
        let place = 0
        for (let i = 0; i < pointsM.count; ++i) {
            const other = pointRows.itemAt(i)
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
    function movePointBy(index, delta) {
        const to = index + delta
        if (to < 0 || to >= pointsM.count)
            return
        pointsM.move(index, to, 1)
    }
    function removePoint(index) {
        resetDrag()
        pointsM.remove(index)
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
        if (from !== to && to >= 0 && to < pointsM.count)
            pointsM.move(from, to, 1)
    }
    onVisibleChanged: if (!visible) resetDrag()

    Timer {
        // Scrolls the sheet along near its top or bottom edge while dragging
        interval: 16
        repeat: true
        running: sheet.dragIndex >= 0 && sheet.dragFlick !== null
        onTriggered: {
            const f = sheet.dragFlick
            if (!f)
                return
            const top = f.mapToItem(null, 0, 0).y
            const edge = 56
            let step = 0
            if (sheet.dragPointerY < top + edge)
                step = -Math.ceil((top + edge - sheet.dragPointerY) / 6)
            else if (sheet.dragPointerY > top + f.height - edge)
                step = Math.ceil((sheet.dragPointerY - (top + f.height - edge)) / 6)
            if (step === 0)
                return
            const y = Math.max(0, Math.min(f.contentHeight - f.height, f.contentY + step))
            if (y !== f.contentY) {
                f.contentY = y
                sheet.updateDrag()
            }
        }
    }

    title: taskId === "" ? qsTrId("idea.task.add") : qsTrId("idea.task.edit")
    onAccepted: demo.saveTask(studentId, draft())

    ListModel { id: pointsM }

    Text {
        visible: !sheet.forPractice
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTrId("idea.task.edit.hint")
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 14
    }
    InputField {
        label: qsTrId("idea.task.title")
        text: sheet.taskTitle
        onEdited: value => sheet.taskTitle = value
    }

    SectionLabel { text: qsTrId("idea.task.points") }
    ColumnLayout {
        id: pointsColumn
        Layout.fillWidth: true
        spacing: 12
        Repeater {
            id: pointRows
            model: pointsM
            delegate: Item {
                id: pointItem
                required property int index
                required property var model
                readonly property bool dragged: sheet.dragIndex === index
                Layout.fillWidth: true
                implicitHeight: pointRow.implicitHeight
                z: dragged ? 10 : 0
                scale: dragged ? 1.02 : 1
                Behavior on scale { NumberAnimation { duration: 120 } }
                transform: Translate {
                    y: pointItem.dragged ? sheet.dragOffset : sheet.shiftFor(pointItem.index)
                    Behavior on y {
                        enabled: !pointItem.dragged
                        NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
                    }
                }

                Rectangle {
                    visible: pointItem.dragged
                    anchors.fill: parent
                    anchors.margins: -4
                    radius: Theme.radiusSmall
                    color: Theme.dark ? Theme.surfaceAlt : Theme.surface
                    border.width: 1
                    border.color: Theme.border
                    z: -1
                }

                PointHandler {
                    id: pointTracker
                    onPointChanged: if (active && pointItem.dragged) sheet.dragTo(point.scenePosition.y)
                    onActiveChanged: if (!active && pointItem.dragged) sheet.dropDrag()
                }

                RowLayout {
                    id: pointRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: 2
                    AbstractButton {
                        Layout.alignment: Qt.AlignVCenter
                        implicitWidth: 34
                        implicitHeight: 34
                        focusPolicy: Qt.TabFocus
                        Accessible.role: Accessible.CheckBox
                        Accessible.checked: pointItem.model.done
                        Accessible.name: qsTrId("idea.point.done.name").arg(pointItem.model.text)
                        onClicked: pointsM.setProperty(pointItem.index, "done", !pointItem.model.done)
                        background: Rectangle {
                            anchors.centerIn: parent
                            width: 22
                            height: 22
                            radius: 6
                            color: pointItem.model.done ? Theme.success : "transparent"
                            border.width: pointItem.model.done ? 0 : 1.6
                            border.color: Theme.icon
                            Icon { anchors.centerIn: parent; width: 14; height: 14; name: "check"; color: Theme.surface; visible: pointItem.model.done; strokeWidth: 3 }
                        }
                    }
                    InputField {
                        wrap: true
                        placeholder: qsTrId("idea.task.point")
                        text: pointItem.model.text
                        onEdited: value => pointsM.setProperty(pointItem.index, "text", value)
                    }
                    IconButton {
                        Layout.alignment: Qt.AlignVCenter
                        focusPolicy: Qt.TabFocus
                        size: 40
                        quiet: true
                        iconName: pointItem.model.priv ? "lock" : "lockOpen"
                        filled: pointItem.model.priv
                        text: qsTrId("idea.point.private.name").arg(pointItem.model.text)
                        Accessible.role: Accessible.CheckBox
                        Accessible.checked: pointItem.model.priv
                        onClicked: pointsM.setProperty(pointItem.index, "priv", !pointItem.model.priv)
                    }
                    IconButton {
                        Layout.alignment: Qt.AlignVCenter
                        focusPolicy: Qt.TabFocus
                        size: 40
                        quiet: true
                        iconName: "trash"
                        text: qsTrId("idea.remove.name").arg(pointItem.model.text)
                        onClicked: sheet.removePoint(pointItem.index)
                    }
                    // Handle: drags at once (mouse and finger); arrow keys move it too
                    Item {
                        id: pointGrip
                        visible: pointsM.count > 1
                        Layout.alignment: Qt.AlignVCenter
                        implicitWidth: 40
                        implicitHeight: 40
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTrId("idea.point.reorder").arg(pointItem.model.text)
                        Accessible.onIncreaseAction: sheet.movePointBy(pointItem.index, 1)
                        Accessible.onDecreaseAction: sheet.movePointBy(pointItem.index, -1)
                        Keys.onUpPressed: sheet.movePointBy(pointItem.index, -1)
                        Keys.onDownPressed: sheet.movePointBy(pointItem.index, 1)
                        HoverHandler {
                            id: pointGripHover
                            cursorShape: pointItem.dragged ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                        }
                        Tip { text: qsTrId("idea.point.reorder").arg(pointItem.model.text) }
                        TapHandler {
                            onPressedChanged: {
                                if (pressed)
                                    sheet.startDrag(pointItem.index, point.scenePosition.y)
                                else if (pointItem.dragged && !pointTracker.active)
                                    sheet.dropDrag()
                            }
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: width / 2
                            color: Theme.text
                            opacity: pointItem.dragged ? 0.12 : pointGripHover.hovered ? 0.05 : 0
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: width / 2
                            color: "transparent"
                            border.width: pointGrip.activeFocus ? 2 : 0
                            border.color: Theme.accentText
                        }
                        Icon {
                            anchors.centerIn: parent
                            width: 20
                            height: 20
                            name: "grip"
                            color: pointItem.dragged ? Theme.accentText : Theme.icon
                        }
                    }
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 2
        InputField {
            wrap: true
            placeholder: sheet.pendingPriv ? qsTrId("idea.point.add_private") : qsTrId("idea.point.add")
            text: sheet.pending
            onEdited: value => sheet.pending = value
            onAccepted: sheet.addPoint()
        }
        IconButton {
            Layout.alignment: Qt.AlignVCenter
            focusPolicy: Qt.TabFocus
            size: 40
            quiet: true
            iconName: sheet.pendingPriv ? "lock" : "lockOpen"
            filled: sheet.pendingPriv
            text: qsTrId("idea.point.private")
            Accessible.role: Accessible.CheckBox
            Accessible.checked: sheet.pendingPriv
            onClicked: sheet.pendingPriv = !sheet.pendingPriv
        }
        IconButton {
            Layout.alignment: Qt.AlignVCenter
            focusPolicy: Qt.TabFocus
            size: 40
            quiet: true
            iconName: "plus"
            enabled: sheet.pending.trim() !== ""
            opacity: enabled ? 1 : 0.4
            text: qsTrId("idea.point.add_button")
            onClicked: sheet.addPoint()
        }
    }

    // Pause, take up again, delete: only for a task that is there already
    ColumnLayout {
        visible: !sheet.forPractice && sheet.taskId !== ""
        Layout.fillWidth: true
        Layout.topMargin: 6
        spacing: 4
        IdeaLink {
            visible: sheet.phase === "run"
            iconName: "pause"
            text: qsTrId("idea.pause")
            onClicked: sheet.phase = "pause"
        }
        DateField {
            visible: sheet.phase === "pause"
            label: qsTrId("idea.pause.until")
            allowEmpty: true
            date: sheet.until
            onPicked: value => sheet.until = value
        }
        IdeaLink {
            visible: sheet.phase === "pause"
            iconName: "play"
            text: qsTrId("idea.resume")
            onClicked: sheet.phase = "run"
        }
        IdeaLink {
            iconName: "trash"
            text: sheet.sure ? qsTrId("idea.task.delete.sure") : qsTrId("idea.task.delete")
            onClicked: {
                if (!sheet.sure) {
                    sheet.sure = true
                    return
                }
                sheet.demo.deleteTask(sheet.studentId, sheet.taskId)
                sheet.dismiss()
            }
        }
    }
}
