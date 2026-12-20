//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

ExpressionEvaluationException::ExpressionEvaluationException(ExpressionError const error) noexcept : errorValue(error) {}

ExpressionError ExpressionEvaluationException::error() const noexcept {
    return errorValue;
}

char const* ExpressionEvaluationException::what() const noexcept {
    return expressionErrorMarker(errorValue);
}

} // namespace Nebulite::Interaction::Logic
