// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// One task: title, the open points, the done ones folded with their number ("3 done"), and the
// student's answer in words ("Practised", "Works"; decisions 24.12.2026). To-dos (get the
// music) have just a tick.

import QtQuick
import QupilStudent

Card {
    id: card
    property var task: ({})
    property bool allowFeedback: true
    property bool fourSteps: false     // "not at all": only where the teacher's Qupil knows it
    property bool open: false          // kept by the page: the list is rebuilt after every tap
    signal toggleDone()
    readonly property var openPoints: task.open ?? []
    readonly property var donePoints: task.doneItems ?? []
    readonly property bool todo: task.kind === "todo"
    readonly property bool asks: allowFeedback && (task.answer ?? false)

    objectName: "task-" + (task.id ?? "")
    spacing: 7

    // ---- title row (to-dos with their tick in front)
    Item {
        width: parent.width
        height: Math.max(titleText.implicitHeight, card.todo ? 28 : 0)

        Rectangle {
            id: tick
            objectName: "tick-" + (card.task.id ?? "")
            visible: card.todo
            width: 24; height: 24; radius: 7
            anchors.verticalCenter: parent.verticalCenter
            color: card.task.done ? Theme.accent : "transparent"
            border.width: card.task.done ? 0 : 2
            border.color: Theme.icon
            Icon { anchors.centerIn: parent; width: 16; height: 16; name: "check"; color: "white"; strokeWidth: 2.8; visible: card.task.done ?? false }
            TapArea {
                anchors.fill: parent
                anchors.margins: -10
                key: tick.objectName
                role: Accessible.CheckBox
                name: card.task.title ?? ""
                checked: card.task.done ?? false
                enabled: card.task.answer ?? false
                onClicked: StudentApp.setDone(card.task.id, !card.task.done)
            }
        }
        T {
            id: titleText
            x: card.todo ? tick.width + 10 : 0
            width: parent.width - x
            anchors.verticalCenter: parent.verticalCenter
            text: card.task.title ?? ""
            font.pixelSize: 16
            font.weight: Font.Bold
            color: card.todo && card.task.done ? Theme.textMuted : Theme.text
            font.strikeout: card.todo && (card.task.done ?? false)
        }
    }

    // ---- carried over from an earlier lesson
    Rectangle {
        visible: (card.task.since ?? "") !== "" && card.task.since !== card.task.date
        height: 22; radius: 8
        width: sinceText.implicitWidth + 14
        color: Theme.warningSoft
        T {
            id: sinceText
            anchors.centerIn: parent
            font.pixelSize: 11; font.weight: Font.ExtraBold
            color: Theme.warningText
            wrapMode: Text.NoWrap
            text: qsTrId("s.task.open_since").arg(Fmt.date(card.task.since, "s.fmt.short"))
        }
    }

    // ---- points
    Column {
        objectName: "openList-" + (card.task.id ?? "")
        visible: card.openPoints.length > 0
        width: parent.width
        spacing: 7
        Repeater {
            model: card.openPoints
            PointRow {
                required property string modelData
                width: parent.width
                text: modelData
            }
        }
    }
    Item {
        objectName: "doneFold-" + (card.task.id ?? "")
        visible: card.donePoints.length > 0
        width: parent.width
        height: foldRow.implicitHeight
        PointRow {
            id: foldRow
            width: parent.width - 26
            done: true
            struck: false
            weight: Font.Bold
            text: qsTrId("s.task.done_points").arg(card.donePoints.length)
        }
        Icon {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 18; height: 18
            name: card.open ? "chevronUp" : "chevronDown"
            color: Theme.textMuted
            strokeWidth: 2.4
        }
        TapArea {
            anchors.fill: parent
            anchors.margins: -8
            key: "doneFold-" + (card.task.id ?? "")
            name: foldRow.text
            onClicked: card.toggleDone()
        }
    }
    Column {
        objectName: "doneList-" + (card.task.id ?? "")
        visible: card.open && card.donePoints.length > 0
        width: parent.width
        spacing: 7
        Repeater {
            model: card.donePoints
            PointRow {
                required property string modelData
                width: parent.width
                done: true
                text: modelData
            }
        }
    }

    // ---- the student's answer
    Rectangle { visible: !card.todo && card.asks; width: parent.width; height: 1; color: Theme.divider }
    ChoiceRow {
        objectName: "practiced-" + (card.task.id ?? "")
        visible: !card.todo && card.asks
        width: parent.width
        label: qsTrId("s.fb.practiced")
        choices: (card.fourSteps ? [{value: 4, text: qsTrId("s.fb.practiced.4")}] : []).concat([
            {value: 1, text: qsTrId("s.fb.practiced.1")}, {value: 2, text: qsTrId("s.fb.practiced.2")}, {value: 3, text: qsTrId("s.fb.practiced.3")}])
        value: card.task.practiced ?? 0
        onPicked: v => StudentApp.setPracticed(card.task.id, v)
    }
    ChoiceRow {
        objectName: "works-" + (card.task.id ?? "")
        visible: !card.todo && card.asks
        width: parent.width
        label: qsTrId("s.fb.works")
        choices: [{value: 1, text: qsTrId("s.fb.works.1")}, {value: 2, text: qsTrId("s.fb.works.2")}, {value: 3, text: qsTrId("s.fb.works.3")}]
        value: card.task.works ?? 0
        selectedColor: Theme.lime
        selectedText: Theme.textOnLime
        onPicked: v => StudentApp.setWorks(card.task.id, v)
    }
}
