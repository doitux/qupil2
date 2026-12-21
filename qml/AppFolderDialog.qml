// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The folder dialog of Qupil, like AppFileDialog: chosen(folder) only for the data that was
// open when it opened (review round 12).

import QtQuick
import QtQuick.Dialogs
import Qupil

FolderDialog {
    id: dialog

    signal chosen(url folder)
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
    onAccepted: askedFor === App.dataGeneration ? chosen(selectedFolder) : dropped()

    Connections {
        target: App
        function onDataClosing() {
            if (dialog.visible)
                dialog.close()
        }
    }
}
