#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTTEXT_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTTEXT_HPP

//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>

//------------------------------------------
namespace Nebulite::Interaction::Logic {
// TODO: Consider replacing the text string copy with offsets into the owning expression.
struct ExpressionComponentText {
    explicit ExpressionComponentText(std::string_view token);

    std::string stringRepresentation;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTTEXT_HPP
