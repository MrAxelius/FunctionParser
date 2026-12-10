#pragma once

#include <string>
#include <vector>
#include <memory>

#include "Token.h"
#include "Opcode.h"

namespace Parser
{
    struct Program
    {
        std::vector<Opcode> program;
        int programDepth;
    };
    Program ShuntingYard(const std::vector<Token> &tokens);
};