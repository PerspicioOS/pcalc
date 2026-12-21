// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "core/evaluator.h"
#include "core/token.h"

#include <string>

namespace pcalc {

// Como escrever números para o usuário (vem da configuração regional do sistema)
struct NumberFormat {
    std::string decimal = ",";
    std::string group = ".";
    bool grouping = true;
};

// "1234.5" -> "1.234,5"; "1.5e20" -> "1,5×10²⁰"
std::string formatNumber(const std::string &raw, const NumberFormat &f);
// Para a área de transferência: sem separador de milhares, expoente com "e"
std::string formatPlain(const std::string &raw, const NumberFormat &f);
// Lê um número escrito com ou sem milhares, com vírgula ou ponto. Vazio se não for número.
std::string readNumber(const std::string &text, const NumberFormat &f);

// A expressão que está sendo digitada. Cada tecla passa por aqui e só entra se fizer sentido,
// então a expressão nunca fica com dois operadores seguidos, parêntese sobrando etc.
class Expression
{
public:
    const Tokens &tokens() const { return m_tokens; }
    bool empty() const { return m_tokens.empty(); }
    void clear() { m_tokens.clear(); }
    void trim() { m_tokens = complete(); }  // tira o que ficou pendente no fim

    bool digit(char d);
    bool decimalPoint();
    bool op(char o);                        // + - * / ^
    bool open();
    bool close();
    bool function(const std::string &name); // sin, cos, tan, asin, acos, atan, ln, log, log2, sqrt, cbrt
    bool constant(const std::string &name); // pi, e
    bool postfix(const std::string &name);  // %, !, 2
    bool nthRoot();                         // transforma o número digitado em índice: 4 -> ⁴√(
    bool negate();                          // inverte o sinal do último valor
    bool backspace();
    // Resultado ou número colado. exact guarda todos os dígitos.
    bool value(const std::string &raw, const std::string &exact = {});
    // Expressão colada. Se algo não for entendido, nada muda.
    bool paste(const std::string &text, const NumberFormat &f);

    // O que dá para calcular agora: sem operador ou parêntese pendente no fim
    Tokens complete() const;
    int openParens() const;
    bool usesAngles() const;
    std::string text(const NumberFormat &f, bool closed = false) const;

private:
    bool endsWithOperand() const;
    void multiplyIfNeeded();
    void protectSign();
    size_t lastOperandStart() const;
    bool full() const { return m_tokens.size() >= 400; }

    Tokens m_tokens;
};

}   // namespace pcalc
