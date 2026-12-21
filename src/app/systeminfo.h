// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "app/formatting.h"

#include <QObject>
#include <QQmlEngine>

// Informações fixas para a interface.
class SystemInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString sample READ sample CONSTANT)     // número de exemplo no formato regional

public:
    using QObject::QObject;
    QString version() const { return QStringLiteral(PCALC_VERSION); }
    QString sample() const
    {
        pcalc::NumberFormat f = numberFormat();
        f.grouping = true;
        return QString::fromStdString(pcalc::formatNumber("1234567.89", f));
    }
};
