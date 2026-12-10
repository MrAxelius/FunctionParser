#pragma once

#include <string>
#include <memory>
#include <vector>
#include <optional>
#include <cstddef>

// Componentes públicos de la librería
#include <FunctionParser/Point.h>
#include <FunctionParser/Range.h>
#include <FunctionParser/Exceptions.h>

namespace FunctionParser
{
    inline namespace v1
    {
        class Expression
        {
        public:
            explicit Expression(const std::string &input);
            ~Expression();

            Expression(const Expression &) = delete;
            Expression &operator=(const Expression &) = delete;

            Expression(Expression &&) noexcept;
            Expression &operator=(Expression &&) noexcept;

            // Validity
            // --------
            // A newly constructed Expression is always valid: construction either
            // succeeds or throws. Moving from an Expression leaves the source invalid.
            //
            // eval() and evaluateFunction() require a valid object. Calling either
            // on an invalid Expression results in undefined behaviour.
            //
            // The destructor, move assignment operator and operator bool() are safe
            // to call on any Expression, regardless of its validity.
            [[nodiscard]] explicit operator bool() const noexcept;

            [[nodiscard]] std::optional<double> eval(double x) const; // Less efficient; not recommended for performance-critical code.

            // Maximum evaluation stack depth required by this expression.
            // This is the number of double-sized memory slots required by eval()
            // when using the caller-provided workspace.
            // See the examples for clarification.
            [[nodiscard]] std::size_t programDepth() const noexcept;

            // Recommended implementation for performance-critical code.
            // Avoids internal memory allocations while remaining memory-safe.
            //
            // `stack` is a caller-provided workspace. Its initial contents are
            // irrelevant. It must point to a buffer containing at least
            // programDepth() double elements.
            [[nodiscard]] std::optional<double> eval(double x, double *stack) const;

            [[nodiscard]] std::vector<Point> evaluateFunction(const Range &range) const;

            // Error reporting
            // ---------------
            // eval() returns an empty optional if the result is not finite.
            // This covers both domain errors (e.g. logarithm of a negative number
            // or an even root of a negative radicand) and overflow.
            //
            // The engine uses standard IEEE 754 floating-point semantics.
            // Finiteness is checked once, after evaluation, rather than at every node.
            //
            // evaluateFunction() does NOT perform this check. It returns the raw
            // result for every sampled point, including NaN and +/-infinity.
            // This allows callers plotting the function to observe discontinuities,
            // undefined regions and asymptotic behaviour.
            //
            // Do not assume both functions have identical error-reporting semantics.
        private:
            struct Impl;
            std::unique_ptr<Impl> pImpl;
        };
    }
}