#pragma once

#include "Token.h"
#include <cstdint>

enum class OpcodeType
{
    NUMBER,
    VARIABLE,
    SIN,
    COS,
    TAN,
    NEG,
    POW,
    NRT,
    LOG,
    ADD,
    SUB,
    DIV,
    MULT
};

struct Opcode
{
    OpcodeType type;
    uint8_t arity;
    double value = 0.0;
};