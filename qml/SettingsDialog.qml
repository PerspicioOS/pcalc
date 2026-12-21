// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Layouts
import PCalc
import Perspicio.UI

// Configurações: poucas, numa janelinha só. Tudo é salvo na hora.
GlassDialog {
    id: dlg

    width: Math.min(400, parent ? parent.width - 24 : 356)

    contentItem: ColumnLayout {
        spacing: 0

        Text {
            Layout.fillWidth: true
            Layout.bottomMargin: 8
            text: qsTr("Configurações")
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
        }
        SettingRow {
            text: qsTr("Tema")
            OptionSelector {
                options: [
                    { value: "system", text: qsTr("Igual ao sistema") },
                    { value: "light", text: qsTr("Claro") },
                    { value: "dark", text: qsTr("Escuro") }
                ]
                value: Settings.theme
                onActivated: v => Settings.theme = v
            }
        }
        Separator { Layout.fillWidth: true }
        SettingRow {
            text: qsTr("Ângulos")
            OptionSelector {
                options: [
                    { value: "degrees", text: qsTr("Graus") },
                    { value: "radians", text: qsTr("Radianos") }
                ]
                value: Settings.angleUnit
                onActivated: v => Settings.angleUnit = v
            }
        }
        Separator { Layout.fillWidth: true }
        SettingRow {
            text: qsTr("Separar os milhares")
            description: Settings.grouping ? qsTr("Ex.: %1").arg(SystemInfo.sample) : ""
            SettingSwitch {
                checked: Settings.grouping
                Accessible.name: qsTr("Separar os milhares")
                onToggled: c => Settings.grouping = c
            }
        }
        Separator { Layout.fillWidth: true }
        SettingRow {
            text: qsTr("Guardar histórico")
            description: qsTr("Só neste computador.")
            SettingSwitch {
                checked: Settings.keepHistory
                Accessible.name: qsTr("Guardar histórico")
                onToggled: c => Settings.keepHistory = c
            }
        }
        PillButton {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 14
            text: qsTr("Fechar")
            onClicked: dlg.close()
        }
    }
}
