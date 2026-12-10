
#include <FunctionParser/FunctionParser.h>

namespace fp = FunctionParser;

volatile double sink = 0.0;

int main()
{
    const char *casos[] = {
        "3*x*x*x - 2*x*x + x - 7",
        "sin(x) * cos(x) + tan(x / 2)",
        "((((x + 1) * (x - 1)) / (x + 2)) - 3)",
        "pow(sin(x), 2) + pow(cos(x), 2) - log(x * x + 1, e) / nrt(x * x + 4, 2)",
    };

    fp::Expression e0(casos[0]);
    fp::Expression e1(casos[1]);
    fp::Expression e2(casos[2]);
    fp::Expression e3(casos[3]);

    constexpr int n = 1500;

    for (int i = 0; i < n; ++i)
    {
        sink = e0.evaluateFunction({-10.0, 10.0, 10000}).back().y;
        sink = e1.evaluateFunction({-10.0, 10.0, 10000}).back().y;
        sink = e2.evaluateFunction({-10.0, 10.0, 10000}).back().y;
        sink = e3.evaluateFunction({-10.0, 10.0, 10000}).back().y;
    }

    return 0;
}
