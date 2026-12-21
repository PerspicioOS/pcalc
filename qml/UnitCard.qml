// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import PCalc
import Perspicio.UI

// Um lado da conversão: a unidade (clique para trocar) e o valor.
Rectangle {
    id: card

    property var options: []
    property string unit
    property string value
    property bool active: false         // o lado em que se digita
    property string error
    signal unitChosen(string unit)
    signal contextMenuRequested(real x, real y)

    readonly property string symbol: {
        for (const o of options)
            if (o.value === unit) return o.symbol
        return ""
    }

    Layout.fillWidth: true
    implicitHeight: 88
    radius: Theme.menuRadius
    color: Theme.fieldBg
    border.color: active ? Qt.alpha(Theme.accent, 0.55) : Theme.border

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => card.contextMenuRequested(point.position.x, point.position.y)
    }

    OptionSelector {
        x: 6
        y: 6
        implicitHeight: 30
        options: card.options
        value: card.unit
        onActivated: v => card.unitChosen(v)
    }
    Text {
        anchors { right: parent.right; rightMargin: 14; top: parent.top; topMargin: 12 }
        text: card.symbol
        color: Theme.subtext
        font.pixelSize: Theme.fontBody
    }
    FitText {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom
                  leftMargin: 14; rightMargin: 14; bottomMargin: 6 }
        height: 42
        text: card.error !== "" ? card.error : card.value
        size: card.error !== "" ? Theme.fontLarge : 30
        minimumSize: Theme.fontSmall
        color: card.error !== "" ? Theme.danger : Theme.text
        Accessible.role: Accessible.StaticText
        Accessible.name: text + " " + card.symbol
    }
}
