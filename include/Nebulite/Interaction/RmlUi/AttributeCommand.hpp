#ifndef NEBULITE_INTERACTION_RMLUI_ATTRIBUTECOMMAND_HPP
#define NEBULITE_INTERACTION_RMLUI_ATTRIBUTECOMMAND_HPP

//------------------------------------------
// Includes

// Standard library
#include <string_view>

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Data/OptionalFixedString.hpp"
#include "Nebulite/Interaction/RmlUi/FullCommand.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {

template <Data::OptionalFixedString Trigger>
class AttributeCommand {
    static FullCommand<Trigger> consteval addCommand(std::string_view specialization) {
        return {specialization};
    }
public:
    // Specializations
    static auto constexpr specializationCount = 3;

    struct Specialization {
        static auto constexpr ruleset = addCommand("invokeRuleset");
        static auto constexpr parse = addCommand("parse");
        static auto constexpr special = addCommand("special");
    };

    static bool hasSupportedAttribute(Rml::Element* element) {
        return element->GetAttribute(Specialization::ruleset.toString())
            || element->GetAttribute(Specialization::parse.toString())
            || element->GetAttribute(Specialization::special.toString());
    }
};

} // namespace Nebulite::Interaction::RmlUi
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTECOMMAND_HPP
