// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "core/units.h"

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

// Conversor de unidades para a interface. A conta é do motor (src/core/units).
class Converter : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantList categories READ categories CONSTANT)        // [{ value, text }]
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY changed)
    Q_PROPERTY(QVariantList units READ units NOTIFY categoryChanged)    // [{ value, text, symbol }]
    Q_PROPERTY(QString from READ from WRITE setFrom NOTIFY changed)
    Q_PROPERTY(QString to READ to WRITE setTo NOTIFY changed)
    Q_PROPERTY(QString input READ input NOTIFY changed)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool signedValues READ signedValues NOTIFY changed)      // só temperatura tem negativos

public:
    explicit Converter(QObject *parent = nullptr);

    QVariantList categories() const;
    QString category() const { return m_category; }
    void setCategory(const QString &id);
    QVariantList units() const;
    QString from() const { return m_from; }
    void setFrom(const QString &id);
    QString to() const { return m_to; }
    void setTo(const QString &id);
    QString input() const;
    QString output() const;
    QString error() const;
    bool signedValues() const { return m_category == QLatin1String("temperature"); }

    Q_INVOKABLE bool press(const QString &key);     // 0-9 . neg back clear swap
    Q_INVOKABLE bool copy() const;
    Q_INVOKABLE bool paste();
    Q_INVOKABLE bool useHistory(int row);

signals:
    void changed();
    void categoryChanged();

private:
    bool setInput(const std::string &raw);
    void refresh();

    QString m_category;
    QString m_from;
    QString m_to;
    std::string m_input = "1";
    pcalc::Result m_result;
};
