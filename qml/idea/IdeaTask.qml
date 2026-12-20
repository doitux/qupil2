// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// "Try the new idea": a task as it is read (the student's page, the look into the
// student's app): title, where it stands, the weeks so far, and after a tap its points.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

ColumnLayout {
    id: block

    property string title
    property string status
    //! How much was practised in the weeks so far (1 little, 2 some, 3 much)
    property var weeks: []
    //! [{ text, done, priv }]
    property var points: []
    property string badge
    property bool open: false
    readonly property bool foldable: points.length > 0
    //! A pencil at the right: change the task in between, without a lesson
    property bool editable: false
    //! The teacher's task card (phase 3): the done points shrink to one grey line "✓ N
    //! points done" that unfolds on a tap (decision 17.12.2026, variant A)
    property bool foldDone: false
    property bool doneOpen: false
    readonly property var openPoints: points.filter(p => !p.done)
    readonly property var donePoints: points.filter(p => p.done)
    //! The student's newest feedback as fill bars ({ practised, works }), or a line instead
    property var feedback: null
    property string feedbackNone
    //! "⋯" at the right instead of the pencil: the task's menu
    property bool menuable: false

    signal toggled()
    signal edit()
    signal menu(Item anchor)

    Layout.fillWidth: true
    spacing: 7

    Item {
        Layout.fillWidth: true
        implicitHeight: head.implicitHeight
        Accessible.role: Accessible.Button
        Accessible.name: block.title
        Accessible.onPressAction: block.toggled()

        RowLayout {
            id: head
            width: parent.width
            spacing: 10
            Rectangle {
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 8
                implicitWidth: 7
                implicitHeight: 7
                radius: 4
                color: Theme.accentText
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: block.title
                        color: Theme.text
                        font.family: Theme.fontFamily
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                    Rectangle {
                        visible: block.badge !== ""
                        Layout.alignment: Qt.AlignTop
                        implicitWidth: badgeText.implicitWidth + 12
                        implicitHeight: 20
                        radius: 10
                        color: Theme.accentSoft
                        Text {
                            id: badgeText
                            anchors.centerIn: parent
                            text: block.badge
                            color: Theme.accentText
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.Bold
                        }
                    }
                }
                Flow {
                    visible: block.status !== "" || !!block.feedback || block.feedbackNone !== ""
                    Layout.fillWidth: true
                    spacing: 8
                    Text {
                        visible: block.status !== ""
                        width: Math.min(implicitWidth, parent.width)
                        wrapMode: Text.WordWrap
                        text: block.status + (block.feedback || block.feedbackNone !== "" ? " ·" : "")
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 13
                    }
                    FeedbackBars {
                        visible: !!block.feedback
                        practised: block.feedback ? block.feedback.practised : 0
                        works: block.feedback ? block.feedback.works : 0
                    }
                    Text {
                        visible: !block.feedback && block.feedbackNone !== ""
                        text: block.feedbackNone
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 13
                    }
                }
                Row {
                    visible: block.weeks.length > 0
                    spacing: 3
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        rightPadding: 4
                        text: qsTrId("idea.practised")
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                    }
                    Repeater {
                        model: block.weeks.slice(-8)
                        Rectangle {
                            required property int modelData
                            anchors.verticalCenter: parent.verticalCenter
                            width: 16
                            height: 6
                            radius: 3
                            color: modelData >= 3 ? Theme.accent
                                 : modelData === 2 ? Qt.tint(Theme.surface, Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.5))
                                 : Theme.border
                        }
                    }
                }
            }
            // Expanding is the frequent, safe action: it comes first on the left.
            // Editing follows; the drag handle of the lesson card is at the far right.
            // The three targets share the same quiet round highlight and nearly touch.
            RowLayout {
                Layout.alignment: Qt.AlignTop
                spacing: 2
                IconButton {
                    visible: block.foldable
                    size: 40
                    iconSize: 16
                    quiet: true
                    iconName: "chevronDown"
                    iconRotation: block.open ? 180 : 0
                    text: block.open ? qsTrId("idea.task.fold.close").arg(block.title)
                                     : qsTrId("idea.task.fold.open").arg(block.title)
                    onClicked: block.toggled()
                }
                IconButton {
                    visible: block.editable
                    size: 40
                    iconSize: 18
                    quiet: true
                    iconName: "edit"
                    text: qsTrId("idea.task.edit.name").arg(block.title)
                    onClicked: block.edit()
                }
                IconButton {
                    id: menuButton
                    visible: block.menuable
                    size: 40
                    iconSize: 18
                    quiet: true
                    iconName: "more"
                    text: qsTrId("practice.task.menu").arg(block.title)
                    onClicked: block.menu(menuButton)
                }
            }
        }
        TapHandler { onTapped: block.toggled() }
    }
    ColumnLayout {
        visible: block.open && block.foldable
        Layout.fillWidth: true
        Layout.leftMargin: 17
        spacing: 6
        Repeater {
            model: block.foldDone ? block.openPoints : block.points
            IdeaPoint {
                required property var modelData
                text: modelData.text
                done: modelData.done
                priv: modelData.priv
                // The task card: a point not published yet goes out with the next closing
                isNew: block.foldDone && !!modelData.draft && !modelData.done
                mark: modelData.done ? "✓" : "–"
            }
        }
        // The done points of a running task: one grey line, a tap unfolds them
        Item {
            visible: block.foldDone && block.donePoints.length > 0
            Layout.fillWidth: true
            implicitHeight: Math.max(28, doneRow.implicitHeight)
            objectName: "ideaDoneFold"
            Accessible.role: Accessible.Button
            Accessible.name: qsTrId("practice.points_done", block.donePoints.length)
            Accessible.onPressAction: block.doneOpen = !block.doneOpen
            // By keyboard too: Tab, then Space or Enter (review round 10)
            activeFocusOnTab: true
            Keys.onSpacePressed: block.doneOpen = !block.doneOpen
            Keys.onReturnPressed: block.doneOpen = !block.doneOpen
            Keys.onEnterPressed: block.doneOpen = !block.doneOpen
            Rectangle {
                visible: parent.activeFocus
                anchors.fill: parent
                anchors.margins: -3
                radius: Theme.radiusSmall
                color: "transparent"
                border.width: 2
                border.color: Theme.accentText
            }
            RowLayout {
                id: doneRow
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                Icon {
                    Layout.preferredWidth: 15
                    Layout.preferredHeight: 15
                    name: "check"
                    color: Theme.success
                    strokeWidth: 2.4
                }
                Text {
                    text: qsTrId("practice.points_done", block.donePoints.length)
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                    Accessible.ignored: true
                }
                Icon {
                    Layout.preferredWidth: 14
                    Layout.preferredHeight: 14
                    name: "chevronDown"
                    rotation: block.doneOpen ? 180 : 0
                    color: Theme.icon
                }
            }
            TapHandler { onTapped: block.doneOpen = !block.doneOpen }
        }
        Repeater {
            model: block.foldDone && block.doneOpen ? block.donePoints : []
            IdeaPoint {
                required property var modelData
                text: modelData.text
                done: true
                priv: modelData.priv
                mark: "✓"
            }
        }
    }
}
