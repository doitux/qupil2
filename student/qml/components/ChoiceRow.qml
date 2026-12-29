// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
// "Practised" and below it "not at all · hardly · some · a lot": words to tap, from little to
// much, over the whole width (in long languages on two lines). 0 = nothing chosen
import QtQuick
import QupilStudent

Column {
    id: row
    property string label
    property var choices: []          // {value, text}
    property int value: 0
    property color selectedColor: Theme.inverse
    property color selectedText: Theme.textOnInverse
    signal picked(int value)

    spacing: 6
    T {
        width: parent.width
        text: row.label
        font.pixelSize: 13
        font.weight: Font.Bold
        color: Theme.textMuted
    }
    Flow {
        id: flow
        width: parent.width
        spacing: 6
        // What the words leave of the line, the same for each; nothing when they need two lines
        readonly property real spare: {
            let used = 0
            for (let i = 0; i < pills.count; ++i)
                used += pills.itemAt(i)?.implicitWidth ?? 0
            return Math.max(0, Math.floor((width - used - spacing * (pills.count - 1)) / Math.max(1, pills.count)))
        }
        Repeater {
            id: pills
            model: row.choices
            Pill {
                objectName: row.objectName + "-" + modelData.value
                required property var modelData
                width: implicitWidth + flow.spare
                text: modelData.text
                selected: row.value === modelData.value
                selectedColor: row.selectedColor
                selectedText: row.selectedText
                onClicked: row.picked(selected ? 0 : modelData.value)
            }
        }
    }
}
