// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "app/formatting.h"

#include "app/settings.h"

#include <QLocale>

pcalc::NumberFormat numberFormat()
{
    // LC_NUMERIC manda (no KDE: Configurações do sistema > Região e idioma > Números)
    const QLocale l = QLocale::system();
    pcalc::NumberFormat f;
    f.decimal = l.decimalPoint().toStdString();
    f.group = l.groupSeparator().toStdString();
    f.grouping = Settings::instance()->grouping();
    return f;
}

QString errorMessage(pcalc::Error e)
{
    using pcalc::Error;
    const auto t = [](const char *s) { return QCoreApplication::translate("Errors", s); };
    switch (e) {
    case Error::None: return {};
    case Error::Incomplete:
    case Error::Syntax: return t("Conta incompleta");
    case Error::DivisionByZero: return t("Não dá para dividir por zero");
    case Error::NegativeRoot: return t("Raiz de número negativo");
    case Error::LogDomain: return t("Logaritmo só de número positivo");
    case Error::InverseTrigDomain: return t("O valor precisa estar entre −1 e 1");
    case Error::TangentUndefined: return t("Tangente não existe nesse ângulo");
    case Error::FactorialDomain: return t("Fatorial só de inteiro positivo");
    case Error::PowerDomain: return t("Potência sem resultado real");
    case Error::AngleTooLarge: return t("Ângulo grande demais");
    case Error::Overflow: return t("Resultado grande demais");
    case Error::Underflow: return t("Resultado pequeno demais");
    case Error::TooComplex: return t("Conta longa demais");
    case Error::BelowAbsoluteZero: return t("Abaixo do zero absoluto");
    }
    return {};
}
