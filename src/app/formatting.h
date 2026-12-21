// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include "core/expression.h"

#include <QCoreApplication>
#include <QString>

// Formato dos números conforme a configuração regional do sistema e a preferência de milhares
pcalc::NumberFormat numberFormat();
// Mensagem para o usuário, em linguagem do dia a dia
QString errorMessage(pcalc::Error e);
