//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <memory>

// External
#include <RmlUi/Core/Element.h>
#include <SDL3/SDL_events.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/RmlUi/AttributeCommand.hpp"
#include "Nebulite/Interaction/RmlUi/Trigger/OnClick.hpp"
#include "Nebulite/Interaction/RmlUi/Trigger/OnDestroy.hpp"
#include "Nebulite/Interaction/RmlUi/Trigger/OnEnter.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/EventBridge.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Module::RmlUi {

namespace {

auto const& registeredAttributes() {
    static std::array<std::unique_ptr<Interaction::RmlUi::AttributeCommand const>, 3> const attributes{
        std::make_unique<Interaction::RmlUi::Trigger::OnDestroy>(),
        std::make_unique<Interaction::RmlUi::Trigger::OnEnter>(),
        std::make_unique<Interaction::RmlUi::Trigger::OnClick>(),
    };
    // TODO: Add onHover, onHoverEnter, onHoverLeave, onDoubleClick,
    //       onPress, onRelease, onFocus, onFocusEnter, and onFocusLeave.
    //       Define bubbling/target semantics and add focused input regressions for each supported trigger.
    return attributes;
}

} // namespace

EventBridge::EventBridge(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c,i) {}

void EventBridge::update() {
    for (auto const& attribute : registeredAttributes()) {
        attribute->onUpdate(interface, capture);
    }
}

void EventBridge::processRmlUiEvent(SDL_Event const& event, int const keyModifiers, Rml::Element* focusElement){
    // TODO: Route triggers through RmlUi event listeners instead of interpreting SDL input here.
    //       Preserve existing click/enter behavior and destruction cleanup; test focus and event propagation.
    for (auto const& attribute : registeredAttributes()) {
        attribute->onInput(interface, capture, event, keyModifiers, focusElement);
    }
}

void EventBridge::OnElementDestroy(Rml::Element* element){
    for (auto const& attribute : registeredAttributes()) {
        attribute->onElementDestroy(interface, capture, element);
    }
}

bool EventBridge::hasSupportedAttribute(Rml::Element* element) {
    auto const& attributes = registeredAttributes();
    return std::ranges::any_of(attributes, [element](auto const& attribute) {
        return attribute->hasSupportedAttribute(element);
    });
}

} // namespace Nebulite::Module::RmlUi
