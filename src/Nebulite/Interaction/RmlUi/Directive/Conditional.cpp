//------------------------------------------
// Includes

// Standard library
#include <optional>
#include <ranges>
#include <string>

// External
#include <Core/ElementStyle.h>
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ID.h>
#include <RmlUi/Core/StyleTypes.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/RmlUi/Directive/Conditional.hpp"
#include "Nebulite/Math/Equality.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Directive {

bool Conditional::hasSupportedAttribute(Rml::Element const* element) {
    return element->HasAttribute(attributeName);
}

void Conditional::update(Graphics::RmlUi::Interface& interface) {
    for (auto const& entry : registeredEntries | std::views::values) {
        entry.resolve(interface);
    }
}

void Conditional::onElementCreate(Rml::Element* element){
    if (!element) return;

    // Check for if-attribute
    if (hasSupportedAttribute(element)) {
        auto const condition = element->GetAttribute(attributeName)->Get<Rml::String>();
        registeredEntries.emplace(element, RegisteredEntry{
            .element = element,
            .originalDisplay = element->GetDisplay(),
            .condition = Logic::Expression(condition),
        });
    }
}

void Conditional::onElementDestroy(Rml::Element* element){
    if (!element) return;

    // Check for if-attribute
    if (hasSupportedAttribute(element)) {
        registeredEntries.erase(element);
    }
}

void Conditional::RegisteredEntry::resolve(Graphics::RmlUi::Interface& interface) const {
    // Get context/scope for evaluation
    auto const ctxAndScope = [&] -> std::optional<Graphics::RmlUi::Interface::ContextAndScope> {
        if (!Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(element)) {
            return std::nullopt; // Or should we set an identifier?
        }
        auto const id = Graphics::RmlUi::ElementIdentifier(element);
        return interface.getRmlElementContextAndScope(id);
    }();

    // Show/Hide content
    if (!ctxAndScope) {
        hideElement();
        return;
    }
    if (!Math::isZero(std::stod(condition.eval(ctxAndScope->ctxScope)))) {
        showElement();
    }
    else {
        hideElement();
    }
}

void Conditional::RegisteredEntry::showElement() const {
    element->GetStyle()->SetProperty(Rml::PropertyId::Display, originalDisplay);
}

void Conditional::RegisteredEntry::hideElement() const {
    element->GetStyle()->SetProperty(Rml::PropertyId::Display, Rml::Style::Display::None);
}

} // namespace Nebulite::Interaction::RmlUi::Directive
