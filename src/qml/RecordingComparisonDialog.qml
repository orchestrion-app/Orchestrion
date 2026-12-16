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

// Development > Compare with the recording…: while the box is checked, play
// plays the recording the performance was transcribed from, the score
// following it, and what is heard is chosen here (or with A). Closing the
// window switches it off.
StyledDialogView {
    id: root

    title: qsTrc("orchestrion/comparison", "Compare with the recording")
    contentWidth: 420
    contentHeight: layout.implicitHeight + 2 * root.margins
    margins: 16
    modal: false

    // Not `model`: a Repeater's delegates have one of their own.
    RecordingComparisonModel {
        id: comparison
    }

    ColumnLayout {
        id: layout

        anchors.fill: parent
        spacing: 12

        CheckBox {
            text: comparison.performer !== ""
                  ? qsTrc("orchestrion/comparison", "Compare with %1's recording").arg(comparison.performer)
                  : qsTrc("orchestrion/comparison", "Compare with the recording")
            enabled: comparison.available || comparison.switchedOn
            checked: comparison.switchedOn
            onClicked: comparison.switchedOn = !checked
        }

        // What is heard
        Column {
            Layout.fillWidth: true
            spacing: 6
            enabled: comparison.switchedOn
            opacity: enabled ? 1.0 : 0.5

            Repeater {
                model: [qsTrc("orchestrion/comparison", "The recording"),
                        qsTrc("orchestrion/comparison", "Orchestrion"),
                        qsTrc("orchestrion/comparison", "Both")]

                RoundedRadioButton {
                    required property int index
                    required property string modelData

                    width: layout.width
                    text: modelData
                    checked: comparison.hearing === index
                    onToggled: comparison.hearing = index
                }
            }

            // Under "Both", indented as its own
            CheckBox {
                x: 28
                text: qsTrc("orchestrion/comparison", "Split between the ears: the recording on the left, Orchestrion on the right")
                enabled: comparison.hearing === 2
                opacity: enabled ? 1.0 : 0.5
                checked: comparison.splitEars
                onClicked: comparison.splitEars = !checked
            }

            StyledTextLabel {
                width: layout.width
                text: qsTrc("orchestrion/comparison", "A switches from one to the next.")
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap
                font: ui.theme.bodyFont
                opacity: 0.7
            }
        }

        StyledTextLabel {
            Layout.fillWidth: true
            text: comparison.status
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            font: ui.theme.bodyBoldFont
        }
    }
}
