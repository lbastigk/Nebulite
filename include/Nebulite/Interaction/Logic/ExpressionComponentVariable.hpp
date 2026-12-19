#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"

//------------------------------------------
namespace Nebulite::Data {
class Json;
} // namespace Nebulite::Data

//------------------------------------------
namespace Nebulite::Interaction::Logic {
// TODO: Consider string_views or offsets for the source and context-stripped key; ensure
//       source ownership and lifetime remain valid across expression moves and independent parsing.
struct ExpressionComponentVariable {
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
     * @return True on success, or false if nested key resolution fails.
     */
    bool eval(std::string& token, ContextScope const& context, std::size_t recursionDepth) const;

    /**
     * @brief Evaluates as JSON, preserving the value's type.
     * @param token The JSON value to populate with the evaluated value.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return True on success, or false if nested key resolution fails.
     */
    bool eval(Data::Json& token, ContextScope const& context, std::size_t recursionDepth) const;

private:
    enum class KeyEvaluationInfo : std::uint8_t {
        maximumDepthReached,
        noNesting,
    };

    /**
     * @brief Resolves nested expressions in the key, or reports why no resolved key is available.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The resolved key, or an error indicating no nesting or the maximum depth was reached.
     */
    [[nodiscard]] std::expected<std::string, KeyEvaluationInfo> evaluateKey(ContextScope const& context, std::size_t recursionDepth) const;
    [[nodiscard]] std::optional<std::pair<std::string, ContextDeriver::TargetType>> handleNesting(ContextScope const& context, std::size_t recursionDepth) const;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
