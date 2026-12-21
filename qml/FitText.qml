// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import Perspicio.UI

// Linha de números que diminui para caber; no tamanho mínimo, esconde o começo ("…").
Text {
    id: line

    property int size: 40
    property int minimumSize: 18

    font.pixelSize: Math.max(Math.min(size, minimumSize),
                             Math.min(size, Math.floor(size * width / Math.max(1, metrics.advanceWidth + 2))))
    font.features: ({ "tnum": 1 })      // algarismos com a mesma largura: não "dançam" ao digitar
    horizontalAlignment: Text.AlignRight
    verticalAlignment: Text.AlignVCenter
    elide: Text.ElideLeft
    textFormat: Text.PlainText
    maximumLineCount: 1

    TextMetrics {
        id: metrics
        text: line.text
        font.family: line.font.family
        font.weight: line.font.weight
        font.features: line.font.features
        font.pixelSize: line.size
    }
}
