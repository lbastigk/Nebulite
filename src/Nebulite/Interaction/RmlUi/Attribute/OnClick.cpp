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

void OnClick::onInput(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int /*keyModifiers*/, Rml::Element* focusElement) const {
    if (!focusElement) return;
    if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN) return;
    BridgeEntry const entry(focusElement, *this);
    entry.apply(manager, capture, focusElement);
}

} // namespace Nebulite::Interaction::RmlUi::Attribute
