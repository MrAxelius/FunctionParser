#pragma once

#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <stack>

#include "Token.h"
#include "Opcode.h"

namespace Parser
{
    struct Program
    {
        std::vector<OPcode> program;
        int programDepth;
    };
    Program ShuntingYard(const std::vector<Token> &tokens);
};