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
            case OpcodeType::NUMBER:
                stack[sp++] = op.value;
                break;
            case OpcodeType::VARIABLE:
                stack[sp++] = x;
                break;
            case OpcodeType::SIN:
            {
                stack[sp - 1] = std::sin(stack[sp - 1]);
                break;
            }
            case OpcodeType::NEG:
            {
                stack[sp - 1] = -stack[sp - 1];
                break;
            }
            case OpcodeType::COS:
            {
                stack[sp - 1] = std::cos(stack[sp - 1]);
                break;
            }
            case OpcodeType::TAN:
            {
                stack[sp - 1] = std::tan(stack[sp - 1]);
                break;
            }
            case OpcodeType::POW:
            {
                --sp;
                stack[sp - 1] = std::pow(stack[sp - 1], stack[sp]);
                break;
            }
            case OpcodeType::NRT:
                --sp;
                stack[sp - 1] = (stack[sp - 1] < 0 || stack[sp] == 0)
                                    ? std::numeric_limits<double>::quiet_NaN()
                                    : std::pow(stack[sp - 1], 1.0 / stack[sp]);
                break;
            case OpcodeType::LOG:
                --sp;
                stack[sp - 1] = (stack[sp] == 0 || !std::isfinite(stack[sp]))
                                    ? std::numeric_limits<double>::quiet_NaN()
                                    : std::log(stack[sp - 1]) / std::log(stack[sp]);
                break;
            case OpcodeType::ADD:
            {
                --sp;
                stack[sp - 1] += stack[sp];
                break;
            }
            case OpcodeType::SUB:
            {
                --sp;
                stack[sp - 1] -= stack[sp];
                break;
            }
            case OpcodeType::DIV:
            {
                --sp;
                stack[sp - 1] /= stack[sp];
                break;
            }
            case OpcodeType::MULT:
            {
                --sp;
                stack[sp - 1] *= stack[sp];
                break;
            }
            default:
            {
                throw ErrorEnDesarrollo("This opcode cannot be a node");
            }
            }
        }
        return stack[0];
    }
}