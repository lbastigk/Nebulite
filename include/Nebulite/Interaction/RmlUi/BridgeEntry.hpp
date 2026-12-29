#ifndef NEBULITE_INTERACTION_RMLUI_BRIDGEENTRY_HPP
#define NEBULITE_INTERACTION_RMLUI_BRIDGEENTRY_HPP

//------------------------------------------
// Includes

// Standard library
#include <cassert>
#include <optional>

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/RmlUi/Actions.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {

/**
 * @brief Stores the context and actions for a triggered Rml event.
 */
template<typename TriggerType>
struct BridgeEntry {
    explicit BridgeEntry(Rml::Element* element) : actions(element) {
        assert(element);
        if (Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(element)) {
            elementIdentifier = Graphics::RmlUi::ElementIdentifier(element);
        }
        owner = element ? element->GetOwnerDocument() : nullptr;
    }

    std::optional<Graphics::RmlUi::ElementIdentifier> elementIdentifier = std::nullopt;
    Rml::ElementDocument* owner = nullptr;
    Actions<TriggerType> actions;

    void apply(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, Rml::Element* element) const {
        auto ctxAndScope = [&] -> std::optional<Graphics::RmlUi::Interface::ContextAndScope> {
            if (elementIdentifier.has_value()) {
                return manager.getRmlElementContextAndScope(elementIdentifier.value());
            }
            if (owner) {
                return manager.getRmlDocumentContextAndScope(owner);
            }
            return std::nullopt;
        }();
        if (!ctxAndScope) {
            // For some reason, Entries are executed twice if we delete a domain with an open document.
            // This catches the second call.
            return;
        }
        actions.apply(manager, capture, ctxAndScope.value(), element, owner);
    }
};

} // namespace Nebulite::Interaction::RmlUi
#endif // NEBULITE_INTERACTION_RMLUI_BRIDGEENTRY_HPP
