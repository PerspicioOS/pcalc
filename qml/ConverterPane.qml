// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import PCalc
import Perspicio.UI

// Conversor: categoria, os dois lados da conversão e um teclado numérico.
ColumnLayout {
    id: pane

    property string flash
    signal notify(string message)
    signal contextMenuRequested(Item item, real x, real y)

    function press(action) { return converter.press(action) }
    function copy() { return converter.copy() }
    function paste() { return converter.paste() }
    function useHistory(row) { return converter.useHistory(row) }

    spacing: 10

    Converter { id: converter }

    OptionSelector {
        id: category
        Layout.fillWidth: true
        options: converter.categories
        value: converter.category
        onActivated: v => converter.category = v
    }
    UnitCard {
        id: source
        active: true
        options: converter.units
        unit: converter.from
        value: converter.input
        onUnitChosen: u => converter.from = u
        onContextMenuRequested: (x, y) => pane.contextMenuRequested(source, x, y)
    }
    UnitCard {
        id: target
        options: converter.units
        unit: converter.to
        value: converter.output
        error: converter.error
        onUnitChosen: u => converter.to = u
        onContextMenuRequested: (x, y) => pane.contextMenuRequested(target, x, y)
    }

    GridLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.topMargin: 2
        columns: 4
        columnSpacing: 8
        rowSpacing: 8

        component K: Key { flash: pane.flash; onPressed: a => pane.press(a) }

        K { action: "7" }
        K { action: "8" }
        K { action: "9" }
        K { action: "back"; icon: "backspace"; kind: "function"; accessibleName: qsTr("Apagar") }
        K { action: "4" }
        K { action: "5" }
        K { action: "6" }
        K { action: "clear"; label: "C"; kind: "function"; accessibleName: qsTr("Limpar") }
        K { action: "1" }
        K { action: "2" }
        K { action: "3" }
        K { action: "swap"; icon: "swap"; kind: "operator"; Layout.rowSpan: 2; accessibleName: qsTr("Trocar as unidades") }
        K { action: "neg"; label: "±"; available: converter.signedValues; accessibleName: qsTr("Inverter o sinal") }
        K { action: "0" }
        K { action: "."; label: Calculator.decimalPoint; accessibleName: qsTr("Separador decimal") }
    }
}
