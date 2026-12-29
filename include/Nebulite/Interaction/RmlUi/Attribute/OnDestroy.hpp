#ifndef NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONDESTROY_HPP
#define NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONDESTROY_HPP

//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>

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
 * @class OnDestroy
 * @brief Handles an element's onDestroy attributes during its destruction.
 */
class OnDestroy final : public AttributeCommand {
public:
    /**
     * @brief Creates the onDestroy trigger.
     */
    OnDestroy() : AttributeCommand("onDestroy") {}

    // Processing trigger during element deletion used to be buggy.
    // If we ever notice an issue, store the DeletedElement and apply on next cycle
    /**
     * @brief Applies onDestroy actions, except on unsupported rml, head, or body tags.
     * @param manager RmlUi interface used to resolve context and execute actions.
     * @param capture Capture used for warnings and errors.
     * @param element Element being destroyed, or nullptr to skip the trigger.
     */
    void onElementDestroy(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, Rml::Element* element) const override;
};
} // namespace Nebulite::Interaction::RmlUi::Attribute
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONDESTROY_HPP
