#ifndef NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONCLICK_HPP
#define NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONCLICK_HPP

//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>
#include <SDL3/SDL_events.h>

// Nebulite
#include "Nebulite/Interaction/RmlUi/AttributeCommand.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Attribute {

struct OnClick : AttributeCommand<"onClick"> {
    static void processTrigger(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int keyModifiers, Rml::Element* focusElement);
};

} // namespace Nebulite::Interaction::RmlUi::Attribute
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONCLICK_HPP
