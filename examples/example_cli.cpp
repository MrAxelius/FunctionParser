#include <FunctionParser/FunctionParser.h>

#include <cmath>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Example: tour of the FunctionParser public API.
// 
//   1. Version macros.
//   2. Constructing an Expression and handling input errors.
//   3. eval(x): convenient API, manages its own memory.
//   4. eval(x, stack): performance API, reuses a caller-provided workspace.
//   5. evaluateFunction(range): sampling, raw values including NaN and +-inf.
//   6. Validity after a move.

namespace fp = FunctionParser;

namespace
{
    void printOptional(const std::optional<double> &value)
    {
        if (value)
            std::cout << *value;
        else
            std::cout << "no value";
    }

    // evaluateFunction() keeps non-finite values on purpose: the sign of an
    // infinity tells a plotter which way an asymptote runs.
    void printSample(double y)
    {
        if (std::isfinite(y))
            std::cout << y;
        else if (std::isnan(y))
            std::cout << "undefined (NaN)";
        else
            std::cout << (y > 0 ? "+inf" : "-inf");
    }
}

int main()
{
    // 1. Version
    std::cout << "FunctionParser " << FUNCTIONPARSER_VERSION_STRING << "\n\n";

    // 2. Input errors: every invalid input derives from LibraryException.
    //    ExpressionError also carries the position of the offending character.
    for (const std::string input : {"(1 + 2", "2x", "sin(1, 2)"})
    {
        try
        {
            fp::Expression bad(input);
        }
        catch (const fp::ExpressionError &e)
        {
            std::cout << "\"" << input << "\" -> " << e.what()
                      << " (position " << e.position << ")\n";
        }
    }
    std::cout << '\n';

    fp::Expression expression("1 / x");

    // 3. Convenient API. Returns a finite number or an empty optional
    //    (domain error or overflow), never NaN or infinity.
    std::cout << "eval(3.5) = ";
    printOptional(expression.eval(3.5));
    std::cout << "\neval(0)   = ";
    printOptional(expression.eval(0.0));
    std::cout << "\n\n";

    // 4. Performance API. Allocate the workspace once, with at least
    //    programDepth() doubles, and reuse it across calls. Do not share it
    //    between concurrent evaluations.
    std::vector<double> stack(expression.programDepth());
    std::cout << "Workspace of " << stack.size() << " double(s)\n";
    for (const double x : {-2.0, -0.5, 0.5, 2.0})
    {
        std::cout << "  f(" << x << ") = ";
        printOptional(expression.eval(x, stack.data()));
        std::cout << '\n';
    }
    std::cout << '\n';

    // 5. Sampling: always steps + 1 points, so an index maps to a position
    //    on the axis. Check isfinite before using y.
    try
    {
        const auto points = expression.evaluateFunction(fp::Range{-2.0, 2.0, 4});
        for (const auto &point : points)
        {
            std::cout << "  x = " << point.x << "  y = ";
            printSample(point.y);
            std::cout << '\n';
        }
    }
    catch (const fp::RangeError &e)
    {
        std::cout << "Invalid range: " << e.what() << '\n';
    }

    // An invalid range throws RangeError.
    try
    {
        (void)expression.evaluateFunction(fp::Range{1.0, -1.0, 10});
    }
    catch (const fp::RangeError &e)
    {
        std::cout << "Invalid range: " << e.what() << "\n\n";
    }

    // 6. Moving leaves the source invalid. eval() and evaluateFunction()
    //    on an invalid Expression are undefined behaviour, so check first.
    fp::Expression moved = std::move(expression);
    std::cout << "source valid after move: " << (expression ? "yes" : "no") << '\n';
    std::cout << "target valid after move: " << (moved ? "yes" : "no") << '\n';
}
