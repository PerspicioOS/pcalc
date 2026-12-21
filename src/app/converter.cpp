// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "app/converter.h"

#include "app/history.h"
#include "app/formatting.h"
#include "app/settings.h"

#include <QClipboard>
#include <QGuiApplication>

using namespace pcalc;

Converter::Converter(QObject *parent)
    : QObject(parent)
{
    setCategory(QStringLiteral("length"));
    connect(Settings::instance(), &Settings::changed, this, &Converter::changed);
}

QVariantList Converter::categories() const
{
    QVariantList list;
    for (const UnitCategory &c : unitCategories())
        list << QVariantMap{{QStringLiteral("value"), QString::fromUtf8(c.id)}, {QStringLiteral("text"), QString::fromUtf8(c.name)}};
    return list;
}

QVariantList Converter::units() const
{
    QVariantList list;
    if (const UnitCategory *c = findCategory(m_category.toStdString()))
        for (const Unit &u : c->units)
            list << QVariantMap{{QStringLiteral("value"), QString::fromUtf8(u.id)}, {QStringLiteral("text"), QString::fromUtf8(u.name)},
                                {QStringLiteral("symbol"), QString::fromUtf8(u.symbol)}};
    return list;
}

void Converter::setCategory(const QString &id)
{
    const UnitCategory *c = findCategory(id.toStdString());
    if (!c || id == m_category)
        return;
    m_category = id;
    m_from = QString::fromUtf8(c->defaultFrom);
    m_to = QString::fromUtf8(c->defaultTo);
    if (!signedValues() && m_input[0] == '-')
        m_input.erase(0, 1);
    emit categoryChanged();
    refresh();
}

void Converter::setFrom(const QString &id)
{
    if (id == m_from)
        return;
    if (id == m_to)     // escolher a mesma unidade dos dois lados troca uma pela outra
        m_to = m_from;
    m_from = id;
    refresh();
}

void Converter::setTo(const QString &id)
{
    if (id == m_to)
        return;
    if (id == m_from)
        m_from = m_to;
    m_to = id;
    refresh();
}

QString Converter::input() const { return QString::fromStdString(formatNumber(m_input, numberFormat())); }

QString Converter::output() const
{
    return m_result.ok() ? QString::fromStdString(formatNumber(toDisplayString(m_result.value), numberFormat())) : QString();
}

QString Converter::error() const { return errorMessage(m_result.error); }

void Converter::refresh()
{
    Number v;
    m_result = {};
    if (parseNumber(m_input, v))
        m_result = convert(m_category.toStdString(), m_from.toStdString(), m_to.toStdString(), v);
    else
        m_result.error = Error::Incomplete;
    emit changed();
}

bool Converter::press(const QString &key)
{
    const std::string k = key.toStdString();
    const char c = k.size() == 1 ? k[0] : 0;
    const bool negative = m_input[0] == '-';
    std::string digits = negative ? m_input.substr(1) : m_input;
    if (c >= '0' && c <= '9') {
        if (digits.size() >= 24 || digits.find('e') != std::string::npos)
            return false;
        digits = digits == "0" ? k : digits + c;
    } else if (c == '.') {
        if (digits.find_first_of(".e") != std::string::npos)
            return false;
        digits += '.';
    } else if (k == "back") {
        if (digits.find('e') != std::string::npos)
            digits = "0";
        else
            digits.pop_back();
        if (digits.empty())
            digits = "0";
    } else if (k == "clear") {
        m_input = "0";
        refresh();
        return true;
    } else if (k == "swap") {
        std::swap(m_from, m_to);
        refresh();
        return true;
    } else if (k == "neg" && signedValues()) {
        m_input = negative ? digits : "-" + digits;
        refresh();
        return true;
    } else {
        return false;
    }
    m_input = (negative && !(k == "back" && digits == "0") ? "-" : "") + digits;
    refresh();
    return true;
}

bool Converter::setInput(const std::string &raw)
{
    Number v;
    if (!parseNumber(raw, v) || (raw[0] == '-' && !signedValues()))
        return false;
    m_input = raw;
    refresh();
    return true;
}

bool Converter::copy() const
{
    if (!m_result.ok())
        return false;
    QGuiApplication::clipboard()->setText(QString::fromStdString(formatPlain(toDisplayString(m_result.value), numberFormat())));
    return true;
}

bool Converter::paste()
{
    return setInput(readNumber(QGuiApplication::clipboard()->text().left(200).toStdString(), numberFormat()));
}

bool Converter::useHistory(int row)
{
    const History::Entry *e = History::instance()->at(row);
    return e && setInput(e->result.toStdString());
}
