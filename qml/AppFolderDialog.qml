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
    property bool stale: false

    onVisibleChanged: if (visible) stale = false
    onAccepted: if (!stale) chosen(selectedFolder)

    Connections {
        target: App
        function onDataClosing() {
            dialog.stale = true
            if (dialog.visible)
                dialog.close()
        }
    }
}
