
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cmath>

#include <FunctionParser/Range.h>

#include "Lexer/Lexer.h"
#include "Parser/ExpressionParser.h"
#include "Muestreo.h"

TEST_CASE("Prueba de tamanno")
{
    FunctionParser::Range rango{0, 10, 5};

    auto tokens = Lexer::Tokenizar("log(8, x)");
    auto program = Parser::ShuntingYard(tokens);

    auto resultado = Muestreo::muestrear(program, rango);

    CHECK(resultado.size() == 6);
}

TEST_CASE("Prueba NaN")
{
    FunctionParser::Range rango{-2.0, 2.0, 4};

    auto tokens = Lexer::Tokenizar("1 / x");
    auto program = Parser::ShuntingYard(tokens);

    auto resultado = Muestreo::muestrear(program, rango);

    REQUIRE(resultado.size() == 5);

    CHECK(std::isfinite(resultado.at(0).y));
    CHECK(resultado.at(1).y == Catch::Approx(-1.0));
    CHECK(!std::isfinite(resultado.at(2).y));
    CHECK(resultado.at(3).y == Catch::Approx(1.0));
    CHECK(std::isfinite(resultado.at(4).y));
}

TEST_CASE("Extremos")
{
    FunctionParser::Range rango{0, 10, 5};

    auto tokens = Lexer::Tokenizar("x + 1");
    auto program = Parser::ShuntingYard(tokens);

    auto resultado = Muestreo::muestrear(program, rango);

    REQUIRE(resultado.size() == 6);

    CHECK(resultado.at(0).x == Catch::Approx(0.0));
    CHECK(resultado.at(5).x == Catch::Approx(10.0));
}

TEST_CASE("Pasos = 0")
{
    FunctionParser::Range rango{0, 5, 0};

    auto tokens = Lexer::Tokenizar("x + 1");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE_THROWS_AS(
        Muestreo::muestrear(program, rango),
        FunctionParser::RangeError
    );
}

TEST_CASE("min > max")
{
    FunctionParser::Range rango{5, 2, 6};

    auto tokens = Lexer::Tokenizar("x + 1");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE_THROWS_AS(
        Muestreo::muestrear(program, rango),
        FunctionParser::RangeError
    );
}

TEST_CASE("min == max")
{
    FunctionParser::Range rango{5, 5, 2};

    auto tokens = Lexer::Tokenizar("x + 1");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE_THROWS_AS(
        Muestreo::muestrear(program, rango),
        FunctionParser::RangeError
    );
}
