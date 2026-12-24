// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The lesson history of the test mode (phase 3, schema 9; decision 17.12.2026, as in the
// trial): one entry per closed lesson, newest first. The newest is open, the others folded
// to one line per kind (new, goes on, finished, paused, resumed) and the feedback. Open, an
// entry shows per task what came new (+), what was done (✓, single points too), what goes
// on unchanged, the feedback of the practice phase after that lesson, and the lesson's note.
// Only the newest lesson can be corrected; a corrected lesson keeps its version before.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Card {
    id: card
    objectName: "practiceHistoryCard"

    //! Data.practiceHistory: [{ id, date, round, resting, corrected_at, correctable, lines,
    //! original, feedback, note }]
    property var entries: []
    //! The student reads along in the app: a missing answer is worth a line
    property bool coupled: false
    property string firstName
    //! Entries unfolded or folded by hand (id -> bool); the newest starts open
    property var opened: ({})
    //! Entries showing their version before the correction
    property var originals: ({})
    property int shownCount: 4
    signal correctRequested()

    spacing: 8

    function isOpen(id, index) { return opened[id] !== undefined ? opened[id] : index === 0 }
    function flip(id, index) {
        const next = Object.assign({}, opened)
        next[id] = !isOpen(id, index)
        opened = next
    }
    function flipOriginal(id) {
        const next = Object.assign({}, originals)
        next[id] = !next[id]
        originals = next
    }
    function kindWord(line) {
        switch (line.kind) {
        case "new": return qsTrId("practice.kind.new")
        case "done": return qsTrId("practice.kind.done")
        case "paused": return line.until ? qsTrId("practice.kind.paused_until").arg(Data.formatDate(line.until)) : qsTrId("practice.kind.paused")
        case "resumed": return qsTrId("practice.kind.resumed")
        default: return qsTrId("practice.kind.on")
        }
    }
    //! Folded: one line per kind, "G-Dur-Tonleiter (+2, 1 ✓) · Bourrée"
    function summary(lines, kind) {
        return lines.filter(l => l.kind === kind).map(l => {
            const added = l.changes.filter(c => c.kind === "+").length
            const done = l.changes.filter(c => c.kind === "✓").length
            const parts = []
            if (added > 0)
                parts.push(qsTrId("practice.summary.added", added))
            if (done > 0)
                parts.push(qsTrId("practice.summary.done", done))
            return l.title + (parts.length > 0 ? " (" + parts.join(", ") + ")" : "")
        }).join(" · ")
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
        visible: card.entries.length === 0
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
        model: card.entries.slice(0, card.shownCount)
        delegate: ColumnLayout {
            id: entry
            required property var modelData
            required property int index
            readonly property bool open: card.isOpen(modelData.id, index)
            // Several lessons on one day are numbered (OP-59)
            readonly property string day: modelData.of_day > 0
                ? qsTrId("practice.history.nth").arg(Data.formatDate(modelData.date, true)).arg(modelData.of_day)
                : Data.formatDate(modelData.date, true)
            readonly property bool showOriginal: !!card.originals[modelData.id]
            readonly property var lines: showOriginal ? modelData.original : modelData.lines
            readonly property bool waiting: index === 0 && card.coupled && modelData.round !== ""
                                            && Object.keys(modelData.feedback || {}).length === 0
            Layout.fillWidth: true
            spacing: 6

            Rectangle {
                visible: entry.index > 0
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                implicitHeight: 1
                color: Theme.divider
            }

            // Head: arrow, date, "corrected", and "Korrigieren" for the newest
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                // A button again (review round 8): Tab reaches it, Space and Enter fold it
                AbstractButton {
                    id: head
                    Layout.fillWidth: true
                    // A touch target like the other heads (Theme.touchTarget, as on main); no
                    // padding: the arrow stays in line with the folded rows below
                    implicitHeight: Math.max(Theme.touchTarget, headRow.implicitHeight)
                    focusPolicy: Qt.StrongFocus
                    leftPadding: 0
                    rightPadding: 0
                    Accessible.role: Accessible.Button
                    Accessible.name: (entry.open ? qsTrId("practice.history.fold") : qsTrId("practice.history.unfold"))
                                     .arg(entry.day)
                    Accessible.onPressAction: card.flip(entry.modelData.id, entry.index)
                    onClicked: card.flip(entry.modelData.id, entry.index)
                    Keys.onReturnPressed: card.flip(entry.modelData.id, entry.index)
                    Keys.onEnterPressed: card.flip(entry.modelData.id, entry.index)
                    background: Rectangle {
                        radius: 8
                        color: head.down ? Theme.surfaceSunken : head.hovered ? Theme.surfaceAlt : "transparent"
                        border.width: head.visualFocus ? 2 : 0
                        border.color: Theme.accentText
                    }
                    contentItem: RowLayout {
                        id: headRow
                        spacing: 8
                        Icon {
                            Layout.preferredWidth: 16
                            Layout.preferredHeight: 16
                            name: "chevronDown"
                            rotation: entry.open ? 180 : 0
                            color: Theme.icon
                        }
                        Text {
                            text: entry.day
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: 16
                            font.weight: Font.Bold
                            Accessible.ignored: true
                        }
                        Rectangle {
                            visible: entry.modelData.corrected_at !== ""
                            implicitWidth: corrText.implicitWidth + 12
                            implicitHeight: 20
                            radius: 10
                            color: Theme.surfaceAlt
                            Accessible.role: Accessible.StaticText
                            Accessible.name: qsTrId("practice.corrected_on").arg(Data.formatDate(entry.modelData.corrected_at.substring(0, 10)))
                            Text {
                                id: corrText
                                anchors.centerIn: parent
                                // Short on the card (room for "Korrigieren"); the day in the name
                                text: qsTrId("practice.corrected")
                                Accessible.ignored: true
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.Bold
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
                IdeaLink {
                    visible: entry.modelData.correctable && entry.open
                    iconName: "edit"
                    text: qsTrId("practice.correct")
                    onClicked: card.correctRequested()
                }
            }

            // Folded: one line per kind and the feedback
            ColumnLayout {
                visible: !entry.open
                Layout.fillWidth: true
                Layout.leftMargin: 24
                spacing: 3
                Repeater {
                    model: entry.modelData.resting
                           ? [{ label: qsTrId("practice.history.lesson"), text: qsTrId("practice.history.resting") }]
                           : [{ label: qsTrId("practice.summary.new"), text: card.summary(entry.modelData.lines, "new") },
                              { label: qsTrId("practice.summary.on"), text: card.summary(entry.modelData.lines, "on") },
                              { label: qsTrId("practice.summary.finished"), text: card.summary(entry.modelData.lines, "done") },
                              { label: qsTrId("practice.summary.paused"), text: card.summary(entry.modelData.lines, "paused") },
                              { label: qsTrId("practice.summary.resumed"), text: card.summary(entry.modelData.lines, "resumed") }]
                    RowLayout {
                        required property var modelData
                        visible: modelData.text !== ""
                        Layout.fillWidth: true
                        spacing: 10
                        Text {
                            Accessible.role: Accessible.StaticText
                            Accessible.name: text
                            Layout.preferredWidth: 110
                            Layout.alignment: Qt.AlignTop
                            text: parent.modelData.label
                            color: Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: 14
                            font.weight: Font.DemiBold
                        }
                        Text {
                            Accessible.role: Accessible.StaticText
                            Accessible.name: text
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: parent.modelData.text
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: 14
                        }
                    }
                }
                RowLayout {
                    visible: Object.keys(entry.modelData.feedback || {}).length > 0
                    Layout.fillWidth: true
                    spacing: 10
                    Text {
                        Accessible.role: Accessible.StaticText
                        Accessible.name: text
                        Layout.preferredWidth: 110
                        Layout.alignment: Qt.AlignTop
                        text: qsTrId("practice.summary.feedback")
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 14
                        Repeater {
                            model: entry.modelData.lines.filter(l => !!(entry.modelData.feedback || {})[l.task_id])
                            Row {
                                required property var modelData
                                spacing: 6
                                Text {
                                    Accessible.role: Accessible.StaticText
                                    Accessible.name: text
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: parent.modelData.title
                                    color: Theme.textSecondary
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 14
                                }
                                FeedbackBars {
                                    anchors.verticalCenter: parent.verticalCenter
                                    practised: entry.modelData.feedback[parent.modelData.task_id].practised
                                    works: entry.modelData.feedback[parent.modelData.task_id].works
                                }
                            }
                        }
                    }
                }
            }

            // Open: per task what happened in this lesson
            ColumnLayout {
                visible: entry.open
                Layout.fillWidth: true
                Layout.leftMargin: 8
                spacing: 4
                Text {
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                    visible: entry.modelData.resting
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTrId("practice.history.resting")
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                }
                Text {
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                    visible: entry.showOriginal
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTrId("practice.original.shown")
                    color: Theme.accentText
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
                Repeater {
                    model: entry.open ? entry.lines : []
                    ColumnLayout {
                        id: lineBlock
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.topMargin: 4
                            spacing: 8
                            Rectangle {
                                Layout.alignment: Qt.AlignVCenter
                                implicitWidth: 7
                                implicitHeight: 7
                                radius: 4
                                color: lineBlock.modelData.kind === "done" ? Theme.switchOff : Theme.accentText
                            }
                            Icon {
                                visible: lineBlock.modelData.private
                                Layout.preferredWidth: 14
                                Layout.preferredHeight: 14
                                name: "lock"
                                color: Theme.icon
                            }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: lineBlock.modelData.title + "  "
                                color: Theme.text
                                font.family: Theme.fontFamily
                                font.pixelSize: 15
                                font.weight: Font.DemiBold
                                Accessible.name: lineBlock.modelData.title + ", " + card.kindWord(lineBlock.modelData)
                            }
                            Rectangle {
                                implicitWidth: kindText.implicitWidth + 12
                                implicitHeight: 20
                                radius: 10
                                color: lineBlock.modelData.kind === "done" ? Theme.surfaceAlt : Theme.accentSoft
                                Text {
                                    id: kindText
                                    anchors.centerIn: parent
                                    text: card.kindWord(lineBlock.modelData)
                                    color: lineBlock.modelData.kind === "done" ? Theme.textSecondary : Theme.accentText
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    font.weight: Font.Bold
                                    Accessible.ignored: true
                                }
                            }
                        }
                        Repeater {
                            model: lineBlock.modelData.changes
                            RowLayout {
                                id: changeRow
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.leftMargin: 18
                                spacing: 8
                                Text {
                                    Layout.preferredWidth: 14
                                    horizontalAlignment: Text.AlignHCenter
                                    text: changeRow.modelData.kind
                                    color: changeRow.modelData.kind === "✓" ? Theme.success : Theme.accentText
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 15
                                    font.weight: Font.ExtraBold
                                    Accessible.ignored: true
                                }
                                Icon {
                                    visible: changeRow.modelData.private
                                    Layout.preferredWidth: 13
                                    Layout.preferredHeight: 13
                                    name: "lock"
                                    color: Theme.icon
                                }
                                Text {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    text: changeRow.modelData.text
                                    color: Theme.text
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 15
                                    Accessible.name: (changeRow.modelData.kind === "✓" ? qsTrId("practice.change.done")
                                                                                       : qsTrId("practice.change.new")).arg(text)
                                }
                                Text {
                                    text: changeRow.modelData.kind === "✓" ? qsTrId("practice.change.done.short")
                                                                           : qsTrId("practice.change.new.short")
                                    color: Theme.textMuted
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 12
                                    Accessible.ignored: true
                                }
                            }
                        }
                        Text {
                            Accessible.role: Accessible.StaticText
                            Accessible.name: text
                            visible: lineBlock.modelData.open > 0
                            Layout.fillWidth: true
                            Layout.leftMargin: 40
                            wrapMode: Text.WordWrap
                            text: qsTrId("practice.points_unchanged", lineBlock.modelData.open)
                            color: Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: 14
                        }
                        FeedbackBars {
                            readonly property var answer: (entry.modelData.feedback || {})[lineBlock.modelData.task_id]
                            visible: !!answer && !entry.showOriginal
                            Layout.leftMargin: 18
                            practised: answer ? answer.practised : 0
                            works: answer ? answer.works : 0
                        }
                    }
                }
                Rectangle {
                    visible: entry.waiting && !entry.showOriginal
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    implicitHeight: waitRow.implicitHeight + 16
                    radius: Theme.radiusSmall
                    color: Theme.surfaceSunken
                    RowLayout {
                        id: waitRow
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
                            text: qsTrId("practice.feedback.waiting").arg(card.firstName)
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: 14
                        }
                    }
                }
                // The lesson's note (the teacher's own)
                Rectangle {
                    visible: !!entry.modelData.note && !entry.showOriginal
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    implicitHeight: noteColumn.implicitHeight + 20
                    radius: Theme.radiusSmall
                    color: Theme.surfaceSunken
                    ColumnLayout {
                        id: noteColumn
                        x: 12
                        y: 10
                        width: parent.width - 24
                        spacing: 4
                        RowLayout {
                            spacing: 6
                            Icon {
                                visible: !!entry.modelData.note && entry.modelData.note.private
                                Layout.preferredWidth: 13
                                Layout.preferredHeight: 13
                                name: "lock"
                                color: Theme.icon
                            }
                            Text {
                                Accessible.role: Accessible.StaticText
                                Accessible.name: text
                                text: qsTrId("practice.note.heading")
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: 12
                                font.weight: Font.Bold
                                font.capitalization: Font.AllUppercase
                            }
                        }
                        Text {
                            Accessible.role: Accessible.StaticText
                            Accessible.name: text
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            // (rich text: the ranges "Nur für mich" keep their tint)
                            textFormat: Text.RichText
                            text: entry.modelData.note ? Data.noteHtml(entry.modelData.note.content, Theme.noteMark) : ""
                            color: Theme.text
                            font.family: Theme.fontFamily
                            font.pixelSize: 15
                        }
                    }
                }
                IdeaLink {
                    visible: entry.modelData.corrected_at !== "" && entry.modelData.original.length > 0
                    iconName: "chevronDown"
                    text: entry.showOriginal ? qsTrId("practice.original.hide") : qsTrId("practice.original.show")
                    onClicked: card.flipOriginal(entry.modelData.id)
                }
            }
        }
    }

    IdeaLink {
        visible: card.entries.length > card.shownCount
        iconName: "chevronDown"
        text: qsTrId("practice.history.older", card.entries.length - card.shownCount)
        onClicked: card.shownCount = card.entries.length
    }
}
