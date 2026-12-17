// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// "Try the new idea": the window of a lesson, and (prepare) of its preparation – the same
// list at two moments.
//   After the lesson: go through the running tasks (tick what is done, add points), write
//   down new tasks, put a task on pause, and a note of one's own. Saving writes the entry
//   of the lesson into the history (IdeaModel.saveLesson).
//   Before it: mark what is due, add what I plan (only for me).
// The window works on a copy; nothing changes before "Save".

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Sheet {
    id: sheet
    property var demo
    property string studentId
    property bool prepare: false
    readonly property var s: list.s
    readonly property bool tasksShown: list.tasksShown
    property string note
    //! Preparing a student without tasks: a free note instead of points (it is what the
    //! lesson's note starts from). Also when such a note is there and tasks are shown again
    property bool noteOnly: false
    //! The lesson's note starts from what was prepared
    property bool fromPrepared: false
    readonly property alias tasksModel: list.tasksModel
    readonly property alias pointsModel: list.pointsModel
    //! Asked to open while on its way out (saved a moment ago): 0 lesson, 1 preparation
    property int queued: -1
    onClosed: if (queued >= 0) reopen.restart()
    Timer {
        id: reopen
        interval: 120
        onTriggered: {
            const again = sheet.queued === 1
            sheet.queued = -1
            sheet.start(again)
        }
    }

    function start(asPrepare) {
        if (visible) {
            // On its way out: opening it now would change what it shows and then close with
            // it – it opens as soon as it is gone. Fully there: a tap that reached a button
            // of the page behind it (seen on Android) must not open it a second time
            if (closing || leaving)
                queued = asPrepare ? 1 : 0
            return
        }
        prepare = asPrepare
        list.load(asPrepare)
        note = list.s.prepared && list.s.prepared.note ? list.s.prepared.note : ""
        noteOnly = asPrepare && (!list.tasksShown || note !== "")
        fromPrepared = !asPrepare && note !== ""
        open()
    }
    function draft() {
        const d = list.draft()
        d.note = note
        return d
    }
    title: prepare ? qsTrId("idea.prepare") : qsTrId("idea.lesson.title")
    onAccepted: prepare ? demo.savePrepare(studentId, draft()) : demo.saveLesson(studentId, draft())

    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: sheet.s ? sheet.s.name + " · " + Data.formatDate(sheet.s.today, true) + "\n"
                        + (sheet.prepare ? (sheet.tasksShown ? qsTrId("idea.prepare.hint") : qsTrId("idea.prepare.hint_note"))
                                         : sheet.fromPrepared ? qsTrId("idea.lesson.hint_prepared")
                                         : sheet.tasksShown ? qsTrId("idea.lesson.hint") : qsTrId("idea.lesson.hint_note")) : ""
        color: Theme.textMuted
        font.family: Theme.fontFamily
        font.pixelSize: 14
    }

    IdeaLessonTasks {
        id: list
        demo: sheet.demo
        studentId: sheet.studentId
    }

    // The note: a field of its own for every time the window opens. (Emptying the field of
    // the time before from here ended in a binding loop on iOS, whose keyboard still held
    // the last word.)
    Loader {
        id: noteLoader
        visible: !sheet.prepare || sheet.noteOnly
        Layout.fillWidth: true
        active: sheet.visible
        sourceComponent: InputField {
            width: noteLoader.width
            label: sheet.prepare ? qsTrId("idea.prepare.note") : sheet.tasksShown ? qsTrId("idea.note.label") : qsTrId("common.note")
            multiline: true
            // (set before the window opens: what was prepared)
            text: sheet.note
            onEdited: value => sheet.note = value
        }
    }
}
