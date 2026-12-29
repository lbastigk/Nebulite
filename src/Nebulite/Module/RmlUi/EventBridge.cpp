//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>
#include <SDL3/SDL_events.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/RmlUi/Attribute/OnClick.hpp"
#include "Nebulite/Interaction/RmlUi/Attribute/OnDestroy.hpp"
#include "Nebulite/Interaction/RmlUi/Attribute/OnEnter.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/EventBridge.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Module::RmlUi {

EventBridge::EventBridge(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c,i) {}

void EventBridge::update() {}

void EventBridge::processRmlUiEvent(SDL_Event const& event, int const keyModifiers, Rml::Element* focusElement){
    // TODO: use RmlUi event listeners instead!
    Interaction::RmlUi::Attribute::OnEnter::processTrigger(interface, capture, event, keyModifiers, focusElement);
    Interaction::RmlUi::Attribute::OnClick::processTrigger(interface, capture, event, keyModifiers, focusElement);
}

void EventBridge::OnElementDestroy(Rml::Element* element){
    Interaction::RmlUi::Attribute::OnDestroy::processTrigger(interface, capture, element);
}

} // namespace Nebulite::Module::RmlUi
