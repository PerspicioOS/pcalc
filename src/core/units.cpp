// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/units.h"

namespace pcalc {

// Fator de cada unidade para a unidade de base, como fração exata (numerador / divisor).
// Definições: SI; jarda e libra internacionais (1959); galão dos EUA (231 pol³) e imperial
// (4,54609 L); mês e ano médios do calendário gregoriano (365,2425 dias); kB = 1000 B e
// KiB = 1024 B (IEC 80000-13).
const std::vector<UnitCategory> &unitCategories()
{
    static const std::vector<UnitCategory> list = {
        {"length", "Comprimento", "m", "ft", {
            {"um", "Micrômetro", "µm", "1", "1000000"},
            {"mm", "Milímetro", "mm", "1", "1000"},
            {"cm", "Centímetro", "cm", "1", "100"},
            {"m", "Metro", "m", "1", "1"},
            {"km", "Quilômetro", "km", "1000", "1"},
            {"in", "Polegada", "pol", "0.0254", "1"},
            {"ft", "Pé", "pé", "0.3048", "1"},
            {"yd", "Jarda", "jd", "0.9144", "1"},
            {"mi", "Milha", "mi", "1609.344", "1"},
            {"nmi", "Milha náutica", "mn", "1852", "1"},
        }},
        {"mass", "Massa", "kg", "lb", {
            {"mg", "Miligrama", "mg", "1", "1000000"},
            {"g", "Grama", "g", "1", "1000"},
            {"kg", "Quilograma", "kg", "1", "1"},
            {"t", "Tonelada", "t", "1000", "1"},
            {"oz", "Onça", "oz", "0.028349523125", "1"},
            {"lb", "Libra", "lb", "0.45359237", "1"},
            {"st", "Stone", "st", "6.35029318", "1"},
        }},
        {"temperature", "Temperatura", "C", "F", {
            {"C", "Celsius", "°C", "", ""},
            {"F", "Fahrenheit", "°F", "", ""},
            {"K", "Kelvin", "K", "", ""},
        }},
        {"area", "Área", "m2", "ha", {
            {"mm2", "Milímetro quadrado", "mm²", "1", "1000000"},
            {"cm2", "Centímetro quadrado", "cm²", "1", "10000"},
            {"m2", "Metro quadrado", "m²", "1", "1"},
            {"ha", "Hectare", "ha", "10000", "1"},
            {"km2", "Quilômetro quadrado", "km²", "1000000", "1"},
            {"in2", "Polegada quadrada", "pol²", "0.00064516", "1"},
            {"ft2", "Pé quadrado", "pé²", "0.09290304", "1"},
            {"yd2", "Jarda quadrada", "jd²", "0.83612736", "1"},
            {"ac", "Acre", "ac", "4046.8564224", "1"},
            {"mi2", "Milha quadrada", "mi²", "2589988.110336", "1"},
        }},
        {"volume", "Volume", "l", "gal", {
            {"ml", "Mililitro", "mL", "1", "1000"},
            {"l", "Litro", "L", "1", "1"},
            {"m3", "Metro cúbico", "m³", "1000", "1"},
            {"cm3", "Centímetro cúbico", "cm³", "1", "1000"},
            {"in3", "Polegada cúbica", "pol³", "0.016387064", "1"},
            {"ft3", "Pé cúbico", "pé³", "28.316846592", "1"},
            {"floz", "Onça líquida (EUA)", "fl oz", "0.0295735295625", "1"},
            {"cup", "Xícara (EUA)", "xíc.", "0.2365882365", "1"},
            {"pt", "Pinta (EUA)", "pt", "0.473176473", "1"},
            {"qt", "Quarto (EUA)", "qt", "0.946352946", "1"},
            {"gal", "Galão (EUA)", "gal", "3.785411784", "1"},
            {"galuk", "Galão imperial", "gal imp.", "4.54609", "1"},
        }},
        {"speed", "Velocidade", "kmh", "mph", {
            {"ms", "Metro por segundo", "m/s", "1", "1"},
            {"kmh", "Quilômetro por hora", "km/h", "1000", "3600"},
            {"mph", "Milha por hora", "mph", "0.44704", "1"},
            {"kn", "Nó", "nó", "1852", "3600"},
            {"fts", "Pé por segundo", "pé/s", "0.3048", "1"},
        }},
        {"time", "Tempo", "h", "min", {
            {"us", "Microssegundo", "µs", "1", "1000000"},
            {"ms", "Milissegundo", "ms", "1", "1000"},
            {"s", "Segundo", "s", "1", "1"},
            {"min", "Minuto", "min", "60", "1"},
            {"h", "Hora", "h", "3600", "1"},
            {"d", "Dia", "d", "86400", "1"},
            {"wk", "Semana", "sem.", "604800", "1"},
            {"mo", "Mês (média)", "mês", "2629746", "1"},
            {"y", "Ano (média)", "ano", "31556952", "1"},
        }},
        {"data", "Armazenamento digital", "GB", "GiB", {
            {"bit", "Bit", "bit", "1", "8"},
            {"B", "Byte", "B", "1", "1"},
            {"kB", "Quilobyte", "kB", "1000", "1"},
            {"MB", "Megabyte", "MB", "1000000", "1"},
            {"GB", "Gigabyte", "GB", "1000000000", "1"},
            {"TB", "Terabyte", "TB", "1000000000000", "1"},
            {"PB", "Petabyte", "PB", "1000000000000000", "1"},
            {"KiB", "Kibibyte", "KiB", "1024", "1"},
            {"MiB", "Mebibyte", "MiB", "1048576", "1"},
            {"GiB", "Gibibyte", "GiB", "1073741824", "1"},
            {"TiB", "Tebibyte", "TiB", "1099511627776", "1"},
            {"PiB", "Pebibyte", "PiB", "1125899906842624", "1"},
        }},
    };
    return list;
}

namespace {

const Unit *findUnit(const UnitCategory &c, const std::string &id)
{
    for (const Unit &u : c.units)
        if (u.id == id)
            return &u;
    return nullptr;
}

Result convertTemperature(const Number &v, const std::string &from, const std::string &to)
{
    static const Number zeroC("273.15");
    // Tudo passa por kelvin
    Number k = v;
    if (from == "C")
        k = v + zeroC;
    else if (from == "F")
        k = (v - 32) * 5 / 9 + zeroC;
    Result r;
    if (k < 0) {
        static const Number tolerance("1e-80");
        if (k < -tolerance) {
            r.error = Error::BelowAbsoluteZero;
            return r;
        }
        k = 0;
    }
    if (from == to)
        r.value = v;
    else if (to == "C")
        r.value = k - zeroC;
    else if (to == "F")
        r.value = (k - zeroC) * 9 / 5 + 32;
    else
        r.value = k;
    return r;
}

}   // namespace

const UnitCategory *findCategory(const std::string &id)
{
    for (const UnitCategory &c : unitCategories())
        if (c.id == id)
            return &c;
    return nullptr;
}

Result convert(const std::string &category, const std::string &from, const std::string &to, const Number &value)
{
    Result r;
    const UnitCategory *c = findCategory(category);
    const Unit *a = c ? findUnit(*c, from) : nullptr;
    const Unit *b = c ? findUnit(*c, to) : nullptr;
    if (!a || !b) {
        r.error = Error::Syntax;
        return r;
    }
    if (category == "temperature")
        return convertTemperature(value, from, to);
    // Multiplica tudo antes da única divisão, para não perder dígitos no caminho
    r.value = value * Number(a->numerator) * Number(b->divisor) / (Number(a->divisor) * Number(b->numerator));
    return r;
}

}   // namespace pcalc
