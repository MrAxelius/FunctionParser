
#include <FunctionParser/FunctionParser.h>

#include <vector>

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

    // Parse expressions (outside the profiling loop).
    fp::Expression e0(casos[0]);
    fp::Expression e1(casos[1]);
    fp::Expression e2(casos[2]);
    fp::Expression e3(casos[3]);

    // Allocate one reusable evaluation stack per expression.
    std::vector<double> stack0(e0.programDepth());
    std::vector<double> stack1(e1.programDepth());
    std::vector<double> stack2(e2.programDepth());
    std::vector<double> stack3(e3.programDepth());

    constexpr int n = 15000000;

    // Evaluation only: no dynamic allocations inside this loop.
    for (int i = 0; i < n; ++i)
    {
        double x = i * 1e-3;

        sink = e0.eval(x, stack0.data()).value_or(0.0);
        sink = e1.eval(x, stack1.data()).value_or(0.0);
        sink = e2.eval(x, stack2.data()).value_or(0.0);
        sink = e3.eval(x, stack3.data()).value_or(0.0);
    }

    return 0;
}
