// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "core/number.h"
#include "core/token.h"

namespace pcalc {

enum class AngleUnit { Degrees, Radians };

// Calcula a expressão respeitando parênteses e precedência:
//   ^ (da direita para a esquerda), %, !, ²  >  sinal  >  × ÷  >  + −
// Porcentagem: "200 + 10%" soma 10% de 200 (220); nos outros casos, 10% vale 0,1.
// Parênteses que faltarem no fim são fechados sozinhos.
Result evaluate(const Tokens &tokens, AngleUnit unit);

}   // namespace pcalc
