// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Round icon-only button (44 px touch target). Set Accessible.name / text for screen readers.
// "quiet" drops the permanent fill and shows the same 32 px rounded highlight as the
// drag handles while pressed, hovered or focused.

import QtQuick
import QtQuick.Controls

AbstractButton {
    id: button

    property string iconName
    property bool filled: false
    property color tint: filled ? Theme.textOnAccent : Theme.text
    property color fill: filled ? Theme.accent : Theme.surface
    property int size: Theme.touchTarget
    //! The glyph size; the button itself keeps its touch target
    property int iconSize: Math.round(size * 0.5)
    //! No permanent fill; a 32 px rounded highlight appears while pressed or focused
    property bool quiet: false
    //! Rotation of the glyph in degrees (e.g. a chevron that flips when unfolded)
    property real iconRotation: 0

    implicitWidth: size
    implicitHeight: size
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    Accessible.role: Accessible.Button
    Accessible.name: text

    Tip {
        text: button.text
    }

    background: Item {
        Rectangle {
            anchors.centerIn: parent
            width: button.quiet ? 32 : parent.width
            height: button.quiet ? 32 : parent.height
            radius: button.quiet ? 8 : width / 2
            color: button.quiet ? "transparent" : button.fill
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: Theme.text
                opacity: button.down ? 0.12 : button.hovered ? 0.05 : 0
            }
        }
        Rectangle {
            anchors.centerIn: parent
            width: button.quiet ? 32 : parent.width
            height: button.quiet ? 32 : parent.height
            radius: button.quiet ? 8 : width / 2
            color: "transparent"
            border.width: button.visualFocus ? 2 : 0
            border.color: Theme.accentText
        }
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            width: button.iconSize
            height: button.iconSize
            name: button.iconName
            color: button.tint
            strokeWidth: button.iconName === "more" ? 2.4 : 2
            rotation: button.iconRotation
            Behavior on rotation {
                enabled: button.iconRotation !== 0
                NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
            }
        }
    }
}
