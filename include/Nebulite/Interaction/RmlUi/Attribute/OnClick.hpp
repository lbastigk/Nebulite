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
/**
 * @class OnClick
 * @brief Handles mouse-button-down events for an element's onClick attributes.
 */
class OnClick final : public AttributeCommand {
public:
    /**
     * @brief Creates the onClick trigger.
     */
    OnClick() : AttributeCommand("onClick") {}

    /**
     * @brief Applies onClick actions to the focused element on a mouse-button-down event.
     * @param manager RmlUi interface used to resolve context and execute actions.
     * @param capture Capture used for warnings and errors.
     * @param event SDL event to inspect.
     * @param keyModifiers Keyboard modifiers; currently unused.
     * @param focusElement Focused element, or nullptr to skip the trigger.
     */
    void onInput(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int keyModifiers, Rml::Element* focusElement) const override;
};
} // namespace Nebulite::Interaction::RmlUi::Attribute
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONCLICK_HPP
