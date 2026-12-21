// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import PCalc
import Perspicio.UI

// Visor: a conta em cima e o resultado embaixo. Digitando, a conta fica em destaque e o
// resultado parcial aparece discreto; depois do =, os dois trocam de papel.
Item {
    id: display

    readonly property bool finished: Calculator.finished
    signal contextMenuRequested(real x, real y)

    Accessible.role: Accessible.StaticText
    Accessible.name: Calculator.error !== "" ? Calculator.error
                   : finished ? Calculator.expression + " = " + Calculator.result
                              : Calculator.expression

    FitText {
        id: expression
        anchors { left: parent.left; right: parent.right; bottom: result.top }
        height: display.finished ? 28 : 52
        text: Calculator.expression + (display.finished ? " =" : "")
        size: display.finished ? Theme.fontTitle : 40
        minimumSize: display.finished ? Theme.fontSmall : Theme.fontHeader
        color: display.finished ? Theme.subtext : Theme.text
        Behavior on height { NumberAnimation { duration: Theme.durationFade; easing.type: Easing.OutCubic } }
    }
    FitText {
        id: result
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 2 }
        height: display.finished ? 52 : 28
        text: Calculator.error !== "" ? Calculator.error
            : Calculator.result === "" ? "" : (display.finished ? "" : "= ") + Calculator.result
        size: display.finished ? 40 : Calculator.error !== "" ? Theme.fontLarge : Theme.fontTitle
        minimumSize: display.finished ? Theme.fontHeader : Theme.fontSmall
        color: Calculator.error !== "" ? Theme.danger : display.finished ? Theme.text : Theme.subtext
        Behavior on height { NumberAnimation { duration: Theme.durationFade; easing.type: Easing.OutCubic } }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => display.contextMenuRequested(point.position.x, point.position.y)
    }
}
