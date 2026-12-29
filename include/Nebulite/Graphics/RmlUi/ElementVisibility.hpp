#ifndef NEBULITE_GRAPHICS_RMLUI_ELEMENTVISIBILITY_HPP
#define NEBULITE_GRAPHICS_RMLUI_ELEMENTVISIBILITY_HPP

//------------------------------------------
// Includes

// Standard library
#include <optional>

// External
#include <RmlUi/Core/Property.h>

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
} // namespace Rml

//------------------------------------------
namespace Nebulite::Graphics::RmlUi {

/**
 * @struct ElementVisibilityState
 * @brief Tracks the display override saved while an element is hidden.
 * @details A state must be used for only one element throughout its lifetime.
 */
struct ElementVisibilityState {
    std::optional<Rml::Property> originalDisplay;
    bool hidden = false;
};

/**
 * @brief Shows or hides an element without changing its contents.
 * @details Restores the previous inline display override when showing an element.
 *          If there was no inline override, the stylesheet determines its display.
 * @param element Element to show or hide.
 * @param visible Whether the element should be shown.
 * @param state Visibility state dedicated to this element.
 */
void setElementVisibility(Rml::Element& element, bool visible, ElementVisibilityState& state);

} // namespace Nebulite::Graphics::RmlUi
#endif // NEBULITE_GRAPHICS_RMLUI_ELEMENTVISIBILITY_HPP
