// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import Perspicio.UI

// Tecla da calculadora. Só cores e medidas do Theme; o tamanho vem da grade.
// kind: "digit" (padrão), "function" (mais discreta), "operator" (tom de destaque), "equals".
Rectangle {
    id: key

    property string action              // o que a tecla faz ("7", "+", "sqrt"…)
    property string label: action
    property string icon                // SVG de assets/icons, no lugar do texto
    property string kind: "digit"
    property string accessibleName: label
    property int fontSize: Theme.fontHeader
    property bool available: true
    property string flash               // ação apertada no teclado físico: a tecla acende junto
    signal pressed(string action)

    readonly property bool down: available && (tap.pressed || (flash !== "" && flash === action))
    readonly property color ink: kind === "equals" ? Theme.accentText : Theme.text

    Layout.fillWidth: true
    Layout.fillHeight: true
    Layout.preferredWidth: 10           // todas as colunas iguais
    Layout.preferredHeight: 10
    radius: Theme.menuRadius
    opacity: available ? 1 : Theme.opacityDisabledButton
    color: {
        if (kind === "equals")
            return down ? Qt.darker(Theme.accent, 1.2) : hover.hovered ? Qt.lighter(Theme.accent, 1.08) : Theme.accent
        if (kind === "operator")
            return down ? Theme.accent : hover.hovered ? Qt.alpha(Theme.accent, Theme.selected.a + 0.12) : Theme.selected
        if (down)
            return Theme.selected
        if (hover.hovered)
            return Qt.alpha(Theme.hover, Theme.hover.a + 0.05)
        return kind === "function" ? Theme.sidebarBg : Theme.fieldBg
    }
    border.color: kind === "equals" ? "transparent" : Theme.border
    border.width: 1
    Behavior on color { ColorAnimation { duration: Theme.durationPress } }

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: accessibleName
    Accessible.onPressAction: if (available) key.pressed(action)
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            if (key.available) key.pressed(key.action)
            event.accepted = true
        }
    }

    Text {
        visible: key.icon === ""
        anchors.centerIn: parent
        text: key.label
        color: key.ink
        font.pixelSize: key.fontSize
        font.weight: key.kind === "equals" ? Font.DemiBold : Font.Normal
    }
    Image {
        visible: key.icon !== ""
        anchors.centerIn: parent
        width: Theme.iconSize
        height: Theme.iconSize
        sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
        source: key.icon ? "image://pcalc/" + key.icon + "/" + key.ink : ""
    }

    HoverHandler { id: hover; enabled: key.available; cursorShape: Qt.PointingHandCursor }
    TapHandler {
        id: tap
        // Aceita toques rápidos seguidos e o dedo que escorrega um pouco dentro da tecla
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onTapped: if (key.available) key.pressed(key.action)
    }
    FocusRing { shown: key.activeFocus; radius: key.radius + 3 }
}
