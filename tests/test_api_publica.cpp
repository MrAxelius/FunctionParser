
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <FunctionParser/FunctionParser.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
    std::string entreParentesis(std::size_t niveles)
    {
        return std::string(niveles, '(') + "x" + std::string(niveles, ')');
    }

    std::string conTokens(std::size_t tokens)
    {
        std::string texto;
        std::size_t restantes = tokens;

        if (tokens % 2 == 0)
        {
            texto = "-x";
            restantes -= 2;
        }
        else
        {
            texto = "x";
            restantes -= 1;
        }

        for (std::size_t i = 0; i < restantes / 2; ++i)
            texto += "+x";

        return texto;
    }

    std::string anidadaADerecha(std::size_t operandos)
    {
        std::string texto;

        for (std::size_t i = 1; i < operandos; ++i)
            texto += "1+(";

        texto += "1";
        texto += std::string(operandos - 1, ')');

        return texto;
    }
}

//---------CONSTRUCCION Y ANALISIS DE EXPRESIONES---------

TEST_CASE("Espacios en blanco entre tokens")
{
    FunctionParser::Expression expresion("\t 1 +\n  2 \r\n* x ");

    const auto valor = expresion.eval(3.0);

    REQUIRE(valor.has_value());
    CHECK(*valor == 7.0);
}

TEST_CASE("Literal numerico fuera de rango")
{
    const std::string enorme(400, '9');

    try
    {
        FunctionParser::Expression expresion(enorme);
        FAIL("No ha habido ningun throw");
    }
    catch (const FunctionParser::ExpressionError &e)
    {
        CHECK(e.position == 0);
    }
}

TEST_CASE("Posiciones de error")
{
    struct Caso
    {
        const char *texto;
        std::size_t posicion;
    };

    const Caso casos[] = {
        {"y + 1", 0},
        {"X", 0},
        {"2x", 1},
        {"x)", 1},
        {"(x", 0},
        {"sin x", 4},
        {"(-)", 2},
        {"1.2.3", 3},
    };

    for (const auto &caso : casos)
    {
        INFO("expresion: " << caso.texto);

        try
        {
            FunctionParser::Expression expresion(caso.texto);
            FAIL("No ha habido ningun throw");
        }
        catch (const FunctionParser::ExpressionError &e)
        {
            CHECK(e.position == caso.posicion);
        }
    }
}

TEST_CASE("Funciones con numero de argumentos incorrecto")
{
    const char *textos[] = {
        "sin()",
        "sin(1, 2)",
        "pow(2)",
        "pow(1, 2, 3)",
        "log(1)",
        "nrt(1, 2, 3)"
    };

    for (const char *texto : textos)
    {
        INFO("expresion: " << texto);
        CHECK_THROWS_AS(
            FunctionParser::Expression(texto),
            FunctionParser::ExpressionError
        );
    }
}

TEST_CASE("Limite de anidamiento de parentesis")
{
    FunctionParser::Expression enElLimite(entreParentesis(512));

    const auto valor = enElLimite.eval(3.0);

    REQUIRE(valor.has_value());
    CHECK(*valor == 3.0);

    CHECK_THROWS_AS(
        FunctionParser::Expression(entreParentesis(513)),
        FunctionParser::ExpressionError
    );
}

TEST_CASE("Limite de tokens")
{
    FunctionParser::Expression enElLimite(conTokens(9000));

    const auto valor = enElLimite.eval(1.0);

    REQUIRE(valor.has_value());
    CHECK(*valor == 4498.0);

    CHECK_THROWS_AS(
        FunctionParser::Expression(conTokens(9001)),
        FunctionParser::ExpressionError
    );
}

//---------EVALUACION DE EXPRESIONES---------

TEST_CASE("Valores conocidos de funciones y constantes")
{
    using Catch::Approx;

    auto evaluar = [](const char *texto)
    {
        FunctionParser::Expression expresion(texto);
        const auto valor = expresion.eval(0.0);

        REQUIRE(valor.has_value());
        return *valor;
    };

    CHECK(evaluar("pow(2, 10)") == 1024.0);
    CHECK(evaluar("sin(0)") == 0.0);
    CHECK(evaluar("cos(0)") == 1.0);
    CHECK(evaluar("tan(0)") == 0.0);
    CHECK(evaluar("log(8, 2)") == Approx(3.0));
    CHECK(evaluar("nrt(27, 3)") == Approx(3.0));
    CHECK(evaluar("pi") == Approx(3.14159265358979323846));
    CHECK(evaluar("e") == Approx(2.71828182845904523536));
}

TEST_CASE("Operadores unarios")
{
    struct Caso
    {
        const char *texto;
        double x;
        double esperado;
    };

    const Caso casos[] = {
        {"-x*x", 3.0, -9.0},
        {"2*-x", 3.0, -6.0},
        {"--x", 3.0, 3.0},
        {"x - - - x", 1.0, 0.0},
        {"-(1+2)", 0.0, -3.0},
    };

    for (const auto &caso : casos)
    {
        INFO("expresion: " << caso.texto);

        FunctionParser::Expression expresion(caso.texto);
        const auto valor = expresion.eval(caso.x);

        REQUIRE(valor.has_value());
        CHECK(*valor == caso.esperado);
    }
}

TEST_CASE("Un infinito intermedio puede dar un resultado finito")
{
    FunctionParser::Expression expresion("1/(x*x)");

    const auto valor = expresion.eval(1e200);

    REQUIRE(valor.has_value());
    CHECK(*valor == 0.0);
}

//---------PROFUNDIDAD DEL PROGRAMA---------

TEST_CASE("programDepth de expresiones conocidas")
{
    struct Caso
    {
        const char *texto;
        std::size_t profundidad;
    };

    const Caso casos[] = {
        {"x", 1},
        {"sin(x)", 1},
        {"x*x", 2},
        {"pow(x, 2)", 2},
        {"1+2+3", 2},
        {"1+(2+3)", 3},
    };

    for (const auto &caso : casos)
    {
        INFO("expresion: " << caso.texto);

        FunctionParser::Expression expresion(caso.texto);
        CHECK(expresion.programDepth() == caso.profundidad);
    }
}

TEST_CASE("Expresiones profundas dan el mismo resultado con y sin workspace")
{
    const std::size_t profundidades[] = {
        1, 2, 31, 32, 33, 34, 64, 200
    };

    for (std::size_t n : profundidades)
    {
        INFO("profundidad: " << n);

        FunctionParser::Expression expresion(anidadaADerecha(n));

        REQUIRE(expresion.programDepth() == n);

        const auto a = expresion.eval(0.0);

        REQUIRE(a.has_value());
        CHECK(*a == static_cast<double>(n));

        std::vector<double> pila(expresion.programDepth());

        const auto b = expresion.eval(0.0, pila.data());

        REQUIRE(b.has_value());
        CHECK(*b == static_cast<double>(n));
    }
}

//---------EVALUACION CON WORKSPACE---------

TEST_CASE("eval con workspace equivale a eval sin workspace")
{
    const char *textos[] = {
        "x*x",
        "sin(x)+cos(x)",
        "1/x",
        "nrt(x, 2)",
        "log(x, 2)",
        "pow(10, 400)"
    };

    const double valores[] = {
        -2.0, -0.5, 0.0, 0.5, 2.0, 10.0
    };

    for (const char *texto : textos)
    {
        INFO("expresion: " << texto);

        FunctionParser::Expression expresion(texto);
        std::vector<double> pila(expresion.programDepth());

        for (double x : valores)
        {
            INFO("x = " << x);

            const auto sinWorkspace = expresion.eval(x);
            const auto conWorkspace = expresion.eval(x, pila.data());

            REQUIRE(sinWorkspace.has_value() == conWorkspace.has_value());

            if (sinWorkspace)
                CHECK(*sinWorkspace == *conWorkspace);
        }
    }
}

TEST_CASE("El workspace se puede reutilizar entre llamadas")
{
    FunctionParser::Expression expresion("x*x+1");

    std::vector<double> pila(expresion.programDepth());

    for (int i = 0; i < 10; ++i)
    {
        const double x = static_cast<double>(i);
        const auto valor = expresion.eval(x, pila.data());

        REQUIRE(valor.has_value());
        CHECK(*valor == x * x + 1.0);
    }
}

TEST_CASE("eval con workspace devuelve vacio ante errores de dominio")
{
    FunctionParser::Expression expresion("1/x");

    std::vector<double> pila(expresion.programDepth());

    CHECK_FALSE(expresion.eval(0.0, pila.data()).has_value());

    const auto valor = expresion.eval(4.0, pila.data());

    REQUIRE(valor.has_value());
    CHECK(*valor == 0.25);
}

//---------EVALUACION DE RANGOS---------

TEST_CASE("Rangos no validos")
{
    FunctionParser::Expression expresion("x");

    const double infinito = std::numeric_limits<double>::infinity();
    const double noNumero = std::numeric_limits<double>::quiet_NaN();

    CHECK_THROWS_AS(
        expresion.evaluateFunction(FunctionParser::Range{noNumero, 1.0, 10}),
        FunctionParser::RangeError
    );

    CHECK_THROWS_AS(
        expresion.evaluateFunction(FunctionParser::Range{0.0, noNumero, 10}),
        FunctionParser::RangeError
    );

    CHECK_THROWS_AS(
        expresion.evaluateFunction(FunctionParser::Range{-infinito, 1.0, 10}),
        FunctionParser::RangeError
    );

    CHECK_THROWS_AS(
        expresion.evaluateFunction(FunctionParser::Range{0.0, infinito, 10}),
        FunctionParser::RangeError
    );

    CHECK_THROWS_AS(
        expresion.evaluateFunction(FunctionParser::Range{1.0, 1.0, 10}),
        FunctionParser::RangeError
    );
}

TEST_CASE("Rango invertido")
{
    FunctionParser::Expression expresion("x*x");

    REQUIRE_THROWS_AS(
        expresion.evaluateFunction(FunctionParser::Range{1.0, -1.0, 10}),
        FunctionParser::RangeError
    );
}

TEST_CASE("Rango minimo de un paso")
{
    FunctionParser::Expression expresion("x");

    const auto puntos = expresion.evaluateFunction(
        FunctionParser::Range{0.0, 1.0, 1}
    );

    REQUIRE(puntos.size() == 2);

    CHECK(puntos[0].x == 0.0);
    CHECK(puntos[0].y == 0.0);

    CHECK(puntos[1].x == 1.0);
    CHECK(puntos[1].y == 1.0);
}

TEST_CASE("evaluateFunction conserva los infinitos con su signo")
{
    FunctionParser::Expression positiva("1/x");
    FunctionParser::Expression negativa("-1/x");

    const FunctionParser::Range rango{-1.0, 1.0, 2};

    const auto arriba = positiva.evaluateFunction(rango);
    const auto abajo = negativa.evaluateFunction(rango);

    REQUIRE(arriba.size() == 3);
    REQUIRE(abajo.size() == 3);

    CHECK(std::isinf(arriba[1].y));
    CHECK(arriba[1].y > 0);

    CHECK(std::isinf(abajo[1].y));
    CHECK(abajo[1].y < 0);
}

TEST_CASE("evaluateFunction conserva NaN")
{
    FunctionParser::Expression expresion("nrt(x, 2)");

    const auto puntos = expresion.evaluateFunction(
        FunctionParser::Range{-1.0, 1.0, 2}
    );

    REQUIRE(puntos.size() == 3);

    CHECK(std::isnan(puntos[0].y));
    CHECK(puntos[1].y == 0.0);
    CHECK(puntos[2].y == 1.0);
}

TEST_CASE("evaluateFunction y eval son consistentes punto a punto")
{
    FunctionParser::Expression expresion("1/x");

    const auto puntos = expresion.evaluateFunction(
        FunctionParser::Range{-2.0, 2.0, 8}
    );

    REQUIRE(puntos.size() == 9);

    for (const auto &punto : puntos)
    {
        INFO("x = " << punto.x);

        const auto valor = expresion.eval(punto.x);

        if (std::isfinite(punto.y))
        {
            REQUIRE(valor.has_value());
            CHECK(*valor == punto.y);
        }
        else
        {
            CHECK_FALSE(valor.has_value());
        }
    }
}

//---------SEMANTICA Y MOVIMIENTOS---------

TEST_CASE("Contrato de tipos de Expression")
{
    using Expresion = FunctionParser::Expression;

    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<Expresion>);
    STATIC_REQUIRE(std::is_nothrow_move_assignable_v<Expresion>);

    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<Expresion>);
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<Expresion>);

    STATIC_REQUIRE(noexcept(
        std::declval<const Expresion &>().programDepth()
    ));
}

TEST_CASE("Tras mover, el destino evalua correctamente")
{
    FunctionParser::Expression origen("x+1");
    FunctionParser::Expression destino = std::move(origen);

    const auto valor = destino.eval(1.0);

    REQUIRE(valor.has_value());
    CHECK(*valor == 2.0);
}

TEST_CASE("Tras asignar por movimiento, el destino evalua la expresion nueva")
{
    FunctionParser::Expression origen("x*10");
    FunctionParser::Expression destino("x+1");

    destino = std::move(origen);

    const auto valor = destino.eval(3.0);

    REQUIRE(valor.has_value());
    CHECK(*valor == 30.0);
}

//---------VERSIONADO---------

TEST_CASE("Las macros de version son coherentes entre si")
{
    const std::string esperada =
        std::to_string(FUNCTIONPARSER_VERSION_MAJOR) + "." +
        std::to_string(FUNCTIONPARSER_VERSION_MINOR) + "." +
        std::to_string(FUNCTIONPARSER_VERSION_PATCH);

    CHECK(std::string(FUNCTIONPARSER_VERSION_STRING) == esperada);
}

TEST_CASE("Los espacios en blanco no cuentan como token en el limite")
{
    // Exactamente 9000 tokens mas espacios, saltos de linea o tabuladores
    // al principio o al final: sigue siendo una expresion de 9000 tokens.
    const std::string base = conTokens(9000);
    const std::string variantes[] = {
        base + " ",
        base + "\n",
        base + "   \t\r\n",
        "  " + base,
        "\n" + base + " \n",
    };

    for (const auto &texto : variantes)
    {
        FunctionParser::Expression expresion(texto);
        const auto valor = expresion.eval(1.0); // -1 + 4499
        REQUIRE(valor.has_value());
        CHECK(*valor == 4498.0);
    }
}

TEST_CASE("El limite de tokens sigue aplicandose tras los espacios")
{
    // El token 9001 se rechaza aunque vaya precedido de espacios, y el error
    // apunta a ese token, no al primer espacio.
    const std::string base = conTokens(9000);
    try
    {
        FunctionParser::Expression expresion(base + "   +");
        FAIL("No ha habido ningun throw");
    }
    catch (const FunctionParser::ExpressionError &e)
    {
        CHECK(e.position == base.size() + 3);
    }
}
