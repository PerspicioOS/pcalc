// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "core/expression.h"

#include <QObject>
#include <QQmlEngine>

// Liga o motor (src/core) à interface: recebe teclas, entrega textos prontos para mostrar.
class Calculator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString expression READ expression NOTIFY changed)
    Q_PROPERTY(QString result READ result NOTIFY changed)       // parcial enquanto digita; final depois do =
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool finished READ finished NOTIFY changed)      // o = foi apertado e deu certo
    Q_PROPERTY(QString decimalPoint READ decimalPoint NOTIFY changed)

public:
    explicit Calculator(QObject *parent = nullptr);

    QString expression() const;
    QString result() const;
    QString error() const { return errorMessage_(); }
    bool finished() const { return m_finished; }
    QString decimalPoint() const;

    // Teclas: 0-9 . + - * / ^ ( ) % ! = sq, nroot, neg, back, clear, pi, e, exp e os nomes das funções
    Q_INVOKABLE bool press(const QString &key);
    Q_INVOKABLE bool copy() const;
    Q_INVOKABLE bool paste();
    Q_INVOKABLE void useHistory(int row);
    // Conta recebida de outro programa (pcalc --expression): mostra o resultado, sem gravar no histórico.
    // Falso se não for uma conta; nada muda.
    bool open(const QString &expression);

signals:
    void changed();

private:
    void refresh();
    bool insert(const QString &text);
    void equals();
    void continueFromResult();
    pcalc::AngleUnit angleUnit() const;
    QString errorMessage_() const;

    pcalc::Expression m_expr;
    pcalc::Result m_result;
    pcalc::Error m_error = pcalc::Error::None;
    bool m_finished = false;
};
