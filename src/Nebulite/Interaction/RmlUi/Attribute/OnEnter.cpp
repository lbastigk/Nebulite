//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>

// Nebulite
#include "Nebulite/Interaction/RmlUi/Attribute/OnEnter.hpp"
#include "Nebulite/Interaction/RmlUi/BridgeEntry.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Attribute {

void OnEnter::processTrigger(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int /*keyModifiers*/, Rml::Element* focusElement) {
    if (!focusElement) return;
    if (event.type != SDL_EVENT_KEY_DOWN) return;
    if (event.key.scancode != SDL_SCANCODE_RETURN && event.key.scancode != SDL_SCANCODE_KP_ENTER) return;
    BridgeEntry<OnEnter> const entry(focusElement);
    entry.apply(manager, capture, focusElement);
}

} // namespace Nebulite::Interaction::RmlUi::Attribute
