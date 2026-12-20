//------------------------------------------
// Includes

// Standard library
#include <string_view>

// Nebulite
#include "Nebulite/Interaction/Logic/ExpressionComponentText.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

ExpressionComponentText::ExpressionComponentText(std::string_view const token)
    : stringRepresentation(token) {}

} // namespace Nebulite::Interaction::Logic
