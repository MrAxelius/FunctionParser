#include <catch2/catch_test_macros.hpp>
#include <numbers>

#include "Lexer/Lexer.h"
#include "Parser/ExpressionParser.h"

TEST_CASE("Prueba de los parentesis")
{
    auto tokens = Lexer::Tokenizar("pi + (e - 1)");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE(program.program.size() == 5);

    CHECK(program.program[0].type == OpcodeType::NUMBER);
    CHECK(program.program[0].value == std::numbers::pi);

    CHECK(program.program[1].type == OpcodeType::NUMBER);
    CHECK(program.program[1].value == std::numbers::e);

    CHECK(program.program[2].type == OpcodeType::NUMBER);
    CHECK(program.program[2].value == 1);

    CHECK(program.program[3].type == OpcodeType::SUB);
    CHECK(program.program[4].type == OpcodeType::ADD);
}

TEST_CASE("Precedencia sin parentesis")
{
    auto tokens = Lexer::Tokenizar("3 + 4 * 2");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE(program.program.size() == 5);

    CHECK(program.program[0].value == 3);
    CHECK(program.program[1].value == 4);
    CHECK(program.program[2].value == 2);
    CHECK(program.program[3].type == OpcodeType::MULT);
    CHECK(program.program[4].type == OpcodeType::ADD);
}

TEST_CASE("Test funciones 2 argumentos")
{
    auto tokens = Lexer::Tokenizar("pow(2, 3)");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE(program.program.size() == 3);

    CHECK(program.program[0].value == 2);
    CHECK(program.program[1].value == 3);
    CHECK(program.program[2].type == OpcodeType::POW);
}

TEST_CASE("Test funcion 1 argumento")
{
    auto tokens = Lexer::Tokenizar("sin(pi)");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE(program.program.size() == 2);

    CHECK(program.program[0].value == std::numbers::pi);
    CHECK(program.program[1].type == OpcodeType::SIN);
}

TEST_CASE("Funciones anidadas")
{
    auto tokens = Lexer::Tokenizar("sin(log(e, 4))");
    auto program = Parser::ShuntingYard(tokens);

    REQUIRE(program.program.size() == 4);

    CHECK(program.program[0].value == std::numbers::e);
    CHECK(program.program[1].value == 4);
    CHECK(program.program[2].type == OpcodeType::LOG);
    CHECK(program.program[3].type == OpcodeType::SIN);
}

TEST_CASE("Comprobar la desapilacion dinamica")
{
    auto tokens = Lexer::Tokenizar("2 sin 4");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Seno con solo negacion")
{
    auto tokens = Lexer::Tokenizar("sin(-)");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Funcion sin parentesis ")
{
    auto tokens = Lexer::Tokenizar("4 pow(,6)");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Funcion con numeros y parentesis incorrectos")
{
    auto tokens = Lexer::Tokenizar("2 sin()");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Funcion solo con parentesis")
{
    auto tokens = Lexer::Tokenizar("sin()");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Numero y operador sueltos")
{
    auto tokens = Lexer::Tokenizar("2 +");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Parentesis abiertos")
{
    auto tokens = Lexer::Tokenizar("( 2 + 4");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Funcion suelta")
{
    auto tokens = Lexer::Tokenizar("sin");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Funcion suelta con parentesis abierto")
{
    auto tokens = Lexer::Tokenizar("sin(");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Consecucion de operandos")
{
    auto tokens = Lexer::Tokenizar("2 3");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}

TEST_CASE("Aridad y parentesis")
{
    auto tokens = Lexer::Tokenizar("pow((2 ,3))");
    REQUIRE_THROWS(Parser::ShuntingYard(tokens));
}