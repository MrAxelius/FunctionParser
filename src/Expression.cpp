#include <FunctionParser/Expression.h>
#include <memory>
#include <cmath>

#include "Parser/ExpressionParser.h"
#include "Lexer/Lexer.h"
#include "Evaluador.h"
#include "Muestreo.h"

namespace FunctionParser
{
    inline namespace v1
    {
        struct Expression::Impl
        {
            std::unique_ptr<Parser::Program> machine;

            explicit Impl(Parser::Program program)
                : machine(std::make_unique<Parser::Program>(
                      std::move(program)))
            {
            }
        };

        Expression::Expression(const std::string &input)
        {
            auto tokens = Lexer::Tokenizar(input);
            auto machine = Parser::ShuntingYard(tokens);
            this->pImpl = std::make_unique<Impl>(
                std::move(machine));
        }
        Expression::~Expression() = default;
        Expression::Expression(Expression &&) noexcept = default;
        Expression &Expression::operator=(Expression &&) noexcept = default;

        std::optional<double> Expression::eval(double x) const
        {
            auto stack = std::make_unique<double[]>(
                pImpl->machine->programDepth);

            auto resultado = Evaluador::evaluate(
                *pImpl->machine, x, stack.get());

            if (!std::isfinite(resultado))
            {
                return std::nullopt;
            }

            return resultado;
        }
        std::optional<double> Expression::eval(
            double x,
            double *stack) const
        {
            auto resultado = Evaluador::evaluate(
                *pImpl->machine, x, stack);

            if (!std::isfinite(resultado))
                return std::nullopt;

            return resultado;
        }
        std::size_t Expression::programDepth() const noexcept
        {
            return pImpl->machine->programDepth;
        }

        std::vector<Point> Expression::evaluateFunction(const Range &rango) const
        {
            return Muestreo::muestrear(*pImpl->machine, rango);
        }
        Expression::operator bool() const noexcept
        {
            return this->pImpl != nullptr;
        }
    }
}