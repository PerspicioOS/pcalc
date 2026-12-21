// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import PCalc
import Perspicio.UI

// Histórico: clicar numa conta usa o resultado; o botão ao lado copia.
GlassDialog {
    id: dlg

    signal used(int row)
    signal copied()

    readonly property Item host: parent
    width: Math.min(400, host ? host.width - 24 : 356)
    height: host ? Math.min(560, host.height - 48) : 460
    padding: 14
    topPadding: 18

    onAboutToShow: {
        History.refresh()
        list.positionViewAtBeginning()
        list.currentIndex = 0
        list.forceActiveFocus()
    }

    contentItem: ColumnLayout {
        spacing: 8

        Text {
            Layout.leftMargin: 8
            Layout.fillWidth: true
            text: qsTr("Histórico")
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            EmptyState {
                anchors.fill: parent
                visible: list.count === 0
                message: Settings.keepHistory ? qsTr("Nenhuma conta ainda") : qsTr("O histórico está desligado")
            }

            ListView {
                id: list
                anchors.fill: parent
                clip: true
                model: History
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                activeFocusOnTab: true
                ScrollIndicator.vertical: ScrollIndicator {}
                Keys.onReturnPressed: if (count > 0) dlg.used(currentIndex)
                Keys.onEnterPressed: if (count > 0) dlg.used(currentIndex)

                delegate: Rectangle {
                    id: row
                    required property int index
                    required property string expression
                    required property string result

                    width: ListView.view.width
                    height: 60
                    radius: Theme.itemRadius
                    color: tap.pressed ? Theme.selected
                         : hover.hovered || (ListView.isCurrentItem && list.activeFocus) ? Theme.hover : "transparent"
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("%1 = %2. Usar este resultado").arg(expression).arg(result)
                    Accessible.onPressAction: dlg.used(index)

                    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                    TapHandler { id: tap; onTapped: dlg.used(row.index) }

                    Text {
                        anchors { left: parent.left; right: copyButton.left; top: parent.top; leftMargin: 10; rightMargin: 8; topMargin: 9 }
                        text: row.expression
                        color: Theme.subtext
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                    }
                    Text {
                        anchors { left: parent.left; right: copyButton.left; bottom: parent.bottom; leftMargin: 10; rightMargin: 8; bottomMargin: 8 }
                        text: row.result
                        color: Theme.text
                        font.pixelSize: Theme.fontTitle
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: Theme.fontCaption
                        textFormat: Text.PlainText
                    }

                    // Copiar: MouseArea (e não TapHandler) para o clique não chegar também à linha
                    Rectangle {
                        id: copyButton
                        anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
                        width: Theme.toolbarButtonSize
                        height: Theme.toolbarButtonSize
                        radius: Theme.itemRadius
                        color: copyArea.pressed ? Theme.selected : copyArea.containsMouse ? Theme.hover : "transparent"
                        Accessible.role: Accessible.Button
                        Accessible.name: qsTr("Copiar %1").arg(row.result)
                        Accessible.onPressAction: copyArea.run()
                        Image {
                            anchors.centerIn: parent
                            width: 18; height: 18
                            sourceSize: Qt.size(Math.ceil(18 * Screen.devicePixelRatio), Math.ceil(18 * Screen.devicePixelRatio))
                            source: "image://pcalc/copy/" + Theme.subtext
                        }
                        MouseArea {
                            id: copyArea
                            function run() { History.copy(row.index); dlg.copied() }
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: run()
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 4
            Layout.rightMargin: 4
            Layout.bottomMargin: 4
            spacing: 8
            PillButton {
                visible: list.count > 0
                text: qsTr("Limpar")
                onClicked: confirm.openWith(qsTr("Limpar o histórico?"),
                                            qsTr("Todas as contas guardadas serão apagadas deste computador."),
                                            qsTr("Limpar"))
            }
            Item { Layout.fillWidth: true }
            PillButton { text: qsTr("Fechar"); onClicked: dlg.close() }
        }
    }

    ConfirmDialog {
        id: confirm
        width: Math.min(400, dlg.host ? dlg.host.width - 32 : 340)
        onConfirmed: History.clear()
    }
}
