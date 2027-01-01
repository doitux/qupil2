// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Main window. One layout for all devices:
//   narrow (phone, small window): tab bar at the bottom
//   wide (tablet, desktop):       sidebar on the left

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Qupil

ApplicationWindow {
    id: window

    width: 1100
    height: 720
    minimumWidth: 360
    minimumHeight: 560
    // Shown from main.cpp: on desktop systems where it was last time
    color: Theme.bg
    title: qsTrId("app.window_title").arg(App.versionText)

    font.family: Theme.fontFamily

    // Standard controls (combo box popups, scroll bars, …) follow the theme
    palette.window: Theme.bg
    palette.windowText: Theme.text
    palette.base: Theme.surface
    palette.alternateBase: Theme.surfaceAlt
    palette.text: Theme.text
    palette.button: Theme.surfaceAlt
    palette.buttonText: Theme.text
    palette.brightText: Theme.textOnAccent
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.textOnAccent
    palette.light: Theme.surfaceAlt
    palette.midlight: Theme.border
    palette.mid: Theme.border
    palette.dark: Theme.textMuted
    palette.placeholderText: Theme.textMuted
    palette.toolTipBase: Theme.inverse
    palette.toolTipText: Theme.textOnInverse

    readonly property bool compact: width < 720
    property int currentPage: 0
    //! A tab of the navigation was clicked: "More" always opens on its first level,
    //! whatever page of it was open before
    function selectPage(index) {
        const more = index === 4 ? loadedPage(4) : null
        if (more)
            more.home()
        currentPage = index
    }
    property Item pageLayout: null
    //! The page of a tab if it was made already (pages other than the schedule are made on
    //! their first visit: a faster start); null otherwise
    function loadedPage(index) {
        const loader = pageLayout ? pageLayout.children[index] : null
        return loader && loader.item ? loader.item : null
    }
    //! The page of a tab, made now if needed. fresh: it did not exist yet, so it missed
    //! the Nav signal that asked for it and has to be told directly
    function makePage(index) {
        const loader = pageLayout ? pageLayout.children[index] : null
        if (!loader)
            return { item: null, fresh: false }
        const fresh = !loader.active
        loader.active = true
        return { item: loader.item, fresh: fresh }
    }
    onCurrentPageChanged: makePage(currentPage)
    //! After the open data was switched: today, students and events are made new (B1, round 11)
    function moreHome() {
        const loader = pageLayout ? pageLayout.children[4] : null
        if (loader && loader.item)
            loader.item.home()
    }
    function renewDataPages() {
        for (let i = 0; i < 3; ++i) {
            const loader = pageLayout ? pageLayout.children[i] : null
            if (loader && loader.active) {
                loader.active = false
                loader.active = true
            }
        }
    }

    /*!
        System back button (Android), called from C++ (BackKey): one step back in
        the current tab, then to the first tab. False on the first screen: Qupil
        then goes to the background.
    */
    function goBack() {
        if (App.phase !== App.Ready || !pageLayout)
            return false
        const page = loadedPage(currentPage)
        if (page && typeof page.back === "function" && page.back())
            return true
        if (currentPage !== 0) {
            currentPage = 0
            return true
        }
        return false
    }

    // Static model: a language switch only re-evaluates the labels,
    // it does not destroy and re-create the navigation buttons.
    readonly property var navigation: ["calendar", "students", "events", "metronome", "more"]

    function navLabel(index) {
        switch (index) {
        case 0: return qsTrId("nav.schedule")
        case 1: return qsTrId("nav.students")
        case 2: return qsTrId("nav.events")
        case 3: return qsTrId("metronome.title")
        default: return qsTrId("nav.more")
        }
    }

    // First start (or unreadable data): setup screen, otherwise the app. Desktop: made after
    // the window's first frame, so it shows in its background colour at once, not black.
    // Phones and tablets show their launch screen until the first frame: it has to have the
    // content, an empty one ends the launch screen early and the content flickers in after it
    property bool firstFrame: !App.desktop
    onFrameSwapped: if (!firstFrame) Qt.callLater(() => window.firstFrame = true)

    // Room for the on-screen keyboard (Nav.keyboardInset). Editors (sheets) make room
    // themselves, the pages only when typing in a field on the page (search, settings).
    // - Android: the window keeps its size (App.keyboardHeight, measured by QupilActivity);
    //   the room grows and shrinks with the keyboard.
    // - iOS: the keyboard's height as soon as it starts to come or go (App.keyboardHeight,
    //   from UIKit's notification: Qt's keyboardRectangle has it only once the keyboard is
    //   there, the editor then jumped after the keyboard had slid in). The room grows and
    //   shrinks with the keyboard, in about its time and curve. Otherwise iOS moves the whole
    //   view up to show the cursor, and on the iPad an editor's header with Save went off the
    //   top. An editor that opens for typing makes room before the keyboard comes (its height
    //   last time, Nav.expectKeyboard), at once (the editor slides in meanwhile); the keyboard
    //   then takes that room over. While editors are open, iOS's own moving of the view is
    //   undone (App.holdViewForKeyboard): both together took the editor off the top. Pages
    //   keep iOS's way (they do not make room themselves there).
    readonly property bool ios: Qt.platform.os === "ios"
    readonly property real iosKeyboard: ios ? App.keyboardHeight : 0
    property real keyboardPortrait: 0
    property real keyboardLandscape: 0
    // A hardware keyboard on the iPad: the on-screen one does not come (or only its small
    // shortcut bar, floating: no room needed). Then no room in advance any more until the
    // on-screen keyboard is seen again; otherwise each editor would shrink and grow back.
    Connections {
        target: Nav
        function onKeyboardStayedAway() {
            if (window.width > window.height)
                window.keyboardLandscape = 0
            else
                window.keyboardPortrait = 0
        }
    }
    readonly property real expectedKeyboard: Nav.expectKeyboard ? (width > height ? keyboardLandscape : keyboardPortrait) : 0
    //! iOS: the room shown now (moves to the keyboard's height with it)
    property real iosRoom: 0
    function moveIosRoom() {
        const to = Math.max(iosKeyboard, expectedKeyboard)
        if (Math.abs(to - iosRoom) < 0.5 && !iosRoomMove.running)
            return
        iosRoomMove.stop()
        iosRoomMove.from = iosRoom
        iosRoomMove.to = to
        iosRoomMove.start()
    }
    NumberAnimation {
        id: iosRoomMove
        target: window
        property: "iosRoom"
        duration: 250
        easing.type: Easing.OutCubic
    }
    onIosKeyboardChanged: {
        if (iosKeyboard > 0) {
            if (width > height)
                keyboardLandscape = iosKeyboard
            else
                keyboardPortrait = iosKeyboard
        }
        roomLater.stop()
        moveIosRoom()
    }
    onExpectedKeyboardChanged: {
        if (expectedKeyboard > iosRoom) {
            // Room in advance: at once
            iosRoomMove.stop()
            iosRoom = expectedKeyboard
        } else {
            // No longer expected: the keyboard's own height decides (it may be just arriving)
            roomLater.restart()
        }
    }
    Timer {
        id: roomLater
        interval: 300
        onTriggered: window.moveIosRoom()
    }
    property real keyboardInset: ios ? iosRoom : App.keyboardHeight
    Behavior on keyboardInset {
        enabled: !window.ios
        NumberAnimation { duration: 250; easing.type: Easing.OutCubic }
    }
    Binding {
        target: Nav
        property: "keyboardInset"
        value: window.keyboardInset
    }
    function inPopup(item) {
        for (let p = item; p; p = p.parent)
            if (p === Overlay.overlay)
                return true
        return false
    }
    readonly property real pageKeyboardInset: !ios && activeFocusItem && !inPopup(activeFocusItem) ? keyboardInset : 0
    Connections {
        target: Nav
        enabled: window.ios
        function onOpenSheetsChanged() { App.holdViewForKeyboard(Nav.openSheets > 0) }
    }

    // Android: the system's status bar in the background colour, its navigation bar in the
    // colour of the tab bar (phones) or the background (tablets), with light or dark
    // symbols. Qupil's own light/dark choice can differ from the system's.
    readonly property color systemBarBottom: compact && App.phase === App.Ready ? Theme.surface : Theme.bg
    readonly property string systemBars: Qt.platform.os === "android" ? Theme.bg + " " + systemBarBottom + " " + Theme.dark : ""
    onSystemBarsChanged: if (systemBars !== "") App.setSystemBars(Theme.bg, systemBarBottom, Theme.dark)
    Component.onCompleted: if (systemBars !== "") App.setSystemBars(Theme.bg, systemBarBottom, Theme.dark)

    Loader {
        anchors.fill: parent
        anchors.bottomMargin: window.pageKeyboardInset
        active: window.firstFrame
        sourceComponent: App.phase === App.Ready ? mainUi : setupUi
    }

    Component {
        id: setupUi
        SetupPage {}
    }

    Component {
        id: mainUi

        RowLayout {
            spacing: 0

            // ------------------------------------------------------------ sidebar (wide)
            // Always on top: pages sliding in or out pass underneath, never over it
            Rectangle {
                visible: !window.compact
                z: 1
                Layout.fillHeight: true
                Layout.preferredWidth: 216
                color: Theme.surface

                Rectangle {
                    anchors.right: parent.right
                    width: 1
                    height: parent.height
                    color: Theme.border
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    anchors.topMargin: 28
                    spacing: 4

                    RowLayout {
                        Layout.leftMargin: 10
                        Layout.bottomMargin: 18
                        spacing: 8
                        Text {
                            text: "Qupil"
                            color: Theme.accentText
                            font.family: Theme.fontFamily
                            font.pixelSize: 24
                            font.weight: Font.ExtraBold
                        }
                        BuildChip {}
                    }

                    Repeater {
                        model: window.navigation
                        delegate: NavButton {
                            required property string modelData
                            required property int index
                            Layout.fillWidth: true
                            vertical: false
                            text: window.navLabel(index)
                            iconName: modelData
                            selected: window.currentPage === index
                            onClicked: window.selectPage(index)
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }

            // ------------------------------------------------------------ pages
            // Clipped: a page sliding in (student, lesson …) stays right of the sidebar
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                currentIndex: window.currentPage
                Component.onCompleted: window.pageLayout = this

                // The schedule at once, the others on their first visit (they stay then)
                Loader { sourceComponent: Component { SchedulePage {} } }
                Loader { active: false; sourceComponent: Component { StudentsPage {} } }
                Loader { active: false; sourceComponent: Component { EventsPage {} } }
                Loader { active: false; sourceComponent: Component { MetronomePage {} } }
                Loader { active: false; sourceComponent: Component { MorePage {} } }
            }
        }
    }

    // ---------------------------------------------------------------- tab bar (narrow)
    footer: Rectangle {
        readonly property bool shown: window.compact && App.phase === App.Ready
        visible: shown
        implicitHeight: shown ? 64 : 0
        color: Theme.surface

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.border
        }

        RowLayout {
            anchors.fill: parent
            anchors.topMargin: 4
            anchors.leftMargin: 4
            anchors.rightMargin: 4
            spacing: 0

            Repeater {
                model: window.navigation
                delegate: NavButton {
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    vertical: true
                    text: window.navLabel(index)
                    iconName: modelData
                    selected: window.currentPage === index
                    onClicked: window.selectPage(index)
                }
            }
        }
    }

    // ---------------------------------------------------------------- take-over / restore feedback
    // Shared by the setup screen and More › Data

    Popup {
        id: progressPopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 400)
        modal: true
        closePolicy: Popup.NoAutoClose
        visible: App.busy
        padding: 24
        Overlay.modal: Rectangle { color: Theme.overlay }
        background: Rectangle {
            radius: Theme.radiusLarge
            color: Theme.surface
        }
        contentItem: ColumnLayout {
            spacing: 14
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: App.testMode ? qsTrId("testmode.preparing") : qsTrId("migration.importing")
                color: Theme.text
                font.family: Theme.fontFamily
                font.pixelSize: 17
                font.weight: Font.Bold
            }
            ProgressBar {
                id: bar
                Layout.fillWidth: true
                from: 0
                to: 100
                value: App.progress
                background: Rectangle {
                    implicitHeight: 8
                    radius: 4
                    color: Theme.segment
                }
                contentItem: Item {
                    implicitHeight: 8
                    Rectangle {
                        width: bar.visualPosition * parent.width
                        height: parent.height
                        radius: 4
                        color: Theme.accent
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: window.stepLabel(App.progressStep)
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: 14
            }
        }
    }

    function stepLabel(step) {
        switch (step) {
        case "students": return qsTrId("nav.students")
        case "archive": return qsTrId("common.archive")
        case "lessons": return qsTrId("summary.step.lessons")
        case "pieces": return qsTrId("common.pieces")
        case "notes": return qsTrId("common.notes")
        case "activities": return qsTrId("common.activities")
        case "library": return qsTrId("library.title")
        case "events": return qsTrId("nav.events")
        case "reminders": return qsTrId("reminders.title")
        case "settings": return qsTrId("settings.title")
        default: return ""
        }
    }

    AppDialog {
        id: failedDialog
        iconName: "warning"
        destructive: true
        title: qsTrId("takeover.failed")
    }

    // After a take-over from More › Data (the setup screen shows its own summary)
    AppDialog {
        id: summaryDialog
        title: App.lastTakeOver.kind === "backup" ? qsTrId("summary.title.backup")
             : App.lastTakeOver.kind === "demo" ? qsTrId("summary.title.demo")
             : qsTrId("summary.title.legacy")
        acceptText: qsTrId("common.done")
        onAccepted: App.dismissTakeOver()
        TakeOverSummary {
            Layout.fillWidth: true
            result: App.lastTakeOver
        }
    }

    // Qupil from the Microsoft Store while the version from the setup is still installed:
    // offer to remove it, so there is one Qupil in the Start menu (the data is shared and stays)
    AppDialog {
        id: oldSetupDialog
        iconName: "backup"
        title: qsTrId("app.old_setup.title")
        text: qsTrId("app.old_setup.text").arg(App.setupInstallation.version || "")
        acceptText: qsTrId("app.old_setup.remove")
        rejectText: qsTrId("app.old_setup.later")
        onAccepted: {
            if (!App.removeSetupInstallation())
                Nav.toast(qsTrId("app.old_setup.failed"))
        }
    }
    Timer {
        interval: 2500
        running: App.storePackage && App.phase === App.Ready
        onTriggered: {
            if (App.setupInstallation.version === undefined)
                return
            // Not on top of the reminders at start or another question
            if (reminderDialog.visible || summaryDialog.visible || joinDialog.visible) {
                restart()
                return
            }
            oldSetupDialog.open()
        }
    }

    //! Screenshot tour: the note editor as it comes back with a draft (the latest note's text)
    function showDraftExample(membership) {
        const notes = Data.notes(membership)
        window.sheet("note").restoreDraft({ membershipId: membership, date: Data.today(), forAll: true,
                                            content: notes.length > 0 ? notes[0].content : "",
                                            savedOn: Data.today(), savedAt: "14:12" })
    }

    //! Closes all editor sheets (used by the screenshot tour)
    function closeEditors() {
        for (const name in sheets)
            sheets[name].close()
        reminderDialog.close()
    }

    // ---------------------------------------------------------------- editors used from every page
    // Made on first use, not at the start (a faster start); they stay then
    property var sheets: ({})
    function sheet(name) {
        if (!sheets[name]) {
            const components = { note: noteEditor, planFinish: planFinish, piece: pieceEditor, student: newStudent,
                                 lesson: lessonEditor, activity: activityEditor, reminder: reminderEditor,
                                 pairing: pairingSheet, tasks: taskEditor, booklet: bookletSheet }
            sheets[name] = components[name].createObject(window.contentItem)
        }
        return sheets[name]
    }
    Component { id: noteEditor; NoteEditor {} }
    Component { id: taskEditor; TaskEditor {} }
    Component { id: bookletSheet; BookletSheet {} }

    // A note or plan kept as a draft when Qupil went to the background or quit (Nav,
    // NoteEditor): its editor opens again once the data is there
    property bool draftChecked: false
    Timer {
        interval: 500
        running: App.phase === App.Ready && !window.draftChecked
        onTriggered: {
            window.draftChecked = true
            const d = Nav.noteDraft()
            if (!d || App.testMode)
                return
            // Also of a student deleted on another device since: saved, they are there again with it
            if (!Data.membershipInfo(d.membershipId).id) {
                Nav.clearNoteDraft()   // of other data
                return
            }
            console.info("Draft: note editor opened again")
            window.sheet("note").restoreDraft(d)
        }
    }
    Component {
        id: planFinish
        PlanFinish {
            onEditRequested: (membership, plan, content, rest, restCount, loaded) =>
                             window.sheet("note").fromPlan(membership, plan, content, rest, restCount, loaded)
            onLessonRequested: (membership, plan, content, rest, restCount, loaded) =>
                               window.sheet("note").lessonFromPlan(membership, plan, content, rest, restCount, loaded)
            onEditTasksRequested: (membership, plan, covered, privateText, rest, loaded) =>
                                  window.sheet("tasks").fromPlan(membership, plan, covered, privateText, rest, loaded)
        }
    }
    Component { id: pieceEditor; PieceEditor {} }
    Component { id: newStudent; NewStudent {} }
    Component { id: lessonEditor; LessonEditor {} }
    Component { id: activityEditor; ActivityEditor {} }
    Component { id: reminderEditor; ReminderEditor {} }
    Component { id: pairingSheet; PairingSheet {} }

    // Both devices had data when they were paired (or the data here was replaced)
    AppDialog {
        id: joinDialog
        property string peerId
        property string peerName
        property int mode: Sync.ReplaceLocal

        function ask(id, name) {
            peerId = id
            peerName = name
            mode = Sync.ReplaceLocal
            open()
        }

        iconName: "wifi"
        title: qsTrId("wifi.join.title")
        text: qsTrId("wifi.join.text").arg(peerName)
        rejectText: qsTrId("common.cancel")
        acceptText: qsTrId("wifi.join.action")
        onAccepted: Wifi.resolveJoin(peerId, mode)

        ChoiceOption {
            text: qsTrId("wifi.join.replace").arg(joinDialog.peerName)
            hint: qsTrId("sync.join.replace.hint")
            selected: joinDialog.mode === Sync.ReplaceLocal
            onClicked: joinDialog.mode = Sync.ReplaceLocal
        }
        ChoiceOption {
            text: qsTrId("wifi.join.merge")
            hint: qsTrId("sync.join.merge.hint")
            selected: joinDialog.mode === Sync.Merge
            onClicked: joinDialog.mode = Sync.Merge
        }
    }

    //! Today's lesson of a card with tasks when it is closed already and no other one is open
    function closedLessonToday(membership) {
        if (!App.testMode || !Data.practiceTasksAvailable() || Data.membershipInfo(membership).kind !== 1
                || !Data.practiceCardInfo(membership).managed)
            return ""
        const lesson = Data.practiceLesson(membership, Data.today())
        return lesson.closed ? lesson.entry_id : ""
    }
    AppDialog {
        id: secondLesson
        objectName: "secondLessonDialog"
        property string membership
        property string closed
        function ask(m, entry) {
            membership = m
            closed = entry
            open()
        }
        function go(entry) {
            close()
            window.sheet("note").editLesson(membership, Data.today(), entry)
        }
        iconName: "calendar"
        title: qsTrId("practice.second.title")
        text: qsTrId("practice.second.text")
        rejectText: qsTrId("common.cancel")
        acceptShown: false
        ActionButton {
            Layout.fillWidth: true
            kind: "primary"
            text: qsTrId("practice.second.new")
            onClicked: secondLesson.go("new")
        }
        ActionButton {
            Layout.fillWidth: true
            kind: "secondary"
            text: qsTrId("practice.second.view")
            onClicked: secondLesson.go(secondLesson.closed)
        }
    }

    Connections {
        target: Nav
        function onNewStudent() { window.sheet("student").start() }
        function onEditLesson(id, weekday) { window.sheet("lesson").edit(id, weekday) }
        // "+ Stunde" (from every page) on a day whose lesson is closed: asked first (OP-59)
        function onEditNote(membership, note) {
            const closed = note === "" ? window.closedLessonToday(membership) : ""
            if (closed !== "")
                secondLesson.ask(membership, closed)
            else
                window.sheet("note").edit(membership, note)
        }
        function onEditPreparation(membership, plan, date) { window.sheet("note").editPlan(membership, plan, date) }
        function onLessonFromPreparation(membership, plan, date) {
            if (plan !== "")
                window.sheet("planFinish").startForLesson(membership, plan)
            else
                window.sheet("note").editLesson(membership, date, "")   // nothing written: the marks are there
        }
        function onEditLessonOn(membership, day, entry) { window.sheet("note").editLesson(membership, day, entry) }
        function onNewNoteFrom(membership, note) { window.sheet("note").copy(membership, note) }
        // A student coupled with the practice book plans in tasks (the same editor)
        function onEditPlan(membership, plan) {
            if (Data.isCoupled(Data.get("membership", membership).student_id || ""))
                window.sheet("tasks").editPlan(membership, plan)
            else
                window.sheet("note").editPlan(membership, plan)
        }
        function onEditTasks(membership, date) { window.sheet("tasks").edit(membership, date) }
        function onShowBooklet(student) { window.sheet("booklet").show(student) }
        function onFinishPlan(membership, plan) { window.sheet("planFinish").start(membership, plan) }
        function onPlanFromNote(membership, note) { window.sheet("planFinish").startFromNote(membership, note) }
        function onPlanFromTasks(membership, date) { window.sheet("planFinish").startFromTasks(membership, date) }
        function onEditPiece(membership, piece) { window.sheet("piece").edit(membership, piece) }
        function onEditActivity(student, activity, continuous) { window.sheet("activity").edit(student, activity, continuous) }
        function onEditReminder(reminder, student, lesson) { window.sheet("reminder").edit(reminder, student, lesson) }
        function onShowPage(index) { window.currentPage = index }
        // A page made just now missed the request: it is told directly
        function onShowStudent(id, membership) {
            const p = window.makePage(1)
            window.currentPage = 1
            if (p.fresh && p.item)
                p.item.show(id, membership, "")
        }
        function onShowPiece(id, membership, piece) {
            const p = window.makePage(1)
            window.currentPage = 1
            if (p.fresh && p.item)
                p.item.show(id, membership, piece)
        }
        function onShowEvent(id) {
            const p = window.makePage(2)
            window.currentPage = 2
            if (p.fresh && p.item)
                p.item.open(id)
        }
        function onShowSync() {
            const p = window.makePage(4)
            window.currentPage = 4
            if (p.fresh && p.item)
                p.item.openSettings("sync")
        }
        function onShowMore(name) {
            const p = window.makePage(4)
            window.currentPage = 4
            if (p.fresh && p.item)
                p.item.showSubPage(name)
        }
        function onPairDevice() { window.sheet("pairing").start() }
        function onDecideJoin(id, name) { joinDialog.ask(id, name) }
        function onToast(message) {
            toast.text = message
            toast.undo = Nav.toastAction
            Nav.toastAction = null
            toast.show = true
            toastTimer.restart()
        }
    }

    // A newer Qupil on another device sent what this one cannot show: said once for each
    // new amount (the sync card and page keep saying it until the update)
    Settings {
        id: hintStore
        category: "hints"
        property int heldBackShown: 0
    }
    Connections {
        target: App
        function onInfoChanged() {
            if (App.testMode || App.phase !== App.Ready)
                return
            const held = App.info.heldBack ?? 0
            if (held > hintStore.heldBackShown)
                Nav.toast(qsTrId("sync.update.held_back", held))
            hintStore.heldBackShown = held   // (lower after an update)
        }
    }

    // Space starts and stops the metronome on its page (desktop)
    Shortcut {
        sequence: "Space"
        enabled: window.currentPage === 3 && App.phase === App.Ready
        onActivated: Metronome.toggle()
    }

    // Keyboard shortcuts of Qupil 1.x (Ctrl = ⌘ on a Mac); both the English and
    // the German letters of the two-key ones
    Shortcut {
        enabled: App.phase === App.Ready
        sequences: ["Ctrl+N, S", "Ctrl+N, P"]
        onActivated: Nav.newStudent()
    }
    Shortcut {
        enabled: App.phase === App.Ready
        sequences: ["Ctrl+N, U", "Ctrl+N, L"]
        onActivated: Nav.editLesson("", (Data.now().getDay() + 6) % 7)
    }
    Shortcut {
        enabled: App.phase === App.Ready
        sequence: "Ctrl+D"
        onActivated: Nav.showMore("dayOverview")
    }
    Shortcut {
        enabled: App.phase === App.Ready
        sequence: "Ctrl+L"
        onActivated: Nav.showMore("library")
    }
    Shortcut {
        enabled: App.phase === App.Ready
        sequence: "Ctrl+M"
        onActivated: window.currentPage = 3
    }
    Shortcut {
        enabled: App.phase === App.Ready
        sequence: "Ctrl+B"
        onActivated: Nav.showMore("birthdays")
    }
    Shortcut {
        enabled: App.phase === App.Ready
        sequence: StandardKey.Preferences
        onActivated: Nav.showMore("settings")
    }
    Shortcut {
        enabled: App.desktop
        sequence: "Ctrl+Q"
        onActivated: Qt.quit()
    }

    // ---------------------------------------------------------------- test mode (sample data)
    // Unmistakable: an amber frame around everything and a label at the bottom left with
    // the way back. Not at the top: the status bar of iOS lies over Qupil there.
    readonly property color testColour: "#F2A531"
    Rectangle {
        anchors.fill: parent
        visible: App.testMode
        color: "transparent"
        border.width: 3
        border.color: window.testColour
        z: 1000
    }
    Rectangle {
        id: testLabel
        objectName: "testLabel"   // the UI test does not tap what lies under it
        visible: App.testMode && App.phase === App.Ready
        z: 1000
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: 14
        anchors.bottomMargin: 14
        implicitWidth: testRow.implicitWidth + 12
        implicitHeight: 40
        radius: 20
        color: window.testColour
        RowLayout {
            id: testRow
            anchors.verticalCenter: parent.verticalCenter
            x: 14
            spacing: 6
            Text {
                text: qsTrId("testmode.badge")
                color: "#1D1A22"
                font.family: Theme.fontFamily
                font.pixelSize: 14
                font.weight: Font.ExtraBold
            }
            AbstractButton {
                id: testEnd
                implicitWidth: endText.implicitWidth + 20
                implicitHeight: 30
                focusPolicy: Qt.TabFocus
                enabled: !App.busy
                Accessible.role: Accessible.Button
                Accessible.name: endText.text
                onClicked: {
                    Nav.toast(qsTrId("testmode.off"))
                    App.setTestMode(false)
                }
                background: Rectangle {
                    radius: 15
                    color: testEnd.down ? "#33000000" : "#1F000000"
                }
                contentItem: Text {
                    id: endText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: qsTrId("testmode.end")
                    color: "#1D1A22"
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                    font.weight: Font.Bold
                }
            }
            AbstractButton {
                id: testReset
                implicitWidth: resetText.implicitWidth + 20
                implicitHeight: 30
                focusPolicy: Qt.TabFocus
                enabled: !App.busy
                Accessible.role: Accessible.Button
                Accessible.name: resetText.text
                onClicked: resetTestDataDialog.open()
                background: Rectangle {
                    radius: 15
                    color: testReset.down ? "#33000000" : "#1F000000"
                }
                contentItem: Text {
                    id: resetText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: qsTrId("testmode.reset")
                    color: "#1D1A22"
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                    font.weight: Font.Bold
                }
            }
        }
    }

    AppDialog {
        id: resetTestDataDialog
        objectName: "resetTestDataDialog"
        title: qsTrId("testmode.reset")
        text: qsTrId("testmode.reset.confirm")
        iconName: "trash"
        destructive: true
        rejectText: qsTrId("common.cancel")
        acceptText: qsTrId("testmode.reset")
        onAccepted: App.resetTestData()
    }

    // ---------------------------------------------------------------- running metronome, everywhere else
    Rectangle {
        id: miniPlayer
        visible: Metronome.running && window.currentPage !== 3 && App.phase === App.Ready
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 20
        anchors.bottomMargin: 20
        implicitWidth: playerRow.implicitWidth + 26
        implicitHeight: 56
        radius: 28
        color: Theme.player
        z: 10
        RowLayout {
            id: playerRow
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 18
            spacing: 12
            Rectangle {
                implicitWidth: 12
                implicitHeight: 12
                radius: 6
                color: Metronome.beat === 0 ? Theme.lime : Theme.playerMuted
            }
            ColumnLayout {
                spacing: 0
                Text {
                    text: Metronome.bpm + " " + qsTrId("metronome.unit.bpm")
                    color: Theme.textOnPlayer
                    font.family: Theme.fontFamily
                    font.pixelSize: 15
                    font.weight: Font.ExtraBold
                }
                Text {
                    text: qsTrId("metronome.accent_every") + " " + Metronome.beatsPerBar
                    color: Theme.playerMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 12
                }
            }
            IconButton {
                size: 42
                fill: Theme.lime
                tint: Theme.textOnLime
                iconName: "stop"
                text: qsTrId("metronome.stop")
                onClicked: Metronome.stop()
            }
        }
        TapHandler { onTapped: window.currentPage = 3 }
    }
    Binding {
        target: Nav
        property: "testInset"
        value: testLabel.visible ? testLabel.height + 8 : 0
    }
    Binding {
        target: Nav
        property: "playerInset"
        value: miniPlayer.visible ? miniPlayer.height + miniPlayer.anchors.bottomMargin - 8 : 0
    }

    // ---------------------------------------------------------------- short messages
    // Above the editors (they are popups): a message from a sheet, e.g. "Coupling link
    // copied", stayed hidden under it
    Rectangle {
        id: toast
        objectName: "toast"
        parent: Overlay.overlay
        property alias text: toastText.text
        property bool show: false
        //! With a function: an "Undo" button that runs it
        property var undo: null
        Accessible.role: Accessible.AlertMessage
        Accessible.name: toast.show ? toast.text : ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        // Over the big button of a sheet on a phone it swallowed the next tap on Save, and behind the
        // keyboard nobody saw it
        anchors.bottomMargin: 24 + (Nav.openSheets > 0 && window.width < 720 ? 76 : 0) + Nav.keyboardInset
        width: Math.min(toastText.implicitWidth + 40 + (undoButton.visible ? undoButton.implicitWidth + 12 : 0), parent.width - 40)
        height: Math.max(toastText.implicitHeight + 24, undoButton.visible ? 48 : 0)
        radius: 14
        color: Theme.inverse
        opacity: show ? 1 : 0
        visible: opacity > 0
        z: 20
        Behavior on opacity { NumberAnimation { duration: 180 } }
        Text {
            id: toastText
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 20
            width: Math.min(implicitWidth, toast.width - 40 - (undoButton.visible ? undoButton.implicitWidth + 12 : 0))
            horizontalAlignment: undoButton.visible ? Text.AlignLeft : Text.AlignHCenter
            wrapMode: Text.WordWrap
            color: Theme.textOnInverse
            font.family: Theme.fontFamily
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        AbstractButton {
            id: undoButton
            visible: !!toast.undo
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: 8
            implicitHeight: 40
            implicitWidth: undoText.implicitWidth + 24
            text: qsTrId("common.undo")
            Accessible.name: text
            onClicked: {
                const undo = toast.undo
                toast.undo = null
                toast.show = false
                if (undo)
                    undo()
            }
            contentItem: Text {
                id: undoText
                text: undoButton.text
                // On the dark toast the highlight colour, on the light one (dark mode) the accent
                color: Theme.dark ? "#6E3C5A" : Theme.lime
                font.family: Theme.fontFamily
                font.pixelSize: 14
                font.weight: Font.Bold
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Item {}
        }
        Timer {
            id: toastTimer
            // time to read longer messages; with "Undo" a little longer
            interval: Math.max(toast.undo ? 5000 : 2800, toast.text.length * 60)
            onTriggered: { toast.show = false; toast.undo = null }
        }
    }

    // A deleted student or event is there again because another device still had something of it: one
    // after the other, to be read and not only passing by (S1, OP-103)
    AppDialog {
        id: studentBack
        objectName: "studentBack"
        property var waiting: []   // { name, event }
        function tell(names, event) {
            waiting = waiting.concat(names.map(name => ({ name: name, event: event })))
            showNext()
        }
        function showNext() {
            if (visible || waiting.length === 0)
                return
            const next = waiting[0]
            waiting = waiting.slice(1)
            title = qsTrId("sync.student_back.title").arg(next.name)
            text = next.event ? qsTrId("sync.event_back") : qsTrId("sync.student_back").arg(next.name)
            open()
        }
        iconName: "archive"
        onClosed: Qt.callLater(showNext)
    }
    Connections {
        target: App
        function onPhaseChanged() { App.tellStudentsBack() }   // (does nothing before the data are open)
        Component.onCompleted: Qt.callLater(App.tellStudentsBack)   // open already
        function onStudentsCameBack(names) { studentBack.tell(names, false) }
        function onEventsCameBack(titles) { studentBack.tell(titles, true) }
    }

    Connections {
        target: Sync
        function onMessage(text) { Nav.toast(text) }
    }
    Connections {
        target: Docs
        function onFailed(message) { Nav.toast(message) }
        function onExported(message) { Nav.toast(message) }
        function onSaveRequested(file, name) {
            pdfSaveDialog.file = file
            pdfSaveDialog.selectedFile = pdfSaveDialog.currentFolder + "/" + name
            pdfSaveDialog.pick()
        }
    }
    // Android: where a PDF goes (the system's save dialog)
    AppFileDialog {
        id: pdfSaveDialog
        property url file
        title: qsTrId("doc.save_title")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "pdf"
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onChosen: (chosenFile) => Docs.saveCopy(file, chosenFile, App.displayPath(chosenFile))
        onRejected: Docs.discard(file)
        onDropped: Docs.discard(file)
    }

    // Reminders "when Qupil starts" and at the start of a lesson (Qupil 1.x pop-ups);
    // reminders for a student or a lesson can be ticked as done
    AppDialog {
        id: reminderDialog
        // Changed only while open: layouts must not lose items while hidden
        property var group: null
        property var done: ({})
        iconName: "bell"
        title: group ? group.title : ""
        text: group ? group.subtitle : ""
        function showNext() {
            if (ReminderAlert.pending.length > 0 && !visible) {
                done = {}
                open()
                group = ReminderAlert.pending[0]
                window.alert(0)
            }
        }
        // OK, Escape: seen; ticked student reminders are deleted
        onClosed: {
            const ids = Object.keys(done).filter(id => done[id])
            const dataRun = group ? group.dataRun : -1   // ticks count only for the data shown
            Qt.callLater(() => {
                ReminderAlert.acknowledge(dataRun, ids)
                showNext()
            })
        }
        Repeater {
            model: reminderDialog.group ? reminderDialog.group.items : []
            delegate: Rectangle {
                id: reminderItem
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: itemColumn.implicitHeight + 24
                radius: 14
                color: Theme.surfaceAlt
                ColumnLayout {
                    id: itemColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 6
                    Text {
                        visible: reminderItem.modelData.mode >= 2
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: reminderItem.modelData.mode === 4 ? qsTrId("booklet.from").arg(reminderItem.modelData.studentName || "")
                              : reminderItem.modelData.mode === 3 ? qsTrId("reminder.for_lesson")
                              : qsTrId("reminder.for_student").arg(reminderItem.modelData.studentName || "")
                        color: Theme.accentText
                        font.family: Theme.fontFamily
                        font.pixelSize: 13
                        font.weight: Font.Bold
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: reminderItem.modelData.text
                        color: Theme.text
                        font.family: Theme.fontFamily
                        // The practice book's answers: several lines, not bold
                        font.pixelSize: reminderItem.modelData.mode === 4 ? 15 : 16
                        font.weight: reminderItem.modelData.mode === 4 ? Font.Normal : Font.Bold
                    }
                    CheckBox {
                        visible: reminderItem.modelData.mode === 2 || reminderItem.modelData.mode === 3
                        Layout.leftMargin: -6
                        text: qsTrId("reminder.done_remove")
                        font.family: Theme.fontFamily
                        font.pixelSize: 14
                        onToggled: reminderDialog.done[reminderItem.modelData.id] = checked
                    }
                }
            }
        }
    }
    Connections {
        target: ReminderAlert
        function onPendingChanged() { reminderDialog.showNext() }
        function onMessage(text) { Nav.toast(text) }
    }

    // Desktop: message (the sound already plays) shortly before a lesson ends.
    // iOS and Android show a system notification instead.
    Connections {
        target: LessonEnd
        function onAlert(title, text) {
            Nav.toast(text ? title + " · " + text : title)
            window.alert(0)   // taskbar / dock, if Qupil is not in front
        }
        function onMessage(text) { Nav.toast(text) }
    }

    Connections {
        target: Wifi
        function onMessage(text) { Nav.toast(text) }
        function onJoinChoiceNeeded(id, name) { joinDialog.ask(id, name) }
    }

    Connections {
        target: App
        function onTakeOverFailed(message) {
            failedDialog.text = message
            failedDialog.open()
        }
        // The open data closes (test mode on or off, also when a phone sends Qupil to the
        // background; restore, take-over): every editing window closes now, without saving, so
        // nothing of the old data reaches the new one; the pages show the list again (B1)
        // (Every sheet and dialog closes itself: Sheet.qml, AppDialog.qml; file pickers:
        // AppFileDialog.qml; picks of the system: AppController::pickFile)
        function onDataClosing() {
            // Its reminders are gone (ReminderAlert.forgetPending); nothing ticked is deleted
            reminderDialog.done = {}
            // An "Undo" of the old data goes with it
            toast.undo = null
            Nav.toastAction = null
            Nav.testDataReset()
            // The pages of the data (today, students, events) are made new, with their own
            // sheets and open student or lesson pages: nothing of the old data stays on screen.
            // Metronome and More stay (a restore or take-over shows its progress there). Made
            // new right after the switch, when the new data is open
            Qt.callLater(window.renewDataPages)
        }
        // Test mode on or off: "More" goes back to its first level, its pages showed the other
        // data (a restore or take-over keeps its page: it shows the progress there)
        function onTestModeChanged() {
            if (App.testModeError === "")   // a failed switch keeps its message on its page
                Qt.callLater(window.moreHome)
        }
        function onTestDataReset() {
            window.closeEditors()
            Nav.testDataReset()
            window.currentPage = 0
        }
        function onSetupRemoval(removed) {
            Nav.toast(qsTrId(removed ? "app.old_setup.removed" : "app.old_setup.failed"))
        }
        function onLastTakeOverChanged() {
            if (App.phase === App.Ready && App.lastTakeOver.kind !== undefined)
                summaryDialog.open()
        }
    }
}
