// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// "On which days did you practise?": the days since the last lesson, a week per line. Days to
// come are there but cannot be tapped. The teacher can switch this off (current.practiceDays
// is empty then).

import QtQuick
import QupilStudent

Card {
    id: card
    property var days: []        // {date, on, future}
    property string since

    objectName: "practiceDays"
    spacing: 8
    T {
        width: parent.width
        text: qsTrId("s.days.title")
        font.pixelSize: 13
        font.weight: Font.Bold
        color: Theme.textMuted
    }
    Grid {
        id: grid
        width: parent.width
        columns: 7
        spacing: 6
        Repeater {
            model: card.days
            Rectangle {
                id: day
                required property var modelData
                objectName: "day-" + modelData.date
                width: Math.floor((grid.width - 6 * grid.spacing) / 7)
                height: 40
                radius: 11
                color: modelData.on ? Theme.accent : area.pressed ? Theme.border : Theme.surfaceAlt
                opacity: modelData.future ? 0.45 : 1
                T {
                    anchors.centerIn: parent
                    text: Fmt.date(day.modelData.date, "s.fmt.weekday").replace(".", "")
                    font.pixelSize: 14
                    font.weight: Font.Bold
                    color: day.modelData.on ? "white" : Theme.textSecondary
                    wrapMode: Text.NoWrap
                }
                TapArea {
                    id: area
                    anchors.fill: parent
                    anchors.margins: -3
                    enabled: !day.modelData.future
                    key: day.objectName
                    role: Accessible.CheckBox
                    name: Fmt.date(day.modelData.date, "s.fmt.long")
                    checked: day.modelData.on
                    onClicked: StudentApp.setPracticeDay(day.modelData.date, !day.modelData.on)
                }
            }
        }
    }
    T {
        width: parent.width
        text: qsTrId("s.days.since").arg(Fmt.date(card.since, "s.fmt.long"))
        color: Theme.textMuted
        font.pixelSize: 13
    }
}
