// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "core/number.h"

#include <string>
#include <vector>

// Conversão de unidades, sem internet: os fatores são definições fixas.
namespace pcalc {

struct Unit {
    const char *id;
    const char *name;
    const char *symbol;
    const char *numerator;      // vazio na temperatura, que tem fórmula própria
    const char *divisor;
};

struct UnitCategory {
    const char *id;
    const char *name;
    const char *defaultFrom;
    const char *defaultTo;
    std::vector<Unit> units;
};

const std::vector<UnitCategory> &unitCategories();
const UnitCategory *findCategory(const std::string &id);
Result convert(const std::string &category, const std::string &from, const std::string &to, const Number &value);

}   // namespace pcalc
