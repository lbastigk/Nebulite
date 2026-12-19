#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {
// TODO: Consider replacing the string copies with offsets into the owning expression.
struct ExpressionComponentVariable {
    explicit ExpressionComponentVariable(std::string_view token);

    std::string stringRepresentation;
    std::string key;
    ContextDeriver::TargetType contextType = ContextDeriver::TargetType::none;
    std::size_t evaluationWait = 0;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTVARIABLE_HPP
