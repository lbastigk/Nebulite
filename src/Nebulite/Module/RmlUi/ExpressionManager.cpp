//------------------------------------------
// Includes

// Standard library
#include <utility>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Module/RmlUi/ExpressionManager.hpp"
#include "Nebulite/Utility/Coordination/TimedRoutine.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

ExpressionManager::ExpressionManager(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i)
    : RmlUiModule(c, i) {}

bool ExpressionManager::hasSupportedAttribute(Rml::Element* element) {
    return element->GetAttribute(evalAttribute) || element->GetAttribute(conditionalAttribute);
}

void ExpressionManager::update() {
    evaluationRoutine.update();
}

void ExpressionManager::OnElementDestroy(Rml::Element* element) {
    expressions.erase(element);
}

//----------------------------------------------

void ExpressionManager::updateExpressions(){
    for (auto const& document : interface.getOpenedDocuments()) {
        Graphics::RmlUi::Interface::updateElement(document, [&](Rml::Element* element, Rml::Element* /*parent*/) {
            if (!hasSupportedAttribute(element)) {
                return;
            }

            Graphics::RmlUi::ElementIdentifier const elementId(element);
            auto const context = interface.getRmlElementContextAndScope(elementId);
            if (!context) {
                return;
            }
            if (context->ctxScope.hasDummyScope()) {
                capture.warning.println("Failed to evaluate expression, a context member has a dummy scope!");
                return;
            }

            // Capture only after parsing has populated the element's children.
            auto it = expressions.find(element);
            if (it == expressions.end()) {
                it = expressions.try_emplace(element, element->GetInnerRML()).first;
            }
            auto evaluated = it->second.expression.eval(context->ctxScope);
            if (it->second.lastResult == evaluated) {
                return;
            }

            element->SetInnerRML(evaluated);
            // Destruction callbacks may modify the cache, so reacquire the entry.
            if (auto const updated = expressions.find(element); updated != expressions.end()) {
                updated->second.lastResult = std::move(evaluated);
            }
        });
    }
}

} // namespace Nebulite::Module::RmlUi
