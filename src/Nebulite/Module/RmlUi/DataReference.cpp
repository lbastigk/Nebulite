//------------------------------------------
// Includes

// Standard library
#include <cstdint> // NOLINT
#include <memory>
#include <ranges>
#include <string>
#include <utility>

// External
#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

// Nebulite
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/ElementVisibility.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Module/RmlUi/Conditional.hpp"
#include "Nebulite/Module/RmlUi/DataReference.hpp"
#include "Nebulite/Utility/Coordination/TimedRoutine.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

DataReference::DataReference(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c, i) {
    evaluationRoutine = std::make_unique<Utility::Coordination::TimedRoutine>(
        [this] {
            updateDataValues();
        },
        10, // ms
        Utility::Coordination::TimedRoutine::ConstructionMode::startImmediately
    );
}

bool DataReference::hasSupportedAttribute(Rml::Element* element) {
    return element->GetAttribute(dataValue) || element->GetAttribute(dataIf);
}

void DataReference::update() {
    evaluationRoutine->update();
}

void DataReference::OnElementCreate(Rml::Element* element) {
    // Normalize bound data value
    registerDataValue(element);
}

void DataReference::OnElementDestroy(Rml::Element* element) {
    // TODO: Measure binding growth across document reopen cycles and define safe retirement.
    //       registeredStrings backs RmlUi bindings; do not erase storage while bindings may reference it.
    if (Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(element)) {
        Graphics::RmlUi::ElementIdentifier const id(element);
        registeredEntries.erase(id);
    }
}

//----------------------------------------------

void DataReference::registerDataValue(Rml::Element* element) {
    for (auto const& attribute : {dataValue, dataIf}) {
        std::string const backupAttribute = "__backup__" + std::string(attribute);
        auto const* rmlValue = element->GetAttribute(attribute);
        auto const* rmlBackupValue = element->GetAttribute(backupAttribute);
        if (!rmlValue) continue;
        if (std::string(attribute) == dataIf && Conditional::hasSupportedAttribute(element)) {
            capture.error.println("Cannot combine 'if' and 'data-if' on the same element. Remove one of the attributes.");
            element->RemoveAttribute(dataIf);
            continue;
        }
        if (rmlValue->GetType() == Rml::Variant::STRING) {
            // Get either from backup or directly
            auto attributeValue = std::string(rmlValue->Get<Rml::String>());
            if (!rmlBackupValue) {
                element->SetAttribute(backupAttribute, attributeValue);
            }
            else {
                attributeValue = rmlBackupValue->Get<Rml::String>();
            }

            // Normalize value + unique element id
            auto id = Graphics::RmlUi::ElementIdentifier(element);
            std::string const normalized = "ID__" + std::string(id) + "__VALUE__" + normalize(attributeValue);

            // Create entry + value
            auto entry = std::make_unique<RegisteredEntry>();
            entry->targetType = Interaction::ContextDeriver::getTypeFromString(attributeValue);
            entry->key = Data::ScopedKey(Interaction::ContextDeriver::stripContext(attributeValue));
            entry->normalizedValue = normalized;
            entry->element = element;
            entry->attribute = attribute;
            entry->previousRmlValue = "";
            entry->previousDocumentValue = "";
            entry->isNewEntry = true;
            if (std::string(attribute) == dataIf) {
                element->RemoveAttribute(attribute);
            }
            else {
                element->SetAttribute(attribute, normalized);
            }

            // Add Entry
            registeredEntries.emplace(id, std::move(entry));
            if (std::string(attribute) != dataIf && registeredStrings.find(normalized) == registeredStrings.end()) {
                auto const result = registeredStrings.emplace(normalized, std::make_unique<Rml::String>());
                interface.bindVariable(normalized, result.first->second.get());
            }
        }
    }
}

void DataReference::updateDataValues() {
    for (auto const& document : interface.getOpenedDocuments()) {
        Graphics::RmlUi::Interface::updateElement(document, [&](Rml::Element* element, Rml::Element* /*parent*/) {
            if (Graphics::RmlUi::ElementIdentifier::hasElementIdentifier(element)) {
                Graphics::RmlUi::ElementIdentifier const id(element);
                updateRegisteredValues(id, element);
            }
        });
    }
}

void DataReference::updateRegisteredValues(Graphics::RmlUi::ElementIdentifier const& id, Rml::Element* element){
    if (!element) return;

    auto const idContext = interface.getRmlElementContextAndScope(id);
    auto const docContext = interface.getRmlDocumentContextAndScope(element->GetOwnerDocument());
    if (!idContext && !docContext) return;

    // Update all registered entries
    if (auto const it = registeredEntries.find(id); it != registeredEntries.end()){
        // Check if a dummy scope is registered
        auto const& ctxScope = idContext ? idContext.value().ctxScope : docContext.value().ctxScope;
        if (ctxScope.hasDummyScope()) {
            capture.warning.println("Failed to update data reference, a context member has a dummy scope!");
            registeredEntries.erase(id);
            return;
        }

        // Check if the owner has a data model
        if (!element->GetDataModel()) {
            capture.error.println("Failed to update data reference: ", Interaction::ContextDeriver::typeToString(it->second->targetType), ":", it->second->key.view().toString());
            capture.error.println("element has no data model! Please add 'data-model=\"", Graphics::RmlUi::Interface::dataModelName,"\"' to the body tag.");
            registeredEntries.erase(id);
            return;
        }

        // Get entry and target
        auto const& entry = it->second;
        auto const targetCheck = ctxScope.getTargetFromType(entry->targetType);
        if (!targetCheck) {
            capture.warning.println("Failed to update data reference, target is not available in context!");
            return;
        }
        auto& target = targetCheck.value().get();

        if (entry->attribute == dataIf) {
            bool const show = target.get<bool>(entry->key).value_or(false);
            Graphics::RmlUi::setElementVisibility(*entry->element, show, entry->visibility);
            return;
        }

        // Check if entry is new, set necessary attributes from context
        if (entry->isNewEntry) {
            entry->isNewEntry = false;
            entry->element->SetAttribute("value", target.get<std::string>(entry->key).value_or(""));
            entry->element->GetOwnerDocument()->UpdateDocument();
            return;
        }

        // Now we can actually synchronize the values
        synchronizeEntry(entry, target);
    }
}

void DataReference::synchronizeEntry(std::unique_ptr<RegisteredEntry> const& entry, Data::JsonScope& target){
    // Determine data flow...
    auto const registered = registeredStrings.find(entry->normalizedValue);
    if (registered == registeredStrings.end()) {
        return;
    }
    auto& currentRml = *registered->second;
    auto const& previousRml = entry->previousRmlValue;
    auto const currentDocument = target.get<std::string>(entry->key).value_or("");
    auto const& previousDocument = entry->previousDocumentValue;

    // 1.) rml -> document
    if (currentRml != previousRml) {
        target.set<std::string>(entry->key, currentRml);
        entry->previousRmlValue = currentRml;
        entry->previousDocumentValue = currentRml;
    }
    // 2.) document -> rml
    else if (currentDocument != previousDocument) {
        entry->element->SetAttribute("value", currentDocument);
        currentRml = currentDocument;
        entry->previousRmlValue = currentDocument;
        entry->previousDocumentValue = currentDocument;
        entry->element->GetOwnerDocument()->UpdateDocument();
    }
}

std::string DataReference::normalize(std::string const& key) {
    auto view = key
        | std::views::transform([](char const c) -> std::string {
            // NOLINTNEXTLINE
            if (std::isalnum(static_cast<unsigned char>(c))) {
                return std::string{c};
            }
            if (c == '_') {
                return "_";
            }
            // Replace non-alphanumeric characters with their ASCII value
            return "__" + std::to_string(static_cast<std::uint8_t>(c)) + "__";
        })
        | std::views::join;

    return std::ranges::to<std::string>(view);
}

} // namespace Nebulite::Module::RmlUi
