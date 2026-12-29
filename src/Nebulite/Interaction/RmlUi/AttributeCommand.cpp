//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>

// External
#include <RmlUi/Core/Element.h>
#include <SDL3/SDL_events.h>

// Nebulite
#include "Nebulite/Interaction/RmlUi/AttributeCommand.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {

AttributeCommand::AttributeCommand(std::string_view const trigger)
    : rulesetName(std::string(trigger) + ".invokeRuleset"),
      parseName(std::string(trigger) + ".parse"),
      specialName(std::string(trigger) + ".special") {}

bool AttributeCommand::hasSupportedAttribute(Rml::Element* element) const {
    return element->GetAttribute(rulesetName)
        || element->GetAttribute(parseName)
        || element->GetAttribute(specialName);
}

void AttributeCommand::onInput(Graphics::RmlUi::Interface& /*manager*/, Utility::Io::Capture& /*capture*/, SDL_Event const& /*event*/, int /*keyModifiers*/, Rml::Element* /*focusElement*/) const {}

void AttributeCommand::onElementDestroy(Graphics::RmlUi::Interface& /*manager*/, Utility::Io::Capture& /*capture*/, Rml::Element* /*element*/) const {}

void AttributeCommand::onUpdate(Graphics::RmlUi::Interface& /*manager*/, Utility::Io::Capture& /*capture*/) const {}

} // namespace Nebulite::Interaction::RmlUi
