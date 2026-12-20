#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"

//------------------------------------------
namespace Nebulite::Data {
class Json;
} // namespace Nebulite::Data

//------------------------------------------
namespace Nebulite::Interaction::Logic {
// TODO: Consider string_views or offsets for the source and context-stripped key; ensure
//       source ownership and lifetime remain valid across expression moves and independent parsing.
struct ExpressionComponentVariable {
    /**
     * @brief Parses a variable component.
     * @param token The variable including its braces.
     * @throws std::bad_alloc on allocation failure, or std::invalid_argument / std::out_of_range
     *         if an evaluation delay cannot be converted.
     */
    explicit ExpressionComponentVariable(std::string_view token);

    std::string stringRepresentation;
    std::string key;
    ContextDeriver::TargetType contextType = ContextDeriver::TargetType::none;
    std::size_t evaluationWait = 0;

    /**
     * @brief Evaluates as text, abbreviating arrays and objects.
     * @param token The string to populate with the evaluated value.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The nested evaluation error, or std::nullopt on success.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access,
     *         transformations and nested expression construction or evaluation.
     */
    std::optional<ExpressionError> eval(std::string& token, ContextScope const& context, std::size_t recursionDepth) const;

    /**
     * @brief Evaluates as JSON, preserving the value's type.
     * @param token The JSON value to populate with the evaluated value.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The nested evaluation error, or std::nullopt on success.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access,
     *         transformations and nested expression construction or evaluation.
     */
    std::optional<ExpressionError> eval(Data::Json& token, ContextScope const& context, std::size_t recursionDepth) const;

private:
    /**
     * @brief Resolves nested expressions in the key, or reports why no resolved key is available.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The resolved key, an empty optional if there is no nesting, or an evaluation error.
     * @throws Exceptions from nested expression construction, evaluation, or error reporting.
     */
    [[nodiscard]] std::expected<std::optional<std::string>, ExpressionError> evaluateKey(ContextScope const& context, std::size_t recursionDepth) const;

    /**
     * @brief Resolves the key and context for this variable.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The resolved key and context type, or an evaluation error.
     * @throws Exceptions from nested evaluation or string allocation.
     */
    [[nodiscard]] std::expected<std::pair<std::string, ContextDeriver::TargetType>, ExpressionError> handleNesting(ContextScope const& context, std::size_t recursionDepth) const;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
