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

// File > Transpose…: the whole open score transposed by a named interval,
// after MuseScore's own transpose dialog. The intervals are engraving's
// Interval::allIntervals, in their order (see TransposeModel).
StyledDialogView {
    id: root

    title: qsTrc("orchestrion/transpose", "Transpose")
    contentWidth: 420
    contentHeight: 520
    margins: 16

    TransposeModel {
        id: model
    }

    readonly property var intervals: [
        qsTrc("orchestrion/transpose", "Perfect unison"),
        qsTrc("orchestrion/transpose", "Augmented unison"),
        qsTrc("orchestrion/transpose", "Diminished second"),
        qsTrc("orchestrion/transpose", "Minor second"),
        qsTrc("orchestrion/transpose", "Major second"),
        qsTrc("orchestrion/transpose", "Augmented second"),
        qsTrc("orchestrion/transpose", "Diminished third"),
        qsTrc("orchestrion/transpose", "Minor third"),
        qsTrc("orchestrion/transpose", "Major third"),
        qsTrc("orchestrion/transpose", "Augmented third"),
        qsTrc("orchestrion/transpose", "Diminished fourth"),
        qsTrc("orchestrion/transpose", "Perfect fourth"),
        qsTrc("orchestrion/transpose", "Augmented fourth"),
        qsTrc("orchestrion/transpose", "Diminished fifth"),
        qsTrc("orchestrion/transpose", "Perfect fifth"),
        qsTrc("orchestrion/transpose", "Augmented fifth"),
        qsTrc("orchestrion/transpose", "Diminished sixth"),
        qsTrc("orchestrion/transpose", "Minor sixth"),
        qsTrc("orchestrion/transpose", "Major sixth"),
        qsTrc("orchestrion/transpose", "Augmented sixth"),
        qsTrc("orchestrion/transpose", "Diminished seventh"),
        qsTrc("orchestrion/transpose", "Minor seventh"),
        qsTrc("orchestrion/transpose", "Major seventh"),
        qsTrc("orchestrion/transpose", "Augmented seventh"),
        qsTrc("orchestrion/transpose", "Diminished octave"),
        qsTrc("orchestrion/transpose", "Perfect octave")
    ]

    property int intervalIndex: 0
    property bool up: true
    property bool transposeKeys: true
    property bool transposeChordNames: true
    property bool useDoubleSharpsFlats: false

    function apply() {
        if (model.transpose(root.intervalIndex, root.up, root.transposeKeys,
                            root.transposeChordNames, root.useDoubleSharpsFlats)) {
            root.hide()
        }
    }

    ColumnLayout {
        id: layout

        anchors.fill: parent
        spacing: 10

        StyledTextLabel {
            Layout.fillWidth: true
            text: qsTrc("orchestrion/transpose", "Interval")
            horizontalAlignment: Text.AlignLeft
            font: ui.theme.bodyBoldFont
        }

        StyledListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.intervals
            currentIndex: root.intervalIndex
            onCurrentIndexChanged: root.intervalIndex = currentIndex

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
                    text: modelData
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                onClicked: list.currentIndex = index
            }
        }

        Row {
            Layout.fillWidth: true
            spacing: 6

            FlatRadioButton {
                width: 80
                text: qsTrc("orchestrion/transpose", "Up")
                checked: root.up
                onClicked: root.up = true
            }

            FlatRadioButton {
                width: 80
                text: qsTrc("orchestrion/transpose", "Down")
                checked: !root.up
                onClicked: root.up = false
            }
        }

        CheckBox {
            Layout.fillWidth: true
            text: qsTrc("orchestrion/transpose", "Transpose key signatures")
            checked: root.transposeKeys
            onClicked: root.transposeKeys = !root.transposeKeys
        }

        CheckBox {
            Layout.fillWidth: true
            text: qsTrc("orchestrion/transpose", "Transpose chord symbols")
            checked: root.transposeChordNames
            onClicked: root.transposeChordNames = !root.transposeChordNames
        }

        CheckBox {
            Layout.fillWidth: true
            text: qsTrc("orchestrion/transpose", "Use double sharps and flats")
            checked: root.useDoubleSharpsFlats
            onClicked: root.useDoubleSharpsFlats = !root.useDoubleSharpsFlats
        }

        StyledTextLabel {
            Layout.fillWidth: true
            visible: model.error !== ""
            text: model.error
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            font: ui.theme.bodyBoldFont
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignRight
            spacing: 8

            FlatButton {
                text: qsTrc("orchestrion/transpose", "Cancel")
                onClicked: root.hide()
            }

            FlatButton {
                text: qsTrc("orchestrion/transpose", "Transpose")
                accentButton: true
                enabled: model.hasScore
                onClicked: root.apply()
            }
        }
    }
}
