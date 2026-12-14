// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The lesson card's tasks in test mode: additive practice tasks stored in the isolated
// test-mode database (practice_task / task_point). A tap unfolds the points; the pencil
// opens the editor; "Neue Aufgabe" creates one on this lesson card.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Card {
    id: card
    objectName: "practiceTasksCard"

    //! Tasks of this lesson card: [{ id, title, points: [{ id, text, done, priv }] }]
    property var tasks: []
    //! The lesson this card belongs to (shown beside the heading)
    property string lessonName: ""
    //! Task ids whose points are unfolded
    property var opened: ({})
    signal addRequested()
    signal editRequested(string taskId)

    function toggle(taskId) {
        const next = Object.assign({}, opened)
        if (next[taskId])
            delete next[taskId]
        else
            next[taskId] = true
        opened = next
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
        Text {
            visible: card.lessonName !== ""
            Layout.maximumWidth: 170
            elide: Text.ElideRight
            text: card.lessonName
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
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
        model: card.tasks || []
        delegate: IdeaTask {
            required property var modelData
            readonly property int openPoints: (modelData.points || []).filter(p => !p.done).length
            Layout.fillWidth: true
            title: modelData.title
            status: openPoints > 0 ? qsTrId("idea.points_open", openPoints) : ""
            points: modelData.points || []
            open: card.opened[modelData.id] === true
            editable: true
            onToggled: card.toggle(modelData.id)
            onEdit: card.editRequested(modelData.id)
        }
    }

    IdeaLink {
        iconName: "plus"
        text: qsTrId("idea.task.add")
        onClicked: card.addRequested()
    }
}
