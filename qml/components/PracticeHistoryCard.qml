// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The lesson history of the isolated test mode (practice_lesson, schema 9): one entry per
// finished lesson with its date and an immutable snapshot of tasks and points. A tap on an
// entry unfolds what stood there when the lesson was finished.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Card {
    id: card
    objectName: "practiceHistoryCard"

    //! Finished lessons: [{ id, date, completed_at, tasks: [{ id, title, points: [...] }] }]
    property var lessons: []
    //! Lesson ids unfolded (kept here while the page rebuilds the list)
    property var opened: ({})
    spacing: 8

    function toggle(lessonId) {
        const next = Object.assign({}, opened)
        if (next[lessonId])
            delete next[lessonId]
        else
            next[lessonId] = true
        opened = next
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Icon {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            name: "book"
            color: Theme.accentText
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTrId("practice.history.heading")
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 16
            font.weight: Font.ExtraBold
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }

    Text {
        visible: (card.lessons || []).length === 0
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTrId("practice.history.empty")
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 14
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }

    Repeater {
        model: card.lessons || []
        delegate: ColumnLayout {
            id: entry
            required property var modelData
            required property int index
            readonly property bool isOpen: card.opened[modelData.id] === true
            readonly property var tasks: modelData.tasks || []
            readonly property string prettyDate: Data.formatDate(modelData.date || "", true)
            Layout.fillWidth: true
            spacing: 5

            Rectangle {
                visible: entry.index > 0
                Layout.fillWidth: true
                Layout.topMargin: 3
                implicitHeight: 1
                color: Theme.border
            }

            AbstractButton {
                id: header
                Layout.fillWidth: true
                implicitHeight: 44
                focusPolicy: Qt.StrongFocus
                Accessible.role: Accessible.Button
                Accessible.name: qsTrId("practice.history.entry").arg(entry.prettyDate)
                Accessible.onPressAction: card.toggle(entry.modelData.id)
                onClicked: card.toggle(entry.modelData.id)
                background: Rectangle {
                    radius: 10
                    color: header.down ? Theme.surfaceSunken
                         : header.hovered ? Theme.surfaceAlt : "transparent"
                    border.width: header.visualFocus ? 2 : 0
                    border.color: Theme.accentText
                }
                contentItem: RowLayout {
                    spacing: 8
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: entry.prettyDate
                        color: Theme.accentText
                        font.family: Theme.fontFamily
                        font.pixelSize: 13
                        font.weight: Font.ExtraBold
                    }
                    Icon {
                        Layout.preferredWidth: 16
                        Layout.preferredHeight: 16
                        name: "chevronDown"
                        color: Theme.textMuted
                        rotation: entry.isOpen ? 180 : 0
                        Behavior on rotation { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                    }
                }
                leftPadding: 4
                rightPadding: 4
            }

            ColumnLayout {
                visible: entry.isOpen
                Layout.fillWidth: true
                Layout.leftMargin: 4
                Layout.rightMargin: 4
                spacing: 6
                Text {
                    visible: entry.tasks.length === 0
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTrId("practice.history.no_tasks")
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                }
                Repeater {
                    model: entry.tasks
                    delegate: ColumnLayout {
                        id: taskBlock
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        Text {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: taskBlock.modelData.title || ""
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                            Accessible.role: Accessible.StaticText
                            Accessible.name: text
                        }
                        Repeater {
                            model: taskBlock.modelData.points || []
                            delegate: IdeaPoint {
                                required property var modelData
                                text: modelData.text || ""
                                done: modelData.done === true
                                priv: modelData.priv === true
                                mark: modelData.done === true ? "✓" : "–"
                            }
                        }
                    }
                }
            }
        }
    }
}
