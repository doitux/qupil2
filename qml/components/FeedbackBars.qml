// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The student's feedback as small fill bars in one colour (decision 18.12.2026, variant B):
// "geübt" three boxes (empty = not at all … full = much), "klappt" two boxes (empty = not
// yet … full = well). No traffic light. A tap shows the words; screen readers always read
// the words. A level that was not chosen leaves its bars out.

import QtQuick
import QtQuick.Layouts
import Qupil

Item {
    id: bars

    //! 0 nothing chosen, 1 a little, 2 some, 3 much, 4 not at all (Practice::Practised)
    property int practised: 0
    //! 0 nothing chosen, 1 not yet, 2 so-so, 3 well
    property int works: 0
    //! The words instead of the bars (after a tap)
    property bool words: false
    readonly property int practisedFill: practised === 4 ? 0 : practised >= 1 && practised <= 3 ? practised : -1
    readonly property int worksFill: works >= 1 && works <= 3 ? works - 1 : -1
    readonly property string spoken: [practisedFill >= 0 ? qsTrId("practice.fb.practised").arg(Labels.practiced(practised)) : "",
                                      worksFill >= 0 ? qsTrId("practice.fb.works").arg(Labels.works(works)) : ""]
                                     .filter(s => s !== "").join(", ")

    implicitWidth: row.implicitWidth
    implicitHeight: Math.max(row.implicitHeight, 18)
    // The words are always read; the button switches what is shown, as a tap does (review round 2)
    Accessible.role: Accessible.Button
    Accessible.name: spoken
    Accessible.onPressAction: bars.words = !bars.words
    // By keyboard too: Tab, then Space or Enter (review round 10)
    activeFocusOnTab: true
    Keys.onSpacePressed: bars.words = !bars.words
    Keys.onReturnPressed: bars.words = !bars.words
    Keys.onEnterPressed: bars.words = !bars.words

    Rectangle {
        visible: bars.activeFocus
        anchors.fill: parent
        anchors.margins: -3
        radius: Theme.radiusSmall
        color: "transparent"
        border.width: 2
        border.color: Theme.accentText
    }

    Row {
        id: row
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10
        Text {
            visible: bars.words
            text: bars.spoken
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: 13
            Accessible.ignored: true
        }
        Repeater {
            model: bars.words ? [] : [{ label: qsTrId("practice.fb.practised.short"), fill: bars.practisedFill, count: 3, width: 9 },
                                      { label: qsTrId("practice.fb.works.short"), fill: bars.worksFill, count: 2, width: 14 }]
            Row {
                id: group
                required property var modelData
                visible: modelData.fill >= 0
                spacing: 5
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: group.modelData.label
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    Accessible.ignored: true
                }
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    Repeater {
                        model: group.modelData.count
                        Rectangle {
                            required property int index
                            width: group.modelData.width
                            height: 8
                            radius: 2
                            color: index < group.modelData.fill ? Theme.accent
                                                                : Qt.tint(Theme.surface, Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.18))
                        }
                    }
                }
            }
        }
    }
    TapHandler { onTapped: bars.words = !bars.words }
}
