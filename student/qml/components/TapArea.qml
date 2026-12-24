// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Something to tap that also answers to Tab with space or return, and to a screen reader. It
// says what it is itself (role, name, checked), the item below it does not.
// The lists of the page are built anew after every tap: with a key the focus comes back.

import QtQuick
import QupilStudent

MouseArea {
    id: area
    property string key
    property int role: Accessible.Button
    property string name
    property bool checked: false
    property real ringRadius: 11

    activeFocusOnTab: enabled
    Accessible.role: role
    Accessible.name: name
    Accessible.checkable: role === Accessible.CheckBox
    Accessible.checked: checked
    Accessible.focusable: enabled
    Accessible.onPressAction: if (enabled) area.clicked(null)
    Accessible.onToggleAction: if (enabled) area.clicked(null)

    function byKey() {
        Fmt.focusKey = key
        area.clicked(null)
    }
    // Reached by Tab below or above the screen: the page follows
    onActiveFocusChanged: {
        if (!activeFocus)
            return
        let page = parent
        while (page && page.contentY === undefined)
            page = page.parent
        if (!page)
            return
        const y = mapToItem(page.contentItem, 0, 0).y
        if (y < page.contentY)
            page.contentY = Math.max(0, y - 12)
        else if (y + height > page.contentY + page.height)
            page.contentY = Math.max(0, y + height + 12 - page.height)
    }
    Keys.onSpacePressed: byKey()
    Keys.onReturnPressed: byKey()
    Keys.onEnterPressed: byKey()
    Component.onCompleted: {
        if (key === "" || Fmt.focusKey !== key)
            return
        Fmt.focusKey = ""
        forceActiveFocus(Qt.TabFocusReason)
    }

    Rectangle {
        visible: area.activeFocus
        anchors.fill: parent
        color: "transparent"
        radius: area.ringRadius
        border.width: 2
        border.color: Theme.accentText
    }
}
