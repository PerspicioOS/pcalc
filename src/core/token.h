// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include <string>
#include <vector>

namespace pcalc {

enum class TokenType {
    Number,     // text = dígitos crus ("12.5"); exact = valor completo, se veio de um resultado
    Operator,   // text = "+", "-", "*", "/", "^"
    Minus,      // sinal de menos na frente de um valor
    Open,
    Close,
    Function,   // text = nome; já inclui o "(" de abertura. "root" usa index
    Constant,   // text = "pi" ou "e"
    Postfix,    // text = "%", "!", "2" (ao quadrado)
};

struct Token {
    TokenType type;
    std::string text;
    std::string exact;
    int index = 0;      // índice da raiz (ⁿ√)
};

using Tokens = std::vector<Token>;

}   // namespace pcalc
