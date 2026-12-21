// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import PCalc
import Perspicio.UI

// Teclado básico, 4 × 5.
GridLayout {
    id: pad

    property string flash
    signal pressed(string action)

    columns: 4
    columnSpacing: 8
    rowSpacing: 8

    component K: Key { flash: pad.flash; onPressed: a => pad.pressed(a) }

    K { action: "clear"; label: "C"; kind: "function"; accessibleName: qsTr("Limpar") }
    K { action: "back"; icon: "backspace"; kind: "function"; accessibleName: qsTr("Apagar") }
    K { action: "%"; kind: "function"; accessibleName: qsTr("Porcentagem") }
    K { action: "/"; label: "÷"; kind: "operator"; accessibleName: qsTr("Dividir") }
    K { action: "7" }
    K { action: "8" }
    K { action: "9" }
    K { action: "*"; label: "×"; kind: "operator"; accessibleName: qsTr("Multiplicar") }
    K { action: "4" }
    K { action: "5" }
    K { action: "6" }
    K { action: "-"; label: "−"; kind: "operator"; accessibleName: qsTr("Subtrair") }
    K { action: "1" }
    K { action: "2" }
    K { action: "3" }
    K { action: "+"; kind: "operator"; accessibleName: qsTr("Somar") }
    K { action: "neg"; label: "±"; accessibleName: qsTr("Inverter o sinal") }
    K { action: "0" }
    K { action: "."; label: Calculator.decimalPoint; accessibleName: qsTr("Separador decimal") }
    K { action: "="; kind: "equals"; accessibleName: qsTr("Igual") }
}
