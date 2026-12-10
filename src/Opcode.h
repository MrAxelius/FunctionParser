#pragma once

#include "Token.h"

struct OPcode
{
    TokenType type;
    uint8_t arity;
    double value = 0.0;
};