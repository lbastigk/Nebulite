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

struct OnDestroy : AttributeCommand<"onDestroy"> {
    // Processing trigger during element deletion used to be buggy.
    // If we ever notice an issue, store the DeletedElement and apply on next cycle
    static void processTrigger(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, Rml::Element* element);
};

} // namespace Nebulite::Interaction::RmlUi::Attribute
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_ONDESTROY_HPP
