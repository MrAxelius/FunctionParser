// Tests de la API publica anadidos para v1.1.x:
//   programDepth(), eval(x, stack), rama de heap de eval(x), contrato de
//   evaluateFunction() con NaN/infinitos, posiciones de error, versionado.
//
// Includes necesarios arriba del fichero que ya tienes:
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <FunctionParser/FunctionParser.h>

#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace
{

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
        {"1+2+3", 2},   // asociativa por la izquierda: 1 2 + 3 +
        {"1+(2+3)", 3}, // 1 2 3 + +
    };

    for (const auto &caso : casos)
    {
        INFO("expresion: " << caso.texto);
        FunctionParser::Expression expresion(caso.texto);
        CHECK(expresion.programDepth() == caso.profundidad);
    }
}

TEST_CASE("eval con workspace equivale a eval sin workspace")
{
    const char *textos[] = {"x*x", "sin(x)+cos(x)", "1/x", "nrt(x, 2)", "log(x, 2)", "pow(10, 400)"};
    const double valores[] = {-2.0, -0.5, 0.0, 0.5, 2.0, 10.0};

    for (const char *texto : textos)
    {
        INFO("expresion: " << texto);
        FunctionParser::Expression expresion(texto);

        // Tamano exacto: si el evaluador se pasara de programDepth(), ASan lo
        // vera en el job de sanitizers.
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

    // Un error de dominio no deja el workspace inutilizable.
    const auto valor = expresion.eval(4.0, pila.data());
    REQUIRE(valor.has_value());
    CHECK(*valor == 0.25);
}

TEST_CASE("Expresiones profundas dan el mismo resultado con y sin workspace")
{
    // 31, 32 y 33 rodean el umbral del buffer local de eval(x); 200 fuerza
    // sobradamente el camino del heap.
    const std::size_t profundidades[] = {1, 2, 31, 32, 33, 34, 64, 200};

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

TEST_CASE("evaluateFunction conserva los infinitos con su signo")
{
    FunctionParser::Expression positiva("1/x");
    FunctionParser::Expression negativa("-1/x");
    const FunctionParser::Range rango{-1.0, 1.0, 2}; // x = -1, 0, 1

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
    const auto puntos = expresion.evaluateFunction(FunctionParser::Range{-1.0, 1.0, 2});

    REQUIRE(puntos.size() == 3);
    CHECK(std::isnan(puntos[0].y)); // raiz cuadrada de -1
    CHECK(puntos[1].y == 0.0);
    CHECK(puntos[2].y == 1.0);
}

TEST_CASE("evaluateFunction y eval son consistentes punto a punto")
{
    FunctionParser::Expression expresion("1/x");
    const auto puntos = expresion.evaluateFunction(FunctionParser::Range{-2.0, 2.0, 8});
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

TEST_CASE("Rango invertido")
{
    FunctionParser::Expression expresion("x*x");
    REQUIRE_THROWS_AS(expresion.evaluateFunction(FunctionParser::Range{1.0, -1.0, 10}),
                      FunctionParser::RangeError);
}

TEST_CASE("Posiciones de error")
{
    struct Caso
    {
        const char *texto;
        std::size_t posicion;
    };
    const Caso casos[] = {
        {"y + 1", 0}, // identificador desconocido
        {"X", 0},     // distingue mayusculas
        {"2x", 1},    // falta operador
        {"x)", 1},    // cierre sin apertura
        {"(x", 0},    // apertura sin cierre
        {"sin x", 4}, // falta '('
        {"(-)", 2},   // falta operando
        {"1.2.3", 3}, // dos puntos decimales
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
    const char *textos[] = {"sin()", "sin(1, 2)", "pow(2)", "pow(1, 2, 3)", "log(1)", "nrt(1, 2, 3)"};

    for (const char *texto : textos)
    {
        INFO("expresion: " << texto);
        CHECK_THROWS_AS(FunctionParser::Expression(texto), FunctionParser::ExpressionError);
    }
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

TEST_CASE("Las macros de version son coherentes entre si")
{
    const std::string esperada = std::to_string(FUNCTIONPARSER_VERSION_MAJOR) + "." +
                                 std::to_string(FUNCTIONPARSER_VERSION_MINOR) + "." +
                                 std::to_string(FUNCTIONPARSER_VERSION_PATCH);

    CHECK(std::string(FUNCTIONPARSER_VERSION_STRING) == esperada);
}