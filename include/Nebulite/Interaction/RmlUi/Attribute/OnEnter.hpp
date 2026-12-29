#ifndef NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONENTER_HPP
#define NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONENTER_HPP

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
/**
 * @class OnEnter
 * @brief Handles Enter key events for an element's onEnter attributes.
 */
class OnEnter final : public AttributeCommand {
public:
    /**
     * @brief Creates the onEnter trigger.
     */
    OnEnter() : AttributeCommand("onEnter") {}

    /**
     * @brief Applies onEnter actions to the focused element on Return or keypad Enter key-down.
     * @param manager RmlUi interface used to resolve context and execute actions.
     * @param capture Capture used for warnings and errors.
     * @param event SDL event to inspect.
     * @param keyModifiers Keyboard modifiers; currently unused.
     * @param focusElement Focused element, or nullptr to skip the trigger.
     */
    void onInput(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int keyModifiers, Rml::Element* focusElement) const override;
};
} // namespace Nebulite::Interaction::RmlUi::Attribute
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONENTER_HPP
