//------------------------------------------
// Includes

// Standard library
#include <optional>
#include <ranges>
#include <string>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/ElementVisibility.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Math/Equality.hpp"
#include "Nebulite/Module/RmlUi/Conditional.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

Conditional::Conditional(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c, i) {}

bool Conditional::hasSupportedAttribute(Rml::Element const* element) {
    return element->HasAttribute(attributeName);
}

void Conditional::update() {
    for (auto& entry : registeredEntries | std::views::values) {
        entry.resolve(interface);
    }
}

void Conditional::OnElementCreate(Rml::Element* element){
    if (!element) return;

    // Check for if-attribute
    if (hasSupportedAttribute(element)) {
        auto const condition = element->GetAttribute(attributeName)->Get<Rml::String>();
        registeredEntries.emplace(element, RegisteredEntry{
            .element = element,
            .condition = Interaction::Logic::Expression(condition),
            .visibility = {},
        });
    }
}

void Conditional::OnElementDestroy(Rml::Element* element){
    if (!element) return;

    // Check for if-attribute
    if (hasSupportedAttribute(element)) {
        registeredEntries.erase(element);
    }
}

void Conditional::RegisteredEntry::resolve(Graphics::RmlUi::Interface& interface) {
    // Get context/scope for evaluation
    auto const ctxAndScope = [&] -> std::optional<Graphics::RmlUi::Interface::ContextAndScope> {
        if (!Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(element)) {
            return std::nullopt; // Or should we set an identifier?
        }
        auto const id = Graphics::RmlUi::ElementIdentifier(element);
        return interface.getRmlElementContextAndScope(id);
    }();

    bool const visible = ctxAndScope && !Math::isZero(std::stod(condition.eval(ctxAndScope->ctxScope)));
    Graphics::RmlUi::setElementVisibility(*element, visible, visibility);
}

} // namespace Nebulite::Module::RmlUi
