// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The file dialog of Qupil: chosen(file) only for the data that was open when it opened.
// When the open data closes (test mode on or off, restore, take-over) it closes, and a file
// that still arrives afterwards opens nothing (review round 12).
//
//   AppFileDialog { id: picker; title: "…"; onChosen: (file) => use(file) }

import QtQuick
import QtQuick.Dialogs
import Qupil

FileDialog {
    id: dialog

    signal chosen(url file)
    property bool stale: false

    onVisibleChanged: if (visible) stale = false
    onAccepted: if (!stale) chosen(selectedFile)

    Connections {
        target: App
        function onDataClosing() {
            dialog.stale = true
            if (dialog.visible)
                dialog.close()
        }
    }
}
