// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import PCalc
import Perspicio.UI

// Janela da PCalc: barra superior (nome, menu ⋯ e botões da janela) e o modo atual.
// O tamanho acompanha o modo; no básico, volta sempre ao compacto.
GlassWindow {
    id: win

    readonly property string mode: Settings.mode
    readonly property var sizes: ({ basic: Qt.size(380, 520), scientific: Qt.size(680, 520), converter: Qt.size(380, 580) })
    readonly property var pane: paneLoader.item
    readonly property bool dialogOpen: aboutOpen || historyOpen || settingsOpen
    readonly property bool aboutOpen: aboutLoader.item !== null && aboutLoader.item.visible
    readonly property bool historyOpen: historyLoader.item !== null && historyLoader.item.visible
    readonly property bool settingsOpen: settingsLoader.item !== null && settingsLoader.item.visible
    readonly property bool busy: dialogOpen || mainMenu.visible || contextMenu.visible

    visible: true
    minimumWidth: mode === "scientific" ? 600 : 340
    minimumHeight: mode === "converter" ? 530 : 460
    title: "PCalc"

    Component.onCompleted: { fitToMode(); area.forceActiveFocus() }

    Binding { target: Theme; property: "scheme"; value: Settings.theme }

    // ---------- Tamanho ----------
    property bool fitPending: false
    function fitToMode() {
        if (maximized || fullScreen) { fitPending = true; return }
        width = sizes[mode].width
        height = sizes[mode].height
        fitPending = false
    }
    onModeChanged: Qt.callLater(fitToMode)
    onVisibilityChanged: if (fitPending && !maximized && !fullScreen) Qt.callLater(fitToMode)

    // ---------- Ações ----------
    function show(loader) {
        loader.active = true
        loader.item.open()
    }
    function copy() { if (pane.copy()) toast.show(qsTr("Copiado")) }
    function paste() { if (!pane.paste()) toast.show(qsTr("O texto copiado não é um número nem uma conta")) }
    function popContextMenu(item, x, y) {
        const p = item.mapToItem(area, x, y)
        contextMenu.popup(area, p.x, p.y)
    }

    component Action: Shortcut { enabled: !win.busy }
    Action { sequences: [StandardKey.Copy]; onActivated: win.copy() }
    Action { sequences: [StandardKey.Paste]; onActivated: win.paste() }
    Action { sequence: "Ctrl+1"; onActivated: Settings.mode = "basic" }
    Action { sequence: "Ctrl+2"; onActivated: Settings.mode = "scientific" }
    Action { sequence: "Ctrl+3"; onActivated: Settings.mode = "converter" }
    Action { sequence: "Ctrl+H"; onActivated: win.show(historyLoader) }
    Action { sequence: "Ctrl+,"; onActivated: win.show(settingsLoader) }
    Shortcut { sequences: ["Ctrl+Q", "Ctrl+W"]; onActivated: win.close() }

    // ---------- Teclado físico ----------
    // Do evento para a ação das teclas da tela; vazio se não for conosco
    function actionFor(event) {
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
            return ""
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter: return "="
        case Qt.Key_Backspace: return "back"
        case Qt.Key_Delete:
        case Qt.Key_Escape: return "clear"
        case Qt.Key_Dead_Circumflex: return win.mode === "scientific" ? "^" : ""   // teclados em português
        }
        const t = event.text
        if (t === "") return ""
        if (/^[0-9]$/.test(t)) return t
        switch (t) {
        case ",":
        case ".": return "."
        case "+": case "-": case "*": case "/": case "=": case "%": return t
        case "x": case "X": case "×": return "*"
        case "÷": case ":": return "/"
        }
        if (win.mode !== "scientific") return ""
        const letters = { "(": "(", ")": ")", "^": "^", "!": "!", "p": "pi", "e": "e", "s": "sin", "c": "cos",
                          "t": "tan", "l": "log", "n": "ln", "r": "sqrt" }
        return letters[t.toLowerCase()] ?? ""
    }
    property string flash
    Timer { id: flashTimer; interval: 110; onTriggered: win.flash = "" }

    // ---------- Menus ----------
    component Entry: GlassMenuItem {}
    component Check: GlassMenuItem {
        property bool marked: false
        property string label
        text: (marked ? "✓   " : "      ") + label
    }

    GlassMenu {
        id: mainMenu
        cascade: false      // janela estreita: o submenu abre no lugar do menu, sem cobrir pela metade
        GlassMenu {
            title: qsTr("Modo")
            Check { label: qsTr("Básico"); marked: win.mode === "basic"; onTriggered: Settings.mode = "basic" }
            Check { label: qsTr("Científico"); marked: win.mode === "scientific"; onTriggered: Settings.mode = "scientific" }
            Check { label: qsTr("Conversor"); marked: win.mode === "converter"; onTriggered: Settings.mode = "converter" }
        }
        Entry { text: qsTr("Histórico"); onTriggered: win.show(historyLoader) }
        Entry { text: qsTr("Configurações"); onTriggered: win.show(settingsLoader) }
        GlassMenuSeparator {}
        Entry { text: qsTr("Sobre a PCalc"); onTriggered: win.show(aboutLoader) }
        Entry { text: qsTr("Sair"); onTriggered: win.close() }
    }
    GlassMenu {
        id: contextMenu
        Entry { text: qsTr("Copiar"); onTriggered: win.copy() }
        Entry { text: qsTr("Colar"); onTriggered: win.paste() }
    }

    // ---------- Janela ----------
    Item {
        id: area
        anchors.fill: parent
        focus: true

        Keys.onPressed: event => {
            const a = win.actionFor(event)
            if (a === "") return
            event.accepted = true
            win.flash = a
            flashTimer.restart()
            win.pane.press(a)
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            // Com uma janelinha aberta, o clique que a fecha não pode chegar às teclas de trás
            enabled: !win.dialogOpen

            TitleBar {
                leftMargin: 18
                Text {
                    Layout.fillWidth: true
                    text: "PCalc"
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Accessible.role: Accessible.Heading
                }
                ToolbarButton {
                    id: menuButton
                    glyph: "⋯"
                    accessibleName: qsTr("Menu")
                    onClicked: mainMenu.popup(menuButton, menuButton.width - Theme.menuWidth, menuButton.height + 4)
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Loader {
                    id: paneLoader
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 0
                    // Maximizada, o teclado cresce até um limite confortável
                    width: Math.min(parent.width - 28, win.mode === "scientific" ? 1100 : 640)
                    height: parent.height - 14
                    sourceComponent: win.mode === "converter" ? converterPane : calculatorPane
                }
                Component {
                    id: calculatorPane
                    CalculatorPane { scientific: win.mode === "scientific"; flash: win.flash }
                }
                Component {
                    id: converterPane
                    ConverterPane { flash: win.flash }
                }
                Connections {
                    target: paneLoader.item
                    function onNotify(message) { toast.show(message) }
                    function onContextMenuRequested(item, x, y) { win.popContextMenu(item, x, y) }
                }
            }
        }
    }

    // ---------- Janelinhas (criadas só quando abertas) ----------
    Loader {
        id: historyLoader
        active: false
        sourceComponent: HistoryDialog {
            onUsed: row => {
                close()
                if (!win.pane.useHistory(row)) toast.show(qsTr("Esta conversão não aceita valor negativo"))
            }
            onCopied: { close(); toast.show(qsTr("Copiado")) }
            onClosed: area.forceActiveFocus()
        }
    }
    Loader {
        id: settingsLoader
        active: false
        sourceComponent: SettingsDialog { onClosed: area.forceActiveFocus() }
    }
    Loader {
        id: aboutLoader
        active: false
        sourceComponent: AboutDialog {
            appName: "PCalc"
            version: SystemInfo.version
            iconSource: "qrc:/pcalc/icons/pcalc.svg"
            description: qsTr("Calculadora do Perspicio OS")
            details: qsTr("Software livre · Licença MIT\nSem anúncios, sem rastreamento, funciona sem internet.")
            onClosed: area.forceActiveFocus()
        }
    }

    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        maxWidth: win.width - 28
        timeout: 2200
    }
}
