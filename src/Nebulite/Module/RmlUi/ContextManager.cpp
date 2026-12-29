//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/RmlUi/Directive/Conditional.hpp"
#include "Nebulite/Interaction/RmlUi/Directive/ExpressionEvaluation.hpp"
#include "Nebulite/Interaction/RmlUi/Directive/Reflection.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/ContextManager.hpp"
#include "Nebulite/Module/RmlUi/EventBridge.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Module::RmlUi {

ContextManager::ContextManager(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c,i) {}

void ContextManager::update() {
    auto anySupportedAttribute = [] (Rml::Element* element, Rml::Element* parent) {
        // Skip elements that are part of a reflection, as they will be handled by the Reflection module
        // In fact, skip any elements that are a child/grandchild/... of a reflection
        auto* escalatedParent = parent;
        while (escalatedParent) {
            if (Interaction::RmlUi::Directive::Reflection::hasSupportedAttribute(escalatedParent)) {
                return false;
            }
            escalatedParent = escalatedParent->GetParentNode();
        }

        // Check for supported attributes
        return Interaction::RmlUi::Directive::ExpressionEvaluation::hasSupportedAttribute(element) // Any expression requires context
            || EventBridge::hasSupportedAttribute(element)  // Any interactive event requires context
            || Interaction::RmlUi::Directive::Conditional::hasSupportedAttribute(element)  // Conditionals use Expressions -> requires context
            // ^ Add any new attributes here ^
        ;
    };

    for (auto const& document : interface.getOpenedDocuments()) {
        Graphics::RmlUi::Interface::updateElement(document, [&](Rml::Element* element, Rml::Element* parent) {
            if (anySupportedAttribute(element, parent)) {
                if (Graphics::RmlUi::ElementIdentifier const elementId(element); !interface.getRmlElementContextAndScope(elementId).has_value()) {
                    if (auto const ctx = interface.getRmlDocumentContextAndScope(document); ctx.has_value()) {
                        interface.setRmlElementContextAndScope(elementId, ctx.value());
                    }
                }
            }
        });
    }
}

} // namespace Nebulite::Module::RmlUi
