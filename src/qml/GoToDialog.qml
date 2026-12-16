/*
 * This file is part of Orchestrion.
 *
 * Copyright (C) 2026 Matthieu Hodgkinson
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */
import QtQuick
import QtQuick.Layouts
import Muse.Ui
import Muse.UiComponents
import Orchestrion.OrchestrionShell 1.0

// View > Go to… (Ctrl+G): a bar, a beat, a pass of a repeat, a time in the
// recording, a line of the references or copied note information, typed
// (Return goes); or a landmark of the score, picked from the list, which
// what is typed narrows.
StyledDialogView {
    id: root

    title: qsTrc("orchestrion/goto", "Go to")
    contentWidth: 420
    contentHeight: 360
    margins: 16
    modal: false

    GoToModel {
        id: goTo
    }

    // The landmarks whose label has what is typed; all if it is a place.
    readonly property var shown: {
        const typed = field.currentText.trim().toLowerCase()
        if (typed === "" || /^[\d\s:/.,]+s?$/.test(typed))
            return goTo.landmarks
        return goTo.landmarks.filter(function(landmark) {
            return landmark.label.toLowerCase().indexOf(typed) >= 0
        })
    }

    function goToLandmark(landmark) {
        goTo.goToLandmark(landmark.tick)
        root.hide()
    }

    function goTyped() {
        if (list.currentIndex >= 0 && list.currentIndex < root.shown.length) {
            root.goToLandmark(root.shown[list.currentIndex])
            return
        }
        if (goTo.go(field.currentText))
            root.hide()
    }

    onOpened: field.ensureActiveFocus()

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        TextInputField {
            id: field

            Layout.fillWidth: true
            hint: qsTrc("orchestrion/goto", "45, 45 3.5, 45/2 (a pass), 1:57 (the recording)…")
            onTextChanged: function(newTextValue) {
                currentText = newTextValue
                list.currentIndex = -1
                goTo.clearError()
            }
            onAccepted: root.goTyped()
            onEscaped: root.hide()

            Keys.onDownPressed: list.currentIndex = Math.min(list.currentIndex + 1, root.shown.length - 1)
            Keys.onUpPressed: list.currentIndex = Math.max(list.currentIndex - 1, -1)
        }

        StyledTextLabel {
            Layout.fillWidth: true
            visible: goTo.error !== ""
            text: goTo.error
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            font: ui.theme.bodyBoldFont
        }

        StyledTextLabel {
            Layout.fillWidth: true
            text: root.shown.length > 0 ? qsTrc("orchestrion/goto", "Landmarks")
                                        : qsTrc("orchestrion/goto", "No landmark")
            horizontalAlignment: Text.AlignLeft
            opacity: 0.7
        }

        StyledListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.shown
            currentIndex: -1

            delegate: ListItemBlank {
                required property var modelData
                required property int index

                width: list.width
                height: 30
                isSelected: index === list.currentIndex

                StyledTextLabel {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    text: modelData.label
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                onClicked: root.goToLandmark(modelData)
            }
        }
    }
}
