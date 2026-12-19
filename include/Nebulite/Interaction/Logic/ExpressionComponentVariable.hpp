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
// TODO: Consider replacing the string copies with offsets into the owning expression.
struct ExpressionComponentVariable {
    explicit ExpressionComponentVariable(std::string_view token);

    std::string stringRepresentation;
    std::string key;
    ContextDeriver::TargetType contextType = ContextDeriver::TargetType::none;
    std::size_t evaluationWait = 0;

    /** @brief Evaluates as text, abbreviating arrays and objects. Returns false if key resolution fails. */
    bool eval(std::string& token, ContextScope const& context, std::size_t recursionDepth) const;
    /** @brief Evaluates as JSON, preserving the value's type. Returns false if key resolution fails. */
    bool eval(Data::Json& token, ContextScope const& context, std::size_t recursionDepth) const;

private:
    enum class KeyEvaluationInfo : std::uint8_t {
        maximumDepthReached,
        noNesting,
    };

    /** @brief Resolves nested expressions in the key, or reports why no resolved key is available. */
    [[nodiscard]] std::expected<std::string, KeyEvaluationInfo> evaluateKey(ContextScope const& context, std::size_t recursionDepth) const;
    [[nodiscard]] std::optional<std::pair<std::string, ContextDeriver::TargetType>> handleNesting(ContextScope const& context, std::size_t recursionDepth) const;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
