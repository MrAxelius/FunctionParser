
#include <FunctionParser/FunctionParser.h>

namespace fp = FunctionParser;

const char *casos[] = {
    "3*x*x*x - 2*x*x + x - 7",
    "sin(x) * cos(x) + tan(x / 2)",
    "((((x + 1) * (x - 1)) / (x + 2)) - 3)",
    "pow(sin(x), 2) + pow(cos(x), 2) - log(x * x + 1, e) / nrt(x * x + 4, 2)",
};

int main()
{
    constexpr int n = 500000;

    for (int i = 0; i < n; ++i)
    {
        for (auto c : casos)
        {
            fp::Expression e(c);
        }
    }

    return 0;
}
