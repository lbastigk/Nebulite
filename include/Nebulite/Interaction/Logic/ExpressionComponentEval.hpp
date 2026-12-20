#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTEVAL_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTEVAL_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {
class VariableNameGenerator;

// TODO: Consider views only with suitable ownership; shortened variable names produce a
//       rewritten expression that needs a null-terminated buffer for TinyExpr compilation.
struct ExpressionComponentEval {
    /**
     * @brief Parses an evaluation component and records an invalid formatter.
     * @param token The component, including the dollar sign.
     * @param varNameGen The generator for TinyExpr variable names.
     * @param registerVariableCallback Called for each variable in the component.
     * @throws std::bad_alloc or std::length_error on allocation or string growth failure.
     * @throws std::out_of_range if the token has no opening parenthesis.
     * @throws Exceptions from the callback.
     */
    ExpressionComponentEval(std::string_view token, VariableNameGenerator& varNameGen, std::function<void(std::string_view, std::string_view, ContextDeriver::TargetType)> const& registerVariableCallback);

    /**
     * @brief Evaluates the component as text, using markers for compilation or formatting errors.
     * @param token Receives the result.
     * @return The error represented by the marker, or std::nullopt on success.
     * @throws std::bad_alloc or std::length_error on allocation or string growth failure.
     * @throws Exceptions from registered TinyExpr callbacks.
     */
    std::optional<ExpressionError> eval(std::string& token) const;

    /**
     * @brief Evaluates the compiled component as a double.
     * @return The numeric result.
     * @throws Exceptions from registered TinyExpr callbacks.
     */
    [[nodiscard]] double evalAsDouble() const;

    /**
     * @brief Checks whether this evaluation uses a dynamic variable key.
     * @param key The context-stripped key to find.
     * @return True if the key is used.
     */
    [[nodiscard]] bool usesVariableKey(std::string_view key) const noexcept;

    struct TinyExprDeleter {
        /**
         * @brief Frees a compiled TinyExpr expression.
         * @param expr The expression to free, or nullptr.
         */
        void operator()(te_expr* expr) const noexcept {
            te_free(expr);
        }
    };

    enum class CompilationState : std::uint8_t {
        notCompiled,
        success,
        invalidFormatter,
        invalidExpression,
        compilationFailure,
    };

    std::string stringRepresentation;
    std::vector<std::string> variableKeys;
    Formatter formatter;
    CompilationState compilationState = CompilationState::notCompiled;
    std::unique_ptr<te_expr, TinyExprDeleter> expression;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTEVAL_HPP
