// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// New or changed event (recital, concert).

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qupil

Sheet {
    id: editor

    property string eventId
    property var draft: ({})
    //! What the form would have sent when it was opened: only what was changed since is saved (OP-108)
    property var loaded: ({})
    readonly property var locations: { if (Data.revision < 0) return undefined; return Data.listSetting("locations") }

    signal saved(string id)

    function edit(id) {
        eventId = id
        draft = id ? Data.get("event", id)
                   : { title: "", date: Data.today(), time: "16:00", location: "", organizer: "", accompanist: "" }
        loaded = id ? fields() : ({})
        open()
    }
    function set(key, value) {
        const d = Object.assign({}, draft)
        d[key] = value
        draft = d
    }

    title: eventId ? qsTrId("event.edit") : qsTrId("event.add.title")
    canAccept: (draft.title || "").trim() !== ""
    function fields() {
        return {
            title: draft.title.trim(), date: draft.date, time: draft.time, location: draft.location || "",
            organizer: draft.organizer || "", accompanist: draft.accompanist || ""
        }
    }
    onAccepted: {
        if (eventId) {
            if (saveForm(editor, "event", eventId))
                saved(eventId)
            return
        }
        const id = Data.create("event", fields())
        if (id)
            saved(id)
        else
            notSaved()
    }

    InputField {
        label: qsTrId("common.title")
        text: editor.draft.title || ""
        onEdited: (value) => editor.set("title", value)
    }
    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 14
        rowSpacing: 16
        DateField {
            label: qsTrId("common.date")
            date: editor.draft.date || ""
            onPicked: (value) => editor.set("date", value || Data.today())
        }
        TimeField {
            label: qsTrId("common.time")
            time: editor.draft.time || "16:00"
            onPicked: (value) => editor.set("time", value)
        }
    }
    ChoiceField {
        label: qsTrId("common.location")
        options: editor.locations
        editable: true
        value: editor.draft.location || ""
        onPicked: (value) => editor.set("location", value)
    }
    InputField {
        label: qsTrId("event.organizer")
        text: editor.draft.organizer || ""
        onEdited: (value) => editor.set("organizer", value)
    }
    InputField {
        label: qsTrId("event.accompanist")
        text: editor.draft.accompanist || ""
        onEdited: (value) => editor.set("accompanist", value)
    }
}
