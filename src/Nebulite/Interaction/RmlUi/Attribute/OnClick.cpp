//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>
#include <SDL3/SDL_events.h>

// Nebulite
#include "Nebulite/Interaction/RmlUi/Attribute/OnClick.hpp"
#include "Nebulite/Interaction/RmlUi/BridgeEntry.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Attribute {

void OnClick::processTrigger(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int /*keyModifiers*/, Rml::Element* focusElement) {
    if (!focusElement) return;
    if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN) return;
    BridgeEntry<OnClick> const entry(focusElement);
    entry.apply(manager, capture, focusElement);
}

} // namespace Nebulite::Interaction::RmlUi::Attribute
