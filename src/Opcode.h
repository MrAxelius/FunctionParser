#pragma once

#include "Token.h"
#include <cstdint>

struct Opcode
{
    TokenType type;
    uint8_t arity;
    double value = 0.0;
};