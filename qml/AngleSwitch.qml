// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
pragma ComponentBehavior: Bound
import QtQuick
import PCalc
import Perspicio.UI

// Graus ou radianos, sempre à vista no modo científico.
Rectangle {
    id: sw

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 30
    radius: height / 2
    color: Theme.fieldBg

    Row {
        id: row
        x: 3
        y: 3
        Repeater {
            model: [{ value: "degrees", text: qsTr("Graus") }, { value: "radians", text: qsTr("Radianos") }]
            delegate: Rectangle {
                id: option
                required property var modelData
                readonly property bool current: Settings.angleUnit === modelData.value
                function choose() { Settings.angleUnit = modelData.value }

                width: label.implicitWidth + 20
                height: 24
                radius: height / 2
                color: current ? Theme.selected : hover.hovered ? Theme.hover : "transparent"
                Behavior on color { ColorAnimation { duration: Theme.durationFade } }

                activeFocusOnTab: true
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.text
                Accessible.checked: current
                Accessible.onPressAction: choose()
                Keys.onPressed: event => {
                    if (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                        option.choose()
                        event.accepted = true
                    }
                }
                Text {
                    id: label
                    anchors.centerIn: parent
                    text: option.modelData.text
                    color: option.current ? Theme.text : Theme.subtext
                    font.pixelSize: Theme.fontCaption
                }
                HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: option.choose() }
                FocusRing { shown: option.activeFocus; radius: option.radius + 3 }
            }
        }
    }
}
