#pragma once

#include "Token.h"
#include "Excepciones.h"
#include "Parser/ExpressionParser.h"
#include "Opcode.h"

#include <cmath>
#include <memory>
#include <cassert>
#include <limits>
#include <cstddef>

namespace Evaluador
{
    // La invarianza es correcta en el algoritmo, que solo genera programas válidos, así que aquí no hay que revisar.

    inline double evaluate(const Parser::Program &program, double x, double *stack)
    {
        std::size_t sp = 0;
        for (const Opcode &op : program.program)
        {
            switch (op.type)
            {
            case TokenType::NUMERO:
                stack[sp++] = op.value;
                break;
            case TokenType::VARIABLE:
                stack[sp++] = x;
                break;
            case TokenType::SIN:
            {
                stack[sp - 1] = std::sin(stack[sp - 1]);
                break;
            }
            case TokenType::NEGACION:
            {
                stack[sp - 1] = -stack[sp - 1];
                break;
            }
            case TokenType::COS:
            {
                stack[sp - 1] = std::cos(stack[sp - 1]);
                break;
            }
            case TokenType::TAN:
            {
                stack[sp - 1] = std::tan(stack[sp - 1]);
                break;
            }
            case TokenType::POW:
            {
                --sp;
                stack[sp - 1] = std::pow(stack[sp - 1], stack[sp]);
                break;
            case TokenType::NRT:
                --sp;
                stack[sp - 1] = (stack[sp - 1] < 0 || stack[sp] == 0)
                                    ? std::numeric_limits<double>::quiet_NaN()
                                    : std::pow(stack[sp - 1], 1.0 / stack[sp]);
                break;
            case TokenType::LOG:
                --sp;
                stack[sp - 1] = (stack[sp] == 0 || !std::isfinite(stack[sp]))
                                    ? std::numeric_limits<double>::quiet_NaN()
                                    : std::log(stack[sp - 1]) / std::log(stack[sp]);
                break;
            case TokenType::ADD:
            {
                --sp;
                stack[sp - 1] += stack[sp];
                break;
            }
            case TokenType::SUB:
            {
                --sp;
                stack[sp - 1] -= stack[sp];
                break;
            }
            case TokenType::DIVIDE:
            {
                --sp;
                stack[sp - 1] /= stack[sp];
                break;
            }

            case TokenType::MULT:
            {
                --sp;
                stack[sp - 1] *= stack[sp];
                break;
            }
            case TokenType::ABRE_PARENTESIS:
            case TokenType::CIERRA_PARENTESIS:
            case TokenType::COMA:
                throw ErrorEnDesarrollo("This opcode cannot be a node");
            }
            }
            return stack[0];
        }
    }
}