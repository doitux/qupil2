// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The file dialog of Qupil: chosen(file) only for the data that was open when pick() opened it.
// When the open data closes (test mode on or off, restore, take-over) it closes, and a file
// that still arrives afterwards opens nothing (review round 12).
//
//   AppFileDialog { id: picker; title: "…"; onChosen: (file) => use(file) }
//   picker.pick()   // not open(): it notes which data the file is for

import QtQuick
import QtQuick.Dialogs
import Qupil

FileDialog {
    id: dialog

    signal chosen(url file)
    //! The data a file was asked for: pick() notes it, a file for other data opens nothing
    property int askedFor: -1

    //! Opens the dialog (instead of open()): the file then belongs to the data open now
    function pick() {
        noteAsked()
        open()
    }
    //! The first half of pick(), on its own so a test can run it without the system's dialog
    function noteAsked() {
        askedFor = App.dataGeneration
    }
    //! A file for other data came: nothing is done with it (a temporary file can go)
    signal dropped()
    onAccepted: askedFor === App.dataGeneration ? chosen(selectedFile) : dropped()

    Connections {
        target: App
        function onDataClosing() {
            if (dialog.visible)
                dialog.close()
        }
    }
}
