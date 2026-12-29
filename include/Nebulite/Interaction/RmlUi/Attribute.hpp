#ifndef NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_HPP
#define NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_HPP

//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Interaction/RmlUi/Attribute/OnClick.hpp"
#include "Nebulite/Interaction/RmlUi/Attribute/OnDestroy.hpp"
#include "Nebulite/Interaction/RmlUi/Attribute/OnEnter.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Attribute {

// TODO: New Triggers:
// - onHover
// - onHoverEnter
// - onHoverLeave
// - onDoubleClick
// - onPress
// - onRelease
// - onFocus
// - onFocusEnter
// - onFocusLeave

inline bool hasSupportedAttribute(Rml::Element* element) {
    return OnDestroy::hasSupportedAttribute(element)
        || OnEnter::hasSupportedAttribute(element)
        || OnClick::hasSupportedAttribute(element);
}

} // namespace Nebulite::Interaction::RmlUi::Attribute
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTE_HPP
