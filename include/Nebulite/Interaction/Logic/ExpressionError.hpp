#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONERROR_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONERROR_HPP

#include <cstdint>
#include <exception>
#include <utility>

namespace Nebulite::Interaction::Logic {

/**
 * @brief Identifies a recoverable expression evaluation failure.
 */
enum class ExpressionError : std::uint8_t {
    badFormatter,
    badExpression,
    compilationFailure,
    integerOutOfRange,
    notCompiled,
    maximumRecursionDepth,
};

/**
 * @brief Returns the text marker associated with an expression error.
 * @param error The error to describe.
 * @return A null-terminated static marker.
 */
[[nodiscard]] constexpr char const* expressionErrorMarker(ExpressionError const error) noexcept {
    switch (error) {
    case ExpressionError::badFormatter: return "[BAD_FORMATTER]";
    case ExpressionError::badExpression: return "[BAD_EXPRESSION]";
    case ExpressionError::compilationFailure: return "[EXPRESSION_COMPILATION_FAILURE]";
    case ExpressionError::integerOutOfRange: return "[INTEGER_OUT_OF_RANGE]";
    case ExpressionError::notCompiled: return "[NOT_COMPILED]";
    case ExpressionError::maximumRecursionDepth: return "[MAXIMUM_RECURSION_DEPTH]";
    }
    std::unreachable();
}

/**
 * @brief Reports a nested evaluation failure from a typed numeric evaluation.
 */
class ExpressionEvaluationException : public std::exception {
public:
    /**
     * @brief Constructs an exception for an expression error.
     * @param error The error to report.
     */
    explicit ExpressionEvaluationException(ExpressionError const error) noexcept : errorValue(error) {}

    /**
     * @brief Gets the underlying expression error.
     * @return The error reported by this exception.
     */
    [[nodiscard]] ExpressionError error() const noexcept { return errorValue; }

    /**
     * @brief Gets the marker associated with this exception.
     * @return A null-terminated static marker.
     */
    [[nodiscard]] char const* what() const noexcept override { return expressionErrorMarker(errorValue); }

private:
    ExpressionError errorValue;
};

} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONERROR_HPP
