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
#include "Nebulite/Interaction/RmlUi/AttributeCommand.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {
/**
 * @struct BridgeEntry
 * @brief Stores the element or document identity and actions for a triggered Rml event.
 */
struct BridgeEntry {
    /**
     * @brief Captures the element identity, owner document, and trigger actions.
     * @param element Non-null element associated with the trigger.
     * @param trigger Attribute command identifying the trigger.
     */
    BridgeEntry(Rml::Element* element, AttributeCommand const& trigger) : actions(element, trigger) {
        assert(element);
        if (Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(element)) {
            elementIdentifier = Graphics::RmlUi::ElementIdentifier(element);
        }
        owner = element->GetOwnerDocument();
    }

    std::optional<Graphics::RmlUi::ElementIdentifier> elementIdentifier = std::nullopt;
    Rml::ElementDocument* owner = nullptr;
    Actions actions;

    /**
     * @brief Resolves the stored context and applies the actions if a context is available.
     * @param manager RmlUi interface used to resolve context and execute special actions.
     * @param capture Capture used for warnings and errors.
     * @param element Active element, or nullptr if unavailable.
     */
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
