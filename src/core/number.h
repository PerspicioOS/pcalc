// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include <boost/multiprecision/cpp_dec_float.hpp>
#include <string>

// Motor matemático da PCalc (sem Qt e sem interface).
namespace pcalc {

// Decimal de 100 dígitos (Boost.Multiprecision, só cabeçalhos). Por ser decimal, 0,1 + 0,2 dá
// exatamente 0,3; os dígitos além dos 16 mostrados absorvem os arredondamentos intermediários.
using Number = boost::multiprecision::number<boost::multiprecision::cpp_dec_float<100>,
                                             boost::multiprecision::et_off>;

// Dígitos significativos mostrados ao usuário
constexpr int kDisplayDigits = 16;
// Faixa aceita: 10^-10000 a 10^10000
constexpr int kMaxExponent = 10000;

enum class Error {
    None,
    Incomplete,        // expressão vazia ou inacabada
    Syntax,
    DivisionByZero,
    NegativeRoot,      // raiz de índice par de número negativo
    LogDomain,         // logaritmo de zero ou de negativo
    InverseTrigDomain, // sin⁻¹ e cos⁻¹ fora de -1 a 1
    TangentUndefined,
    FactorialDomain,
    PowerDomain,       // base negativa com expoente fracionário
    AngleTooLarge,
    Overflow,
    Underflow,
    TooComplex,
    BelowAbsoluteZero,
};

struct Result {
    Error error = Error::None;
    Number value = 0;
    bool ok() const { return error == Error::None; }
};

// Texto "cru" (ponto decimal, sem milhares, expoente com "e"), como 1234.5 ou 1.5e20
bool parseNumber(const std::string &text, Number &out);
std::string toExactString(const Number &v);                             // para guardar e reutilizar
std::string toDisplayString(const Number &v, int digits = kDisplayDigits);  // arredondado, cru

// Verdadeiro se v é inteiro, tolerando o resíduo de contas como (1÷3)×3
bool nearestInteger(const Number &v, Number &integer);

}   // namespace pcalc
