//------------------------------------------
// Includes

// Standard Library
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Element.h>
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Module/RmlUi/Reflection.hpp"
#include "Nebulite/Utility/Coordination/TimedRoutine.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

Reflection::Reflection(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c, i) {
    evaluationRoutine = std::make_unique<Utility::Coordination::TimedRoutine>(
        [this] {
            removeDeletedElements();
            reflect();
        },
        static_cast<size_t>(1000.0 / 144.0), // ms
        Utility::Coordination::TimedRoutine::ConstructionMode::startImmediately
    );
}

bool Reflection::hasSupportedAttribute(Rml::Element* element) {
    return element->GetAttribute(reflectAttribute) || element->GetAttribute(reflectOnceAttribute);
}

void Reflection::update() {
    evaluationRoutine->update();
}

void Reflection::OnElementCreate(Rml::Element* element) {
    if (!element) return;

    auto const addToList = [&](std::string const& attribute, std::vector<std::pair<Rml::Element*, std::unique_ptr<ReflectionEntry>>>& list) {
        if (element->GetAttribute(attribute)) {
            auto const expression = std::string(element->GetAttribute(attribute)->Get<Rml::String>());
            if (expression.empty()) {
                capture.warning.println("Element has empty reflection expression, skipping reflection.");
                return;
            }
            list.emplace_back(
                element,
                std::make_unique<ReflectionEntry>(expression, element)
            );
        }
    };

    addToList(reflectAttribute, toAdd.reflections);
    addToList(reflectOnceAttribute, toAdd.reflectOnce);
}

void Reflection::OnElementDestroy(Rml::Element* element) {
    if (!element) return;
    if (auto const it = reflections.find(element); it != reflections.end()) {
        if (it->second) it->second->markedForDeletion = true;
    }
}

void Reflection::OnDocumentLoad(Rml::ElementDocument* document) {
    reflectionResults.emplace(document, absl::flat_hash_map<Rml::Element*, std::unique_ptr<Data::Json>>{});
}

void Reflection::OnDocumentUnload(Rml::ElementDocument* document) {
    if (auto const it = reflectionResults.find(document); it != reflectionResults.end()) {
        for (auto& [element, result] : it->second) {
            retiredResults.emplace_back(std::move(result));
        }
        reflectionResults.erase(it);
    }
}

void Reflection::beforeContextUpdate() {
    // Documents unloaded during the context update are only destroyed by the next one, so they stay retired.
    releasableResults = std::move(retiredResults);
    retiredResults.clear();
}

void Reflection::afterContextUpdate() {
    releasableResults.clear();
}

void Reflection::removeDeletedElements(){
    std::vector<Rml::Element*> elementsToRemove;
    for (auto& [element, entry] : reflections) {
        if (!entry || entry->markedForDeletion) {
            elementsToRemove.emplace_back(element);
        }
    }
    for (auto const& elementToRemove : elementsToRemove) {
        reflections.erase(elementToRemove);
    }
}

//----------------------------------------------

void Reflection::reflect(){
    // Add new reflections
    for (auto& [element, entry] : toAdd.reflections) {
        reflections.emplace(element, std::move(entry));
    }
    toAdd.reflections.clear();
    for (auto& [element, entry] : toAdd.reflectOnce) {
        reflectOnce.emplace_back(element, std::move(entry));
    }
    toAdd.reflectOnce.clear();

    // Reflect
    for (auto& [element, entry] : reflections) {
        reflectElement(element, entry);
    }
    for (auto& [element, entry] : reflectOnce) {
         reflectElement(element, entry);
    }
    reflectOnce.clear();
}

Data::Json& Reflection::evaluateReflectionList(std::unique_ptr<ReflectionEntry> const& entry, Rml::Element* element, Interaction::ContextScope const& scope){
    auto* const elementDocument = element->GetOwnerDocument();
    if (reflectionResults[elementDocument].find(element) == reflectionResults[elementDocument].end()) {
        reflectionResults[elementDocument][element] = std::make_unique<Data::Json>();
    }
    auto const& reflectionList = reflectionResults[elementDocument][element];
    *reflectionList = entry->reflectionListExpression.evalAsJson(scope);
    return *reflectionList;
}

void Reflection::setIdentifiers(Rml::Element* element, Graphics::RmlUi::ElementIdentifier const& id) {
    Graphics::RmlUi::ElementIdentifier::forceElementIdentifier(element, id);
    for (int j = 0; j < element->GetNumChildren(); ++j) {
        setIdentifiers(element->GetChild(j), id);
    }
}

void Reflection::setReflectionScopes(Data::Json& reflectionList, std::unique_ptr<ReflectionEntry> const& entry, Rml::Element const* element, Graphics::RmlUi::Interface::ContextAndScope const& contextAndScope) const {
    auto const childrenCount = static_cast<size_t>(element->GetNumChildren());
    std::size_t idsIndex = 0;

    while (entry->allocatedIds.size() < childrenCount) {
        entry->allocatedIds.emplace_back(Graphics::RmlUi::ElementIdentifier::newIdentifier());
    }

    std::size_t jsonIndex = 0;
    for (std::size_t i = 0; i < childrenCount; ++i) {
        auto* const child = element->GetChild(static_cast<int>(i));
        if (auto const* value = child->GetAttribute("reflectionIndex"); value) {
            jsonIndex = static_cast<size_t>(value->Get<int>());
            continue; // The div that holds the reflection index does not need context/scope.
        }

        std::string const childKey = Data::ScopedKey().addIndex(jsonIndex).toString();
        auto& newScope = reflectionList.shareManagedScope(childKey);

        // Keep nearly all context and contextScope the same, but modify scope of self
        Interaction::ContextScope const childContextScope{
            {
                .self = newScope,
                .other = contextAndScope.ctxScope.other,
                .global = contextAndScope.ctxScope.global,
            },
        };

        auto const& allocatedId = entry->allocatedIds[idsIndex];
        setIdentifiers(child, allocatedId);
        auto const identifier = Graphics::RmlUi::ElementIdentifier(allocatedId);
        interface.setRmlElementContextAndScope(identifier, {.ctx=contextAndScope.ctx, .ctxScope=childContextScope});
        idsIndex++;
    }
}

void Reflection::reflectElement(Rml::Element* element, std::unique_ptr<ReflectionEntry> const& entry) {
    if (!element) return;
    if (!entry) return;
    if (entry->markedForDeletion) return;

    // Get context and scope of this reflection
    auto const contextAndScope = [&](Rml::Element const* e) -> std::optional<Graphics::RmlUi::Interface::ContextAndScope> {
        if (Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(e)) {
            // TODO: Define nested-reflection scope/lifecycle semantics before supporting it;
            //       until then, reject with a captured diagnostic rather than an exception.
            // If a reflection element already has an element identifier, it's likely that this is the result of a nested reflection.
            // At the moment, this is not supported.
            throw std::logic_error("Nested reflection is not supported. Use JSON-Transformations on the outer reflection to mimic the inner one.");
        }
        if (auto const ownerContextAndScope = interface.getRmlDocumentContextAndScope(e->GetOwnerDocument()); ownerContextAndScope) {
            return ownerContextAndScope;
        }
        return std::nullopt;
    }(element);
    if (!contextAndScope) {
        return;
    }

    // Get reflection result, must be an array to iterate over its members
    auto& reflectionList = evaluateReflectionList(entry, element, contextAndScope.value().ctxScope);
    if (auto const type = reflectionList.memberType(""); type != Data::JsonMetadata::KeyType::array) {
        capture.warning.println("Reflection expression '", entry->reflectionListExpression.getFullExpression() ,"' did not evaluate to an array. Skipping reflection.");
        capture.warning.println("Result: " + reflectionList.serialize());
        capture.warning.println("Self scope provided: ", contextAndScope.value().ctxScope.self.serialize() );
        // TODO: Replace process termination with a captured error and safe rejection.
        //       Add a non-array regression that verifies survival and subsequent valid updates.
        std::abort();
    }

    // Combine inner RMLs and replace the referenceIdentifierAttribute with a unique id
    // The generated RML only depends on the template and the amount of entries, the values are filled in by other modules.
    // Rebuilding unchanged elements would reset their scroll position, focus and hover state, and could swallow clicks.
    if (entry->rmlValue.empty()) {
        entry->rmlValue = element->GetInnerRML();
    }
    auto const size = reflectionList.memberSize("");
    if (entry->renderedSize != size) {
        std::string newRml;
        for (std::size_t i = 0; i < size; ++i) {
            // Helps keeping track of the current index. Earlier versions relied on the fact that repeating the inner rml
            // means we can just increase the index every n elements, where n is the amount of elements per reflection entry.
            // But this approach limits our reflection abilities.
            // Later on we might wish to do nested reflections where the amount of elements per entry isn't guaranteed to be the same.
            // The dummy-element-approach addresses this problem
            newRml += "<div reflectionIndex=\"" + std::to_string(i) + "\"></div>";
            newRml += entry->rmlValue;
        }
        element->SetInnerRML(newRml);
        entry->renderedSize = size;
    }
    if (size == 0) return;
    setReflectionScopes(reflectionList, entry, element, contextAndScope.value());
}

} // namespace Nebulite::Module::RmlUi
