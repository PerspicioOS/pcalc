// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import PCalc
import Perspicio.UI

// Modos básico e científico: o mesmo visor e o mesmo teclado; o científico soma as funções.
ColumnLayout {
    id: pane

    property bool scientific: false
    property string flash
    signal notify(string message)
    signal contextMenuRequested(Item item, real x, real y)

    function press(action) {
        const ok = Calculator.press(action)
        if (!ok && action === "nroot")
            notify(qsTr("Digite antes o índice. Ex.: 4 ⁿ√ 16"))
        return ok
    }
    function copy() { return Calculator.copy() }
    function paste() { return Calculator.paste() }
    function useHistory(row) { Calculator.useHistory(row); return true }

    spacing: 10

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredHeight: 84
        Layout.minimumHeight: 84
        Layout.maximumHeight: 130

        Loader {
            active: pane.scientific
            anchors { left: parent.left; bottom: parent.bottom; bottomMargin: 4 }
            sourceComponent: AngleSwitch {}
            z: 1
        }
        Display {
            anchors.fill: parent
            anchors.leftMargin: pane.scientific ? 170 : 6
            anchors.rightMargin: 6
            onContextMenuRequested: (x, y) => pane.contextMenuRequested(this, x, y)
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredHeight: 330
        spacing: 16

        Loader {
            active: pane.scientific
            visible: active
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 10
            sourceComponent: ScientificPad {
                flash: pane.flash
                onPressed: a => pane.press(a)
            }
        }
        BasicPad {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 11
            flash: pane.flash
            onPressed: a => pane.press(a)
        }
    }
}
