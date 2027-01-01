// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// New or changed lesson: type, time (fixed or irregular), location, name
// (automatic like in Qupil 1.x or own) and the students in it.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Sheet {
    id: editor

    property string lessonId
    property var draft: ({})
    //! The record as it was when the form was opened: only what was changed since is saved (OP-108)
    property var loaded: ({})
    property var members: []
    //! The students the lesson had when the editor opened (a student new here can be kept together)
    property var membersBefore: []
    //! Keep the new student's other individual lesson together with this one (default: yes)
    property bool keepTogether: true
    property string error
    //! "Own name" chosen, but the field is empty: saving is not possible
    readonly property bool nameMissing: draft.auto_name === 0 && (draft.name || "").trim() === ""
    //! A weekly lesson ends after it starts (at least a minute)
    readonly property bool timesWrong: !draft.irregular && minutes(draft.end_time || "14:45") <= minutes(draft.start_time || "14:00")
    //! Marked once the field is left empty or saving was tried (not while typing)
    property bool nameChecked: false

    readonly property var locations: { if (Data.revision < 0) return undefined; return Data.listSetting("locations") }
    readonly property var allStudents: { if (Data.revision < 0) return undefined; return Data.students("") }
    //! A student new in this weekly individual lesson who has one on another day already
    readonly property var togetherWith: {
        if (Data.revision < 0 || (draft.kind || 1) !== 1 || !!draft.irregular || members.length !== 1
            || membersBefore.indexOf(members[0]) >= 0)
            return null
        const other = Data.togetherCandidates(members[0], lessonId)
        return other.length > 0 ? other[0] : null
    }
    readonly property string togetherName: {
        const s = togetherWith ? (allStudents || []).find(x => x.id === members[0]) : null
        return s ? (s.forename || s.name || "") : ""
    }
    readonly property string generatedName: Data.autoLessonName(draft.kind || 1, !!draft.irregular, draft.start_time || "",
                                                                 draft.end_time || "", draft.location || "", members)

    //! Test mode (phase 3): the card of an individual lesson and its "Aufgaben verwenden" (D-36)
    property string cardMembership
    property bool tasksOn: true
    property bool tasksOnBefore: true
    //! A student reading along in the app keeps tasks (I-28): the switch shows on and is locked;
    //! the stored choice stays for the time after the coupling
    readonly property bool cardCoupled: cardMembership !== "" && !!Data.practiceCardInfo(cardMembership).coupled
    function edit(id, weekday) {
        lessonId = id
        error = ""
        nameChecked = false
        if (id) {
            const l = Data.lesson(id)
            // An own name left empty (e.g. from Qupil 1.x) would block saving: use the automatic name
            const ownName = l.auto_name === 0 && (l.name || "").trim() !== ""
            draft = Object.assign({ kind: l.kind, auto_name: ownName ? 0 : 1, name: l.name, location: l.location }, appointment(l))
            loaded = fields()   // with the times it proposes: they are no change by its user
            members = (l.students || []).map(s => s.id)
            membersBefore = members.slice()
            cardMembership = ""
            if (App.testMode && Data.practiceTasksAvailable() && l.kind === 1 && members.length === 1) {
                const m = (Data.student(members[0]).memberships || []).find(x => x.lesson_id === id && x.active)
                cardMembership = m ? m.id : ""
            }
            tasksOn = tasksOnBefore = cardMembership === "" || Data.practiceCardInfo(cardMembership).enabled !== false
        } else {
            loaded = ({})
            draft = { kind: 1, auto_name: 1, name: "", irregular: false, weekday: weekday >= 0 ? weekday : 0,
                      start_time: "14:00", end_time: "14:45", location: locations.length > 0 ? locations[0] : "" }
            members = []
            membersBefore = []
            cardMembership = ""
        }
        keepTogether = true
        open()
    }
    function set(key, value) {
        const d = Object.assign({}, draft)
        d[key] = value
        draft = d
    }
    function toggleMember(id) {
        const list = members.slice()
        const i = list.indexOf(id)
        if (i >= 0)
            list.splice(i, 1)
        else if (draft.kind === 1)
            list.splice(0, list.length, id)   // individual lesson: one student
        else
            list.push(id)
        members = list
    }
    function minutes(t) {
        const [h, m] = (t || "0:0").split(":").map(Number)
        return h * 60 + m
    }

    title: lessonId ? qsTrId("lesson.edit") : qsTrId("schedule.new_lesson")
    // Only an own name that is empty blocks saving. Save stays tappable: it scrolls to the
    // field, marks it and says why (instead of a grey button without a reason)
    canAccept: !nameMissing && !timesWrong
    problem: timesWrong ? timesHint : nameMissing ? nameBlock : null
    onAcceptRefused: {
        if (timesWrong) {
            endField.focusField()
            timesShake.restart()
            return
        }
        nameChecked = true
        nameField.forceActiveFocus()
        shake.restart()
    }
    //! Day and time of a stored lesson, with the times proposed for one that has none
    function appointment(l) {
        return { irregular: l.irregular === 1, weekday: l.weekday, start_time: l.start_time || "14:00", end_time: l.end_time || "14:45" }
    }
    function fields() {
        return { kind: draft.kind, auto_name: draft.auto_name, name: (draft.name || "").trim(), irregular: draft.irregular,
                 weekday: draft.weekday, start_time: draft.start_time, end_time: draft.end_time, location: draft.location || "" }
    }
    onAccepted: {
        const sent = fields()
        if (togetherWith && keepTogether)
            sent.keep_together_with = togetherWith.id
        const result = Data.saveLesson(lessonId, sent, members, loaded, membersBefore)
        if (result !== "") {
            // Moved on another device meanwhile: that day and time are shown, the rest stays as typed
            if (result === qsTrId("lesson.time_changed")) {
                const when = appointment(Data.lesson(lessonId))
                draft = Object.assign({}, draft, when)
                loaded = Object.assign({}, loaded, when)
            }
            notSaved(result)
            return   // the lesson was not saved: neither is its card's setting (review round 2)
        }
        if (cardMembership !== "" && !cardCoupled && tasksOn !== tasksOnBefore)
            Data.setPracticeTasksEnabled(cardMembership, tasksOn)
    }

    Segmented {
        options: [1, 2, 3]
        value: editor.draft.kind || 1
        labelFor: (v) => Labels.lessonKind(v)
        onActivated: (v) => {
            editor.set("kind", v)
            if (v === 1 && editor.members.length > 1)
                editor.members = editor.members.slice(0, 1)
        }
    }

    SwitchRow {
        text: qsTrId("lesson.time.irregular")
        checked: !!editor.draft.irregular
        onToggled: editor.set("irregular", checked)
    }

    GridLayout {
        visible: !editor.draft.irregular
        Layout.fillWidth: true
        columns: editor.compact ? 2 : 3
        columnSpacing: 14
        rowSpacing: 16
        ChoiceField {
            Layout.columnSpan: editor.compact ? 2 : 1
            label: qsTrId("common.weekday")
            allowEmpty: false
            options: [0, 1, 2, 3, 4, 5, 6].map(d => Labels.weekday(d))
            value: Labels.weekday(editor.draft.weekday || 0)
            onPicked: (value) => editor.set("weekday", options.indexOf(value))
        }
        TimeField {
            label: qsTrId("common.start")
            nextField: endField
            time: editor.draft.start_time || "14:00"
            onPicked: (value) => {
                const length = editor.minutes(editor.draft.end_time) - editor.minutes(editor.draft.start_time)
                editor.set("start_time", value)
                // keep the duration when the start moves
                const end = Math.min(23 * 60 + 59, editor.minutes(value) + Math.max(length, 15))
                editor.set("end_time", String(Math.floor(end / 60)).padStart(2, "0") + ":" + String(end % 60).padStart(2, "0"))
            }
        }
        TimeField {
            id: endField
            label: qsTrId("common.end")
            time: editor.draft.end_time || "14:45"
            onPicked: (value) => editor.set("end_time", value)
        }
    }
    // Length, or why it cannot be saved (end not after the start)
    RowLayout {
        id: timesHint
        visible: !editor.draft.irregular
        Layout.fillWidth: true
        spacing: 6
        transform: Translate { id: timesShift }
        Icon {
            visible: editor.timesWrong
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            name: "warning"
            color: Theme.danger
            strokeWidth: 2
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: editor.timesWrong ? qsTrId("lesson.time.end_before_start")
                                    : qsTrId("lesson.duration").arg(editor.minutes(editor.draft.end_time) - editor.minutes(editor.draft.start_time))
            color: editor.timesWrong ? Theme.danger : Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: editor.timesWrong ? 14 : 13
            font.weight: editor.timesWrong ? Font.DemiBold : Font.Normal
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        SequentialAnimation {
            id: timesShake
            PauseAnimation { duration: 180 }
            NumberAnimation { target: timesShift; property: "x"; to: -8; duration: 50 }
            NumberAnimation { target: timesShift; property: "x"; to: 8; duration: 70 }
            NumberAnimation { target: timesShift; property: "x"; to: -5; duration: 60 }
            NumberAnimation { target: timesShift; property: "x"; to: 0; duration: 50 }
        }
    }

    ChoiceField {
        label: qsTrId("lesson.label.location")
        options: editor.locations
        editable: true
        value: editor.draft.location || ""
        onPicked: (value) => editor.set("location", value)
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6
        FieldLabel { label: qsTrId("lesson.name.heading") }
        Segmented {
            options: [1, 0]
            value: editor.draft.auto_name === 0 ? 0 : 1
            labelFor: (v) => v === 1 ? qsTrId("lesson.name.auto_short") : qsTrId("lesson.name.manual_short")
            onActivated: (v) => {
                editor.set("auto_name", v)
                if (v === 0 && !editor.draft.name)
                    editor.set("name", editor.generatedName)
            }
        }
        Text {
            visible: editor.draft.auto_name !== 0
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: editor.generatedName
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: 16
            font.weight: Font.Bold
        }
        ColumnLayout {
            id: nameBlock
            readonly property bool marked: editor.nameMissing && (editor.nameChecked || !nameField.editing)
            visible: editor.draft.auto_name === 0
            Layout.fillWidth: true
            spacing: 6
            transform: Translate { id: shakeShift }
            InputField {
                id: nameField
                text: editor.draft.name || ""
                invalid: nameBlock.marked
                onEdited: (value) => editor.set("name", value)
                onEditingChanged: if (!editing && editor.nameMissing) editor.nameChecked = true
            }
            RowLayout {
                visible: nameBlock.marked
                Layout.fillWidth: true
                spacing: 6
                Icon {
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                    name: "warning"
                    color: Theme.danger
                    strokeWidth: 2
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTrId("lesson.name.required")
                    color: Theme.danger
                    font.family: Theme.fontFamily
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
            }
            // A short shake when Save was tapped without a name
            SequentialAnimation {
                id: shake
                PauseAnimation { duration: 180 }   // after scrolling there
                NumberAnimation { target: shakeShift; property: "x"; to: -8; duration: 50 }
                NumberAnimation { target: shakeShift; property: "x"; to: 8; duration: 70 }
                NumberAnimation { target: shakeShift; property: "x"; to: -5; duration: 60 }
                NumberAnimation { target: shakeShift; property: "x"; to: 0; duration: 50 }
            }
        }
    }

    StudentPicker {
        label: qsTrId("lesson.label.students")
        students: editor.allStudents
        selected: editor.members
        single: (editor.draft.kind || 1) === 1
        onToggled: (id) => editor.toggleMember(id)
    }

    // "Aufgaben verwenden" of this lesson's card (test mode, decision 17.12.2026, Bild 8):
    // off, the lesson keeps plain notes; a student reading along in the app keeps tasks
    SwitchRow {
        visible: editor.cardMembership !== ""
        text: qsTrId("practice.use_tasks")
        hint: editor.cardCoupled ? qsTrId("practice.use_tasks.coupled") : qsTrId("practice.use_tasks.hint")
        enabled: !editor.cardCoupled
        checked: editor.cardCoupled || editor.tasksOn
        onToggled: editor.tasksOn = checked
    }

    // The student has individual lessons on another day: same notes, plans and pieces?
    SwitchRow {
        visible: !!editor.togetherWith
        text: editor.togetherWith ? qsTrId("together.with").arg(editor.togetherWith.dayName) : ""
        hint: editor.togetherWith ? qsTrId("together.with_hint").arg(editor.togetherName).arg(editor.togetherWith.dayName)
                                                               .arg(editor.togetherWith.start_time) : ""
        checked: editor.keepTogether
        onToggled: editor.keepTogether = checked
    }

    ActionButton {
        visible: editor.lessonId !== ""
        kind: "quiet"
        iconName: "trash"
        text: qsTrId("lesson.delete")
        onClicked: confirmDelete.open()
    }

    AppDialog {
        id: confirmDelete
        iconName: "trash"
        destructive: true
        title: qsTrId("lesson.delete")
        text: qsTrId("lesson.delete.confirm")
        rejectText: qsTrId("common.cancel")
        acceptText: qsTrId("common.delete")
        onAccepted: {
            Data.deleteLesson(editor.lessonId)
            editor.close()
        }
    }
}
