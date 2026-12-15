#include <FunctionParser/Expression.h>
#include <memory>
#include <cmath>
#include <array>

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
            
            constexpr int8_t size = 32;
            std::array<double, size> local;
            std::unique_ptr<double[]> heap;
            double *stack = local.data();
            if(programDepth() > size){
                heap = std::make_unique<double[]>(programDepth());
                stack = heap.get();
            }
            auto resultado = Evaluador::evaluate(
                *pImpl->machine, x, heap.get());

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