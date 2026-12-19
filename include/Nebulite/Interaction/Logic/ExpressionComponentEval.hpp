#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTEVAL_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTEVAL_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {
class VariableNameGenerator;

// TODO: Consider views only with suitable ownership; shortened variable names produce a
//       rewritten expression that needs a null-terminated buffer for TinyExpr compilation.
struct ExpressionComponentEval {
    ExpressionComponentEval(std::string_view token, VariableNameGenerator& varNameGen, std::function<void(std::string_view, std::string_view, ContextDeriver::TargetType)> const& registerVariableCallback);

    void eval(std::string& token) const;
    [[nodiscard]] double evalAsDouble() const;

    struct TinyExprDeleter {
        void operator()(te_expr* expr) const noexcept {
            te_free(expr);
        }
    };

    enum class CompilationState : std::uint8_t {
        notCompiled,
        success,
        invalidFormatter,
        invalidExpression,
    };

    std::string stringRepresentation;
    Formatter formatter;
    CompilationState compilationState = CompilationState::notCompiled;
    std::unique_ptr<te_expr, TinyExprDeleter> expression;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTEVAL_HPP
