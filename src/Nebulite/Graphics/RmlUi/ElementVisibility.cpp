//------------------------------------------
// Includes

// External
#include <RmlUi/Core/ComputedValues.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ID.h>
#include <RmlUi/Core/Property.h>
#include <RmlUi/Core/StyleTypes.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementVisibility.hpp"

//------------------------------------------
namespace Nebulite::Graphics::RmlUi {

void setElementVisibility(Rml::Element& element, bool const visible, ElementVisibilityState& state) {
    if (!visible && !state.hidden) {
        auto const& properties = element.GetLocalStyleProperties();
        if (auto const display = properties.find(Rml::PropertyId::Display); display != properties.end()) {
            state.originalDisplay = display->second;
        }
        element.SetProperty(Rml::PropertyId::Display, Rml::Property(Rml::Style::Display::None));
        state.hidden = true;
    }
    else if (visible && state.hidden) {
        if (state.originalDisplay) {
            element.SetProperty(Rml::PropertyId::Display, state.originalDisplay.value());
        }
        else {
            element.RemoveProperty(Rml::PropertyId::Display);
        }
        state.originalDisplay.reset();
        state.hidden = false;
    }
}

bool isElementDisplayed(Rml::Element const& element) {
    for (auto const* current = &element; current != nullptr; current = current->GetParentNode()) {
        if (current->GetComputedValues().display() == Rml::Style::Display::None) {
            return false;
        }
    }
    return true;
}

} // namespace Nebulite::Graphics::RmlUi
