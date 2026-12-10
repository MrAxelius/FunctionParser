#pragma once

#include <string>
#include <vector>
#include <memory>
#include <cstdint>

#include "Token.h"
#include "Opcode.h"

namespace Parser
{
    struct Program
    {
        std::vector<Opcode> program;
        std::size_t programDepth;
    };
    Program ShuntingYard(const std::vector<Token> &tokens);
};