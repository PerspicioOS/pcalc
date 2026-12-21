// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/number.h"

#include <cctype>
#include <cstdlib>

namespace pcalc {

bool parseNumber(const std::string &text, Number &out)
{
    // Validado aqui: a biblioteca aceita formas que não interessam ("inf", "nan")
    size_t i = 0;
    size_t digits = 0;
    if (i < text.size() && text[i] == '-')
        ++i;
    while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) { ++i; ++digits; }
    if (i < text.size() && text[i] == '.') {
        ++i;
        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) { ++i; ++digits; }
    }
    if (digits == 0 || text.size() > 400)
        return false;
    if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
        ++i;
        if (i < text.size() && (text[i] == '-' || text[i] == '+'))
            ++i;
        const size_t start = i;
        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) ++i;
        if (i == start || i - start > 5)
            return false;
        if (std::abs(std::atoi(text.c_str() + start)) > kMaxExponent)
            return false;
    }
    if (i != text.size())
        return false;
    out = Number(text);
    return true;
}

std::string toExactString(const Number &v)
{
    return v.str(0, std::ios_base::scientific);
}

std::string toDisplayString(const Number &v, int digits)
{
    if (v == 0)
        return "0";
    // d.ddd…e±x com "digits" algarismos significativos, já arredondado
    std::string s = v.str(digits - 1, std::ios_base::scientific);
    const bool negative = s[0] == '-';
    if (negative)
        s.erase(0, 1);
    const size_t e = s.find('e');
    int exponent = std::atoi(s.c_str() + e + 1);
    std::string m = s.substr(0, e);
    const size_t dot = m.find('.');
    if (dot != std::string::npos)
        m.erase(dot, 1);
    while (m.size() > 1 && m.back() == '0')
        m.pop_back();

    std::string out;
    const int n = static_cast<int>(m.size());
    if (exponent >= digits || exponent < -7) {
        out = m.substr(0, 1);
        if (n > 1)
            out += "." + m.substr(1);
        out += "e" + std::to_string(exponent);
    } else if (exponent < 0) {
        out = "0." + std::string(static_cast<size_t>(-exponent - 1), '0') + m;
    } else if (n <= exponent + 1) {
        out = m + std::string(static_cast<size_t>(exponent + 1 - n), '0');
    } else {
        out = m.substr(0, static_cast<size_t>(exponent + 1)) + "." + m.substr(static_cast<size_t>(exponent + 1));
    }
    return negative ? "-" + out : out;
}

bool nearestInteger(const Number &v, Number &integer)
{
    static const Number tolerance("1e-90");
    const Number r = v < 0 ? Number(ceil(v - Number(0.5))) : Number(floor(v + Number(0.5)));
    Number scale = abs(v);
    if (scale < 1)
        scale = 1;
    if (abs(v - r) > tolerance * scale)
        return false;
    integer = r;
    return true;
}

}   // namespace pcalc
