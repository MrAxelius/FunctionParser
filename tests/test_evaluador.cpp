
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <memory>

#include "Lexer/Lexer.h"
#include "Parser/ExpressionParser.h"
#include "Evaluador.h"

TEST_CASE("Evaluacion con potencia")
{
    auto tokens = Lexer::Tokenizar("pow(2, 3)");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 0, stack.get());

    REQUIRE(valor == 8);
}

TEST_CASE("Evaluacion logaritmica")
{
    auto tokens = Lexer::Tokenizar("log(8, 2)");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 0, stack.get());

    REQUIRE(valor == Catch::Approx(3));
}

TEST_CASE("Evaluacion aritmetica con precedencia")
{
    auto tokens = Lexer::Tokenizar("2 + 3 * 4");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 0, stack.get());

    REQUIRE(valor == 14);
}

TEST_CASE("Evaluacion aritmetica con variable")
{
    auto tokens = Lexer::Tokenizar("pow(x, 2)");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == 25);
}

TEST_CASE("Negacion de valores")
{
    auto tokens = Lexer::Tokenizar("-5");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == -5);
}

TEST_CASE("Doble negacion de valores")
{
    auto tokens = Lexer::Tokenizar("- -5");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == 5);
}

TEST_CASE("Multiplicar por negativo")
{
    auto tokens = Lexer::Tokenizar("3 * -5");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == -15);
}

TEST_CASE("La resta no esta rota")
{
    auto tokens = Lexer::Tokenizar("3 - 2 - 1");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == 0);
}

TEST_CASE("Multiplicacion y negacion")
{
    auto tokens = Lexer::Tokenizar("-x * x");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == -25);
}

TEST_CASE("Seno negativo")
{
    auto tokens = Lexer::Tokenizar("sin(-x)");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 2.0, stack.get());

    REQUIRE(valor == Catch::Approx(-0.909297));
}

TEST_CASE("Resta con negacion")
{
    auto tokens = Lexer::Tokenizar("3 - -2");
    auto program = Parser::ShuntingYard(tokens);

    auto stack = std::make_unique<double[]>(program.programDepth);
    auto valor = Evaluador::evaluate(program, 5.0, stack.get());

    REQUIRE(valor == 5);
}
