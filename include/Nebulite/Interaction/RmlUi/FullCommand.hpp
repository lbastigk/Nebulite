#ifndef NEBULITE_INTERACTION_RMLUI_FULLCOMMAND_HPP
#define NEBULITE_INTERACTION_RMLUI_FULLCOMMAND_HPP

//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Data/OptionalFixedString.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {

template <Data::OptionalFixedString Trigger>
struct FullCommand {
    constexpr FullCommand(std::string_view special) : specialization(special) {} // NOLINT

    std::string_view specialization;

    [[nodiscard]] std::string toString() const {
        return std::string(Trigger.view()) + "#" + std::string(specialization);
    }
};

} // namespace Nebulite::Interaction::RmlUi
#endif // NEBULITE_INTERACTION_RMLUI_FULLCOMMAND_HPP
