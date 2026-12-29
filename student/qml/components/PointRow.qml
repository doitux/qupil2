// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
// One point of a task: open with a dot, done with a tick
import QtQuick
import QupilStudent

Item {
    id: point
    property string text
    property bool done: false
    property bool struck: done
    property int weight: Font.Normal

    implicitHeight: label.implicitHeight
    Rectangle {
        visible: !point.done
        x: 5; y: 7
        width: 6; height: 6; radius: 3
        color: Theme.accentText
    }
    Rectangle {
        visible: point.done
        y: 1
        width: 17; height: 17; radius: 8.5
        color: Theme.successSoft
        Icon { anchors.centerIn: parent; width: 11; height: 11; name: "check"; color: Theme.success; strokeWidth: 3 }
    }
    T {
        id: label
        x: 26
        width: parent.width - x
        text: point.text
        font.pixelSize: 15
        font.weight: point.weight
        font.strikeout: point.struck
        color: point.struck ? Theme.textMuted : Theme.textSecondary
    }
}
