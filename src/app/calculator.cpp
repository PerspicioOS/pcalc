// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "app/calculator.h"

#include "app/history.h"
#include "app/formatting.h"
#include "app/settings.h"

#include <QClipboard>
#include <QGuiApplication>

using namespace pcalc;

Calculator::Calculator(QObject *parent)
    : QObject(parent)
{
    m_result.error = Error::Incomplete;
    // Trocar graus/radianos ou o separador de milhares refaz o que está na tela
    connect(Settings::instance(), &Settings::changed, this, [this] {
        if (m_finished) {
            m_result = evaluate(m_expr.tokens(), angleUnit());
            m_error = m_result.error;
            m_finished = m_result.ok();
            emit changed();
        } else {
            refresh();
        }
    });
}

AngleUnit Calculator::angleUnit() const
{
    return Settings::instance()->angleUnit() == QLatin1String("radians") ? AngleUnit::Radians : AngleUnit::Degrees;
}

QString Calculator::errorMessage_() const { return errorMessage(m_error); }

QString Calculator::decimalPoint() const { return QString::fromStdString(numberFormat().decimal); }

QString Calculator::expression() const
{
    if (m_expr.empty())
        return QStringLiteral("0");
    return QString::fromStdString(m_expr.text(numberFormat()));
}

QString Calculator::result() const
{
    if (!m_result.ok())
        return {};
    return QString::fromStdString(formatNumber(toDisplayString(m_result.value), numberFormat()));
}

void Calculator::refresh()
{
    const Tokens t = m_expr.complete();
    // Um número sozinho não precisa de prévia
    const bool trivial = t.size() < 2 || (t.size() == 2 && t[0].type == TokenType::Minus && t[1].type == TokenType::Number);
    if (trivial && !(t.size() == 1 && t[0].type == TokenType::Constant)) {
        m_result = {};
        m_result.error = Error::Incomplete;
    } else {
        m_result = evaluate(t, angleUnit());
    }
    emit changed();
}

// Depois do =, continuar a conta parte do resultado com todos os dígitos: 1 ÷ 3 = × 3 = 1
void Calculator::continueFromResult()
{
    const Number v = m_result.value;
    m_expr.clear();
    m_expr.value(toDisplayString(v), toExactString(v));
    m_finished = false;
}

void Calculator::equals()
{
    const Tokens t = m_expr.complete();
    if (t.empty() || m_finished)
        return;
    m_result = evaluate(t, angleUnit());
    if (!m_result.ok()) {
        m_error = m_result.error;
        emit changed();
        return;
    }
    m_expr.trim();
    m_finished = true;
    if (t.size() > 1 || t[0].type == TokenType::Constant) {
        QString text = QString::fromStdString(m_expr.text(numberFormat()));
        if (m_expr.usesAngles())
            text += angleUnit() == AngleUnit::Degrees ? tr("  (graus)") : tr("  (radianos)");
        History::instance()->add({text, QString::fromStdString(toDisplayString(m_result.value)),
                                  QString::fromStdString(toExactString(m_result.value))});
    }
    emit changed();
}

bool Calculator::press(const QString &key)
{
    const std::string k = key.toStdString();
    if (k.empty())
        return false;
    if (k == "=") {
        equals();
        return true;
    }
    m_error = Error::None;
    if (k == "clear") {
        m_expr.clear();
        m_finished = false;
        refresh();
        return true;
    }
    if (k == "back") {
        // Logo depois do =, apagar volta a editar a conta
        if (m_finished)
            m_finished = false;
        else
            m_expr.backspace();
        refresh();
        return true;
    }

    const char c = k.size() == 1 ? k[0] : 0;
    const bool continues = (c && std::string("+-*/^%!").find(c) != std::string::npos) || k == "sq" || k == "neg" || k == "nroot";
    if (m_finished) {
        if (continues)
            continueFromResult();
        else
            m_expr.clear();
        m_finished = false;
    }

    bool ok = false;
    if (c >= '0' && c <= '9') ok = m_expr.digit(c);
    else if (c == '.') ok = m_expr.decimalPoint();
    else if (c && std::string("+-*/^").find(c) != std::string::npos) {
        // Tela vazia mostra 0: "+ 5" quer dizer "0 + 5"
        if (m_expr.empty() && c != '-')
            m_expr.digit('0');
        ok = m_expr.op(c);
    }
    else if (c == '(') ok = m_expr.open();
    else if (c == ')') ok = m_expr.close();
    else if (c == '%' || c == '!') ok = m_expr.postfix(k);
    else if (k == "sq") ok = m_expr.postfix("2");
    else if (k == "neg") ok = m_expr.negate();
    else if (k == "nroot") ok = m_expr.nthRoot();
    else if (k == "pi" || k == "e") ok = m_expr.constant(k);
    else if (k == "exp") ok = m_expr.constant("e") && m_expr.op('^');
    else {
        static const char *const names[] = {"sin", "cos", "tan", "asin", "acos", "atan", "ln", "log", "log2", "sqrt", "cbrt"};
        for (const char *n : names)
            if (k == n)
                ok = m_expr.function(k);
    }
    refresh();
    return ok;
}

bool Calculator::copy() const
{
    QString text;
    if (m_result.ok())
        text = QString::fromStdString(formatPlain(toDisplayString(m_result.value), numberFormat()));
    else if (!m_expr.empty() && m_error == Error::None) {
        // Só um número digitado: copia o número
        NumberFormat f = numberFormat();
        f.grouping = false;
        text = QString::fromStdString(m_expr.text(f)).replace(QChar(0x2212), QLatin1Char('-'));
    }
    if (text.isEmpty())
        return false;
    QGuiApplication::clipboard()->setText(text);
    return true;
}

bool Calculator::paste() { return insert(QGuiApplication::clipboard()->text()); }

bool Calculator::open(const QString &expression)
{
    if (!insert(expression))
        return false;
    if (Settings::instance()->mode() == QLatin1String("converter"))    // lá a conta não apareceria
        Settings::instance()->setMode(QStringLiteral("basic"));
    return true;
}

bool Calculator::insert(const QString &text)
{
    Expression e = m_finished ? Expression() : m_expr;
    if (!e.paste(text.toStdString(), numberFormat()))
        return false;
    m_expr = e;
    m_finished = false;
    m_error = Error::None;
    refresh();
    return true;
}

void Calculator::useHistory(int row)
{
    const History::Entry *e = History::instance()->at(row);
    if (!e)
        return;
    if (m_finished)
        m_expr.clear();
    m_finished = false;
    m_error = Error::None;
    m_expr.value(e->result.toStdString(), e->exact.toStdString());
    refresh();
}
