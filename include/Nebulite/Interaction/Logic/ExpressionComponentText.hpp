#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTTEXT_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTTEXT_HPP

//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>

//------------------------------------------
namespace Nebulite::Interaction::Logic {
// TODO: Consider string_view or offsets into the source; account for source ownership,
//       independently parsed components, and view invalidation when expressions move.
struct ExpressionComponentText {
    /**
     * @brief Copies a text token into a component.
     * @param token The text to copy.
     * @throws std::bad_alloc or std::length_error on allocation or string growth failure.
     */
    explicit ExpressionComponentText(std::string_view token);

    std::string stringRepresentation;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENTTEXT_HPP
