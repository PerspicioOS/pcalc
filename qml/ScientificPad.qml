// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import Perspicio.UI

// Funções científicas, 4 × 5, à esquerda do teclado básico.
GridLayout {
    id: pad

    property string flash
    signal pressed(string action)

    columns: 4
    columnSpacing: 8
    rowSpacing: 8

    component K: Key {
        kind: "function"
        fontSize: Theme.fontLarge
        flash: pad.flash
        onPressed: a => pad.pressed(a)
    }

    K { action: "("; accessibleName: qsTr("Abrir parêntese") }
    K { action: ")"; accessibleName: qsTr("Fechar parêntese") }
    K { action: "pi"; label: "π"; accessibleName: qsTr("Pi") }
    K { action: "e"; accessibleName: qsTr("Número e") }
    K { action: "sq"; label: "x²"; accessibleName: qsTr("Ao quadrado") }
    K { action: "^"; label: "xʸ"; accessibleName: qsTr("Potência") }
    K { action: "exp"; label: "eˣ"; accessibleName: qsTr("Exponencial") }
    K { action: "!"; label: "n!"; accessibleName: qsTr("Fatorial") }
    K { action: "sqrt"; label: "√"; accessibleName: qsTr("Raiz quadrada") }
    K { action: "cbrt"; label: "³√"; accessibleName: qsTr("Raiz cúbica") }
    K { action: "nroot"; label: "ⁿ√"; accessibleName: qsTr("Raiz de outro índice: digite o índice antes") }
    K { action: "ln"; accessibleName: qsTr("Logaritmo natural") }
    K { action: "sin"; accessibleName: qsTr("Seno") }
    K { action: "cos"; accessibleName: qsTr("Cosseno") }
    K { action: "tan"; accessibleName: qsTr("Tangente") }
    K { action: "log"; accessibleName: qsTr("Logaritmo na base 10") }
    K { action: "asin"; label: "sin⁻¹"; accessibleName: qsTr("Arco seno") }
    K { action: "acos"; label: "cos⁻¹"; accessibleName: qsTr("Arco cosseno") }
    K { action: "atan"; label: "tan⁻¹"; accessibleName: qsTr("Arco tangente") }
    K { action: "log2"; label: "log₂"; accessibleName: qsTr("Logaritmo na base 2") }
}
