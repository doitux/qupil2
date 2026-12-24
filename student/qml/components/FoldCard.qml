// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
// "Paused · 1", "Done · 4": folded, a tap shows what is in it
import QtQuick
import QupilStudent

Card {
    id: card
    property string title
    property bool open: false
    default property alias inner: inside.data

    spacing: 10
    Item {
        objectName: card.objectName + "-head"
        width: parent.width
        height: Math.max(titleText.implicitHeight, 22)
        Accessible.role: Accessible.Button
        Accessible.name: card.title
        T {
            id: titleText
            width: parent.width - 30
            anchors.verticalCenter: parent.verticalCenter
            text: card.title
            font.weight: Font.Bold
            color: Theme.textSecondary
        }
        Icon {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 18; height: 18
            name: card.open ? "chevronUp" : "chevronDown"
            color: Theme.textMuted
            strokeWidth: 2.4
        }
        MouseArea { anchors.fill: parent; anchors.margins: -12; onClicked: card.open = !card.open }
    }
    Column {
        id: inside
        visible: card.open
        width: parent.width
        spacing: 10
    }
}
