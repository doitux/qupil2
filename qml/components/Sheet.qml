// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Editor container: a bottom sheet on phones, a centered card on wide screens.
// Header: Cancel · Title · Save. Children go into a scrolling column.
//
//   Sheet { id: sheet; title: qsTrId("note.new"); onAccepted: save() ; InputField { … } }

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Popup {
    id: sheet

    //! The open data closes (test mode on or off, restore, take-over): every sheet closes
    //! itself, without saving, so nothing of the old data reaches the new one (review rounds
    //! 11 and 12). Only a sheet that shows the switch itself keeps open (pairing)
    property bool keepOnDataClosing: false
    Connections {
        target: App
        function onDataClosing() {
            if (!sheet.keepOnDataClosing && sheet.visible)
                sheet.close()
        }
    }

    property string title
    property string acceptText: qsTrId("common.save")
    property string rejectText: qsTrId("common.cancel")
    property bool canAccept: true
    //! Why saving is not possible yet: the item that needs attention. Save then stays
    //! tappable and, instead of saving, scrolls there (acceptRefused: the editor marks it)
    property Item problem: null
    property bool showAccept: true
    /*!
        A second, publishing action next to "Save" (decision 17.12.2026, "Tastatur B"): the
        lesson window's "Stunde abschließen". Phones without keyboard: both buttons side by
        side at the bottom. Tablets: Save in the header, the second one big at the bottom.
        While typing (keyboard up): Save in the header, the second one small at the right of
        the bar above the keyboard. The buttons sit at the sheet's edge and never scroll.
    */
    property string secondText
    property string secondShortText: secondText
    property bool canSecond: true
    readonly property bool hasSecond: secondText !== ""
    signal secondAccepted()
    //! accepted() comes with secondPending true (the handler saves and publishes), then
    //! secondAccepted()
    function acceptSecond() {
        if (!canSecond)
            return
        secondPending = true
        accept()
        if (secondPending) {
            secondPending = false
            secondAccepted()
        }
    }
    property bool secondPending: false
    //! Big button at the bottom instead of the text button in the header (phones), but not
    //! while typing: then Save is in the header, the big button would take room from the text
    property bool bottomButton: compact && !typing
    //! The on-screen keyboard is open (phones, tablets)
    readonly property bool keyboardShown: Qt.inputMethod.visible || App.keyboardHeight > 0
    /*!
        Laid out for the on-screen keyboard. Nothing may change places while the sheet slides
        in or out (it flickered: the keyboard comes and goes at the same time):
        - opening with the cursor in a field (the keyboard comes): laid out for it at once
        - while open: follows the keyboard (gone only after a moment: it may just be moving
          from one field to the next), Save moves over smoothly
        - closing: stays as it is (dismiss)
        The sheet ends above the keyboard (Nav.keyboardInset), and the cursor stays in view
        (revealCursor).
    */
    property bool typing: false
    //! Closing, waiting for the keyboard to go down first (dismiss)
    property bool leaving: false
    default property alias content: column.data
    //! A bar at the bottom of the sheet, right above the on-screen keyboard (or at the bottom
    //! of the window without one) – the note editor's format buttons: there the system's
    //! menu for a selection (which comes up above the selection) does not cover them
    property alias toolbar: toolbarRow.data
    property bool toolbarShown: false

    readonly property bool compact: parent ? parent.width < 720 : true

    signal accepted()
    signal rejected()
    signal acceptRefused()

    function accept() {
        if (leaving)
            return
        if (!canAccept) {
            secondPending = false
            if (problem) {
                reveal(problem)
                acceptRefused()
            }
            return
        }
        refused = false
        accepted()
        if (refused) {
            secondPending = false
            return
        }
        dismiss()
    }
    //! For the handler of accepted(): saving did not work. The sheet stays with what was typed
    property bool refused: false
    function notSaved(text) {
        refused = true
        Nav.toast(text || qsTrId("booklet.error.save"))
    }
    //! Saves what was changed in the form of a stored record, for its handler of accepted(): editor has
    //! draft, loaded and fields(). Changed elsewhere meanwhile, day and time are shown as they are now
    function saveForm(editor, entity, id) {
        const answer = Data.saveForm(entity, id, editor.loaded, editor.fields())
        if (answer.error === "")
            return true
        editor.draft = Object.assign({}, editor.draft, answer.now)
        editor.loaded = Object.assign({}, editor.loaded, answer.now)
        notSaved(answer.error)
        return false
    }
    //! Scrolls the editor so that item is in view
    function reveal(item) {
        const top = item.mapToItem(flick.contentItem, 0, 0).y - 24
        const bottom = top + item.height + 48
        let y = flick.contentY
        if (top < y)
            y = top
        else if (bottom > y + flick.height)
            y = bottom - flick.height
        scroll.to = Math.max(0, Math.min(y, flick.contentHeight - flick.height))
        scroll.restart()
    }
    function reject() {
        if (leaving)
            return
        rejected()
        dismiss()
    }
    /*!
        Closes the sheet. iOS, with the on-screen keyboard open: it goes down first while the
        sheet stays (Qupil's view moves back down with it), then the sheet fades out. Android:
        at once, the keyboard goes down while the sheet fades (the page under it keeps its
        size there).
    */
    function dismiss() {
        if (leaving || !visible)
            return
        if (App.desktop || Qt.platform.os === "android" || !keyboardShown) {
            close()
            return
        }
        heldHeight = height
        heldY = y
        leaving = true
        Qt.inputMethod.hide()
        leaveAtLatest.restart()
    }
    //! The keyboard is down (or never comes): Save in the header goes to the bottom
    Timer {
        id: keyboardGone
        interval: 400
        onTriggered: {
            if (sheet.opened && !sheet.leaving && !sheet.keyboardShown) {
                sheet.typing = false
                if (Nav.expectKeyboard)
                    Nav.keyboardStayedAway()
                Nav.expectKeyboard = false
            }
        }
    }
    onKeyboardShownChanged: {
        if (leaving) {
            if (!keyboardShown)
                leaveSettled.restart()
            return
        }
        if (!opened)
            return
        if (keyboardShown) {
            keyboardGone.stop()
            typing = true
            Nav.expectKeyboard = false
        } else {
            keyboardGone.restart()
        }
    }
    Timer {
        id: leaveSettled
        interval: 90
        onTriggered: if (sheet.leaving) sheet.close()
    }
    Timer {
        id: leaveAtLatest
        interval: 450
        onTriggered: if (sheet.leaving) sheet.close()
    }
    /*!
        Keeps the cursor of the field being typed in visible in the sheet, above the keyboard
        (when the sheet gets smaller for the keyboard, and while typing). iOS would otherwise
        move the whole view, Android would leave it under the keyboard.
    */
    function revealCursor() {
        if (!typing || !visible)
            return
        const item = contentItem.Window.activeFocusItem
        if (!item || item.cursorRectangle === undefined)
            return
        let p = item
        while (p && p !== flick.contentItem)
            p = p.parent
        if (!p)
            return
        const r = item.cursorRectangle
        const cursorTop = item.mapToItem(flick.contentItem, r.x, r.y).y
        const cursorBottom = cursorTop + r.height
        // Room below for the next line (iOS checks the cursor with a margin of its own).
        // Only a strip left (a phone held sideways, keyboard up): the margins do not fit,
        // just the cursor (with both rules at once the view went back and forth)
        const roomy = cursorBottom + 48 - (cursorTop - 16) <= flick.height
        const top = roomy ? cursorTop - 16 : cursorTop
        const bottom = roomy ? cursorBottom + 48 : cursorBottom
        let y = flick.contentY
        if (top < y)
            y = top
        else if (bottom > y + flick.height)
            y = bottom - flick.height
        y = Math.max(0, Math.min(y, flick.contentHeight - flick.height))
        if (Math.abs(y - flick.contentY) > 0.5)
            flick.contentY = y
        Qt.callLater(keepView)
    }
    Connections {
        target: sheet.typing ? sheet.contentItem.Window.activeFocusItem : null
        ignoreUnknownSignals: true
        function onCursorRectangleChanged() { sheet.revealCursor() }
    }
    //! iOS moves the whole view when the cursor seems hidden: not while an editor is open
    function keepView() {
        App.keepViewInPlace()
    }
    onVisibleChanged: Nav.openSheets = Math.max(0, Nav.openSheets + (visible ? 1 : -1))
    //! The field with the cursor, if the focus is in one
    function typingField() {
        const item = contentItem.Window.activeFocusItem
        return item && item.cursorPosition !== undefined && !item.readOnly
    }
    onAboutToShow: {
        leaving = false
        closing = false
        typing = false
        // The editor puts the cursor in a field right after open(): the keyboard comes
        Qt.callLater(() => {
            if (!App.desktop && sheet.visible && !sheet.closing && sheet.typingField()) {
                sheet.typing = true
                if (!sheet.keyboardShown)
                    Nav.expectKeyboard = true
            }
        })
    }
    onOpened: {
        if (keyboardShown)
            typing = true
        else if (typing)
            keyboardGone.restart()
    }
    // While it fades out (or waits for the keyboard to go down), the sheet keeps its place
    // and size
    property bool closing: false
    property real heldHeight: 0
    property real heldY: 0
    onAboutToHide: {
        if (!leaving) {
            heldHeight = height
            heldY = y
        }
        closing = true
        leaving = false
        Nav.expectKeyboard = false
        leaveSettled.stop()
        leaveAtLatest.stop()
        keyboardGone.stop()
    }
    Binding {
        target: sheet
        property: "height"
        value: sheet.heldHeight
        when: sheet.closing || sheet.leaving
        restoreMode: Binding.RestoreBinding
    }
    Binding {
        target: sheet
        property: "y"
        value: sheet.heldY
        when: sheet.closing || sheet.leaving
        restoreMode: Binding.RestoreBinding
    }

    parent: Overlay.overlay
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 0

    width: compact ? parent.width : Math.min(620, parent.width - 48)
    //! Room taken at the bottom by the on-screen keyboard (moves with it)
    readonly property real keyboardInset: Nav.keyboardInset
    //! A low window (a phone held sideways): with the keyboard up only a strip is left, so
    //! the sheet keeps just a small gap at the top (the field with the cursor stays in view)
    readonly property bool lowWindow: parent ? parent.height < 500 : false
    readonly property real gap: lowWindow ? 8 : compact ? 24 : 48
    height: compact ? parent.height - gap - keyboardInset
                    : Math.min(parent.height - gap - keyboardInset, header.implicitHeight + column.implicitHeight + 40
                                                                   + (sheet.bottomButton || (sheet.hasSecond && !sheet.typing) ? 76 : 0)
                                                                   // grows with the bar (it comes with the keyboard)
                                                                   + toolbarArea.shown * (toolbarArea.rowHeight + 24))
    x: compact ? 0 : Math.round((parent.width - width) / 2)
    y: compact ? parent.height - keyboardInset - height : Math.round((parent.height - keyboardInset - height) / 2)

    Overlay.modal: Rectangle { color: Theme.overlay }

    enter: Transition {
        NumberAnimation {
            property: sheet.compact ? "y" : "opacity"
            from: sheet.compact ? sheet.parent.height : 0
            to: sheet.compact ? sheet.parent.height - sheet.keyboardInset - sheet.height : 1
            duration: 220
            easing.type: Easing.OutCubic
        }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 120 }
    }

    background: Rectangle {
        radius: sheet.compact ? 24 : Theme.radiusLarge
        color: Theme.surface
        // square bottom corners on phones
        Rectangle {
            visible: sheet.compact
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 24
            color: Theme.surface
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        Rectangle {
            visible: sheet.compact
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            implicitWidth: 40
            implicitHeight: 5
            radius: 3
            color: Theme.border
        }

        // Anchored, not a RowLayout: when Save came into the header (keyboard open), the
        // layout did not follow and Save lay over "Cancel"
        Item {
            id: header
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            Layout.topMargin: sheet.compact ? 4 : 10
            implicitHeight: Math.max(cancelButton.implicitHeight, titleText.implicitHeight)

            ActionButton {
                id: cancelButton
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                kind: "quiet"
                text: sheet.rejectText
                // A tap must not take the focus from the text: the keyboard would start to
                // go down (and the sheet change) before the sheet closes
                focusPolicy: Qt.TabFocus
                onClicked: sheet.reject()
            }
            // Centred, as far as it fits between the buttons (a long one moves a little to
            // the right and is shortened if need be)
            Text {
                id: titleText
                readonly property real leftRoom: cancelButton.width + 4
                readonly property real rightRoom: headerAccept.visible ? headerAccept.width + 4 : 0
                readonly property bool centred: implicitWidth <= header.width - 2 * Math.max(leftRoom, rightRoom)
                x: centred ? Math.round((header.width - implicitWidth) / 2) : leftRoom
                width: centred ? implicitWidth : Math.max(0, header.width - leftRoom - rightRoom)
                anchors.verticalCenter: parent.verticalCenter
                horizontalAlignment: Text.AlignHCenter
                text: sheet.title
                elide: Text.ElideRight
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 17
                font.weight: Font.ExtraBold
            }
            ActionButton {
                id: headerAccept
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                visible: sheet.showAccept && !sheet.bottomButton
                // Filled like the big button at the bottom: where to save is clear at a glance
                kind: "primary"
                text: sheet.acceptText
                enabled: sheet.canAccept || sheet.problem !== null
                focusPolicy: Qt.TabFocus
                onClicked: sheet.accept()
                // Comes in softly when the keyboard opens while the sheet is open
                opacity: visible ? 1 : 0
                Behavior on opacity {
                    enabled: sheet.opened && !sheet.leaving
                    NumberAnimation { duration: 160 }
                }
            }
        }

        Flickable {
            id: flick
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: column.implicitHeight + 32
            boundsBehavior: Flickable.StopAtBounds
            onHeightChanged: sheet.revealCursor()
            ScrollBar.vertical: ScrollBar {}

            NumberAnimation {
                id: scroll
                target: flick
                property: "contentY"
                duration: 250
                easing.type: Easing.OutCubic
            }

            ColumnLayout {
                id: column
                x: 20
                y: 12
                width: flick.width - 40
                spacing: 16
            }
        }

        Item {
            id: toolbarArea
            property real shown: sheet.toolbarShown || (sheet.hasSecond && sheet.typing) ? 1 : 0
            readonly property real rowHeight: Math.max(toolbarRow.implicitHeight, sheet.hasSecond && sheet.typing ? 40 : 0)
            Behavior on shown {
                enabled: sheet.opened && !sheet.leaving
                NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
            }
            visible: shown > 0
            clip: true
            Layout.fillWidth: true
            Layout.preferredHeight: shown * (rowHeight + 16)
            Layout.bottomMargin: sheet.compact || sheet.bottomButton ? 0 : 8
            Rectangle {
                width: parent.width
                height: 1
                color: Theme.divider
            }
            // Narrow phones: the buttons scroll sideways instead of running under the second
            // action (review round 2)
            Flickable {
                id: toolbarFlick
                objectName: "sheetToolbar"
                x: 20
                y: 8
                width: (secondSmall.visible ? secondSmall.x - 8 : parent.width - 20) - x
                height: toolbarRow.implicitHeight
                contentWidth: toolbarRow.implicitWidth
                contentHeight: height
                clip: true
                interactive: contentWidth > width + 0.5
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                opacity: toolbarArea.shown
                RowLayout {
                    id: toolbarRow
                    spacing: 6
                }
            }
            // The second action, small, at the right of the bar above the keyboard
            ActionButton {
                id: secondSmall
                objectName: "sheetSecondSmall"
                visible: sheet.hasSecond && sheet.typing
                anchors.right: parent.right
                anchors.rightMargin: 16
                y: 8 + Math.max(0, (toolbarArea.rowHeight - height) / 2)
                height: 40
                kind: "lime"
                text: sheet.secondShortText
                enabled: sheet.canSecond
                focusPolicy: Qt.TabFocus
                opacity: toolbarArea.shown
                onClicked: sheet.acceptSecond()
            }
        }

        // Big Save button (phones). Folds away and back smoothly when the keyboard comes or
        // goes while the sheet is open, instead of jumping
        Item {
            id: bottomArea
            // Tablets: the second action alone at the bottom (Save is in the header)
            property real shown: (sheet.bottomButton && sheet.showAccept) || (sheet.hasSecond && !sheet.compact && !sheet.typing) ? 1 : 0
            Behavior on shown {
                enabled: sheet.opened && !sheet.leaving
                NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
            }
            visible: shown > 0
            clip: true
            Layout.fillWidth: true
            Layout.preferredHeight: shown * (8 + 54 + 20)
            ActionButton {
                visible: sheet.bottomButton && sheet.showAccept
                x: 20
                y: 8
                width: sheet.hasSecond ? (parent.width - 52) / 2 : parent.width - 40
                height: 54
                opacity: bottomArea.shown
                kind: sheet.hasSecond ? "secondary" : "primary"
                text: sheet.acceptText
                enabled: sheet.canAccept || sheet.problem !== null
                focusPolicy: Qt.TabFocus
                font.pixelSize: 17
                font.weight: Font.ExtraBold
                onClicked: sheet.accept()
            }
            ActionButton {
                visible: sheet.hasSecond && (sheet.bottomButton || !sheet.compact)
                x: sheet.bottomButton && sheet.showAccept ? 32 + (parent.width - 52) / 2 : 20
                y: 8
                width: sheet.bottomButton && sheet.showAccept ? (parent.width - 52) / 2 : parent.width - 40
                height: 54
                opacity: bottomArea.shown
                kind: "lime"
                text: sheet.bottomButton && sheet.showAccept ? sheet.secondShortText : sheet.secondText
                enabled: sheet.canSecond
                focusPolicy: Qt.TabFocus
                font.pixelSize: 17
                font.weight: Font.ExtraBold
                onClicked: sheet.acceptSecond()
            }
        }
    }
}
