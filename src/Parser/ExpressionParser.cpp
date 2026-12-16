#include "ExpressionParser.h"
#include "Token.h"
#include "Opcode.h"
#include "Excepciones.h"

#include <string>
#include <vector>
#include <memory>
#include <stack>
#include <algorithm>
#include <cstdint>

namespace
{
    struct Output
    {
        std::vector<Opcode> opcodes;
        std::size_t depth = 0;
        std::size_t maxDepth = 0;
    };
    Opcode createOPcode(const Token &token)
    {
        switch (token.tipo)
        {
        case TokenType::NUMERO:
            return {OpcodeType::NUMBER, 0, token.getValorNumerico()};
        case TokenType::VARIABLE:
            return {OpcodeType::VARIABLE, 0};
        case TokenType::SIN:
            return {OpcodeType::SIN, 1};
        case TokenType::COS:
            return {OpcodeType::COS, 1};
        case TokenType::TAN:
            return {OpcodeType::TAN, 1};
        case TokenType::NEGACION:
            return {OpcodeType::NEG, 1};
        case TokenType::POW:
            return {OpcodeType::POW, 2};
        case TokenType::NRT:
            return {OpcodeType::NRT, 2};
        case TokenType::LOG:
            return {OpcodeType::LOG, 2};
        case TokenType::ADD:
            return {OpcodeType::ADD, 2};
        case TokenType::SUB:
            return {OpcodeType::SUB, 2};
        case TokenType::MULT:
            return {OpcodeType::MULT, 2};
        case TokenType::DIVIDE:
            return {OpcodeType::DIV, 2};
        default:
            throw ErrorDeFormato("This token type is incorrect", token.posicion);
        }
    }
    void emitOperator(std::stack<Token> &pilaOperadores,
                      Output &output)
    {
        auto popped = pilaOperadores.top();
        pilaOperadores.pop();
        Opcode opcode = createOPcode(popped);
        if (output.depth < opcode.arity)
        {
            throw ErrorLexico("Incorrect formatting on the expression", popped.posicion);
        }
        output.depth = output.depth - opcode.arity + 1;
        output.opcodes.push_back(opcode);
    }
    void emitOperand(const Token &token, Output &output)
    {
        output.opcodes.push_back(createOPcode(token));
        ++output.depth;
        output.maxDepth = std::max(output.maxDepth, output.depth);
    }

    int prioridad(const Token &token)
    {
        switch (token.tipo)
        {
        case TokenType::ADD: // +
            return 1;
        case TokenType::SUB: // -
            return 1;
        case TokenType::MULT: // *
            return 2;
        case TokenType::DIVIDE: // /
            return 2;
        case TokenType::NEGACION:
            return 3;
        default:
            throw ErrorDeFormato("There's been a problem with the expression", token.posicion);
        }
    }

    bool esFuncion(const Token &token)
    {
        if (token.tipo >= TokenType::POW && token.tipo <= TokenType::LOG)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    enum class Estado
    {
        ESPERA_OPERANDO,
        ESPERA_OPERADOR,
        ESPERA_APERTURA
    };
    enum class Categoria
    {
        OPERANDO,
        OPERADOR,
        APERTURA
    };

    Categoria categoriaToken(const Token &token)
    {
        switch (token.tipo)
        {
        case TokenType::NUMERO:
        case TokenType::VARIABLE:
        case TokenType::SIN:
        case TokenType::COS:
        case TokenType::TAN:
        case TokenType::LOG:
        case TokenType::POW:
        case TokenType::NRT:
            return Categoria::OPERANDO;

        case TokenType::ADD:
        case TokenType::SUB:
        case TokenType::DIVIDE:
        case TokenType::MULT:
        case TokenType::COMA:
        case TokenType::CIERRA_PARENTESIS:
            return Categoria::OPERADOR;

        case TokenType::ABRE_PARENTESIS:
            return Categoria::APERTURA;

        case TokenType::NEGACION:
            // Change if NEGACION can be sent, rn is created later, so cannot exist here
            throw ErrorEnDesarrollo("This is not an expected Token");
        }
        throw ErrorEnDesarrollo("This is not an expected Token");
    }
    void comprobarCategoriaToken(Estado estadoEsperado, Categoria categoriaEntrada, size_t posicion)
    {
        if (estadoEsperado == Estado::ESPERA_APERTURA && categoriaEntrada != Categoria::APERTURA)
        {
            throw ErrorDeFormato("Expected an '('", posicion);
        }
        if (estadoEsperado == Estado::ESPERA_OPERADOR && categoriaEntrada != Categoria::OPERADOR)
        {
            throw ErrorDeFormato("Expected an operator", posicion);
        }
        if (estadoEsperado == Estado::ESPERA_OPERANDO && categoriaEntrada == Categoria::OPERADOR) // Must allow '('
        {
            throw ErrorDeFormato("Expected an operand", posicion);
        }
    }
}

namespace Parser
{
    Program ShuntingYard(const std::vector<Token> &tokens)
    {
        constexpr uint32_t depthLimit = 512;
        Output output;
        output.opcodes.reserve(tokens.size());
        std::stack<Token> pilaOperadores;
        std::stack<int> pilaComas;
        std::stack<bool> pilaEsFuncion;

        Estado estadoEsperado = Estado::ESPERA_OPERANDO;
        Categoria categoria;
        uint32_t nesting = 0;

        if (tokens.empty())
        {
            throw ErrorDeFormato("The expression is empty", 0);
        }
        for (const auto &elemento : tokens)
        {
            categoria = categoriaToken(elemento);
            if (estadoEsperado != Estado::ESPERA_OPERANDO || elemento.tipo != TokenType::SUB)
            {
                comprobarCategoriaToken(estadoEsperado, categoria, elemento.posicion);
            }

            if (elemento.tipo == TokenType::ABRE_PARENTESIS)
            {
                bool esLlamada = !pilaOperadores.empty() && esFuncion(pilaOperadores.top());
                pilaEsFuncion.push(esLlamada);
                if (esLlamada)
                    pilaComas.push(1);
                pilaOperadores.push(elemento);

                if (++nesting > depthLimit)
                {
                    throw ErrorDeFormato("Nested operation limit reached, capped at 512", elemento.posicion);
                }
                estadoEsperado = Estado::ESPERA_OPERANDO;
            }
            else if (elemento.tipo == TokenType::CIERRA_PARENTESIS)
            {
                if (nesting == 0)
                {
                    throw ErrorParentesis("Parenthesis closed without opening", elemento.posicion);
                }
                --nesting;
                while (!pilaOperadores.empty() && pilaOperadores.top().tipo != TokenType::ABRE_PARENTESIS)
                {
                    emitOperator(pilaOperadores, output);
                }
                estadoEsperado = Estado::ESPERA_OPERADOR;
                // Eliminar el paréntesis de apertura
                if (pilaOperadores.empty())
                    throw ErrorParentesis("Open parenthesis has nowhere to close", elemento.posicion);
                pilaOperadores.pop();
                bool eraLlamada = pilaEsFuncion.top();
                pilaEsFuncion.pop();

                if (eraLlamada)
                {
                    if (!pilaOperadores.empty() && esFuncion(pilaOperadores.top()))
                    {
                        estadoEsperado = Estado::ESPERA_OPERADOR;
                        if (pilaComas.empty())
                        {
                            throw ErrorDeFormato("Too few arguments to call the function", pilaOperadores.top().posicion);
                        }
                        auto contador = pilaComas.top();
                        pilaComas.pop();
                        if (!pilaOperadores.empty() && contador != createOPcode(pilaOperadores.top()).arity)
                        {
                            throw ErrorDeFormato("The function does not have the expected parameters", pilaOperadores.top().posicion);
                        }
                        emitOperator(pilaOperadores, output);
                    }
                }
            }
            else if (elemento.tipo >= TokenType::POW && elemento.tipo <= TokenType::LOG)
            {
                pilaOperadores.push(elemento);
                estadoEsperado = Estado::ESPERA_APERTURA;
            }
            else if (elemento.tipo == TokenType::COMA)
            {
                estadoEsperado = Estado::ESPERA_OPERANDO;
                if (pilaOperadores.empty())
                {
                    throw ErrorDeFormato("There is a misplaced comma", elemento.posicion);
                }
                if (pilaEsFuncion.empty() || !pilaEsFuncion.top())
                    throw ErrorDeFormato("Unexpected comma outside a function call", elemento.posicion);

                while (!pilaOperadores.empty() && pilaOperadores.top().tipo != TokenType::ABRE_PARENTESIS)
                {
                    emitOperator(pilaOperadores, output);
                }
                if (pilaComas.empty())
                {
                    throw ErrorDeFormato("Unexpected comma on the expression", elemento.posicion);
                }
                pilaComas.top() += 1;
            }
            else if (elemento.tipo == TokenType::SUB && estadoEsperado == Estado::ESPERA_OPERANDO)
            {
                Token tokenSub(TokenType::NEGACION, elemento.posicion);
                pilaOperadores.push(tokenSub);
                estadoEsperado = Estado::ESPERA_OPERANDO;
            }
            else if (elemento.tipo >= TokenType::ADD && elemento.tipo <= TokenType::DIVIDE) // Esto son los operadores
            {
                estadoEsperado = Estado::ESPERA_OPERANDO;
                while (!pilaOperadores.empty() && pilaOperadores.top().tipo != TokenType::ABRE_PARENTESIS && prioridad(pilaOperadores.top()) >= prioridad(elemento))
                {
                    emitOperator(pilaOperadores, output);
                }
                pilaOperadores.push(elemento);
            }
            else
            {
                emitOperand(elemento, output);
                estadoEsperado = Estado::ESPERA_OPERADOR;
            }
        }
        if (estadoEsperado != Estado::ESPERA_OPERADOR)
        {
            throw ErrorDeFormato("The expression is not complete.", tokens.back().posicion);
        }
        // Empty the stack
        while (!pilaOperadores.empty())
        {
            if (pilaOperadores.top().tipo == TokenType::ABRE_PARENTESIS)
                throw ErrorParentesis("There is an open parenthesis", pilaOperadores.top().posicion);
            emitOperator(pilaOperadores, output);
        }
        if (output.depth == 0)
        {
            throw ErrorDeOperandos("Missing operands", 0);
        }
        if (output.depth > 1)
        {
            throw ErrorDeOperandos("Too many operands", tokens.back().posicion);
        }
        return Program{std::move(output.opcodes), output.maxDepth};
    }
}