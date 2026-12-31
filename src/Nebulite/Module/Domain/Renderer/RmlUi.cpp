//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <string>
#include <string_view>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/ComputedValues.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/ID.h>
#include <RmlUi/Core/Property.h>
#include <RmlUi/Core/StyleTypes.h>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/Renderer.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/ElementVisibility.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"
#include "Nebulite/Module/Domain/Renderer/RmlUi.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::Renderer {

Constants::Event RmlUi::updateHook() {
    moduleScope.set<size_t>(Key::openedDocuments, Graphics::RmlUi::Interface::instance().countOpenedDocuments());
    moduleScope.set<size_t>(Key::usedElementIds, Graphics::RmlUi::ElementIdentifier::getCount());
    return Constants::Event::success;
}

Constants::Event RmlUi::listDocuments(Utility::Args::SegmentedStringView const& /*args*/, Interaction::Context const& /*ctx*/, Interaction::ContextScope const& /*ctxScope*/) const {
    auto const& documents = Graphics::RmlUi::Interface::instance().listOpenedDocuments();
    domain.capture.log.println("Currently loaded RmlUI documents from any domain: ");
    for (auto const& [ownerId, name] : documents) {
        domain.capture.log.println(" - Owner Domain ID: ", ownerId, ", Document Name: '", name, "'");
    }
    return Constants::Event::success;
}

Constants::Event RmlUi::loadDocument(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) const {
    if (args.size() < 3) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    auto const& name = args[1];
    auto const path = args.recombineSubspan(2);
    if (!Graphics::RmlUi::Interface::instance().loadDocument(name, path, ctx, ctxScope)) {
        domain.capture.warning.println("Failed to load document: '", path, "'. Either the owner already has a document with the same name, or the file could not be loaded. Please check the name and path, and try again.");
        return Constants::Event::warning;
    }
    return Constants::Event::success;
}

Constants::Event RmlUi::removeDocument(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& /*ctxScope*/) const {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }
    if (auto const& name = args[1]; !Graphics::RmlUi::Interface::instance().removeDocument(ctx.self.getId(), name)) {
        domain.capture.warning.println("Failed to remove document: '", name, "'. Either the owner does not have a document with this name, or there was an issue removing the document. Please check the name, and try again.");
        domain.capture.warning.println("Ensure that the context self is the actual owner of the document!");
        return Constants::Event::warning;
    }
    return Constants::Event::success;
}

Constants::Event RmlUi::inspectElement(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope) const {
    if (args.size() < 7) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (args.size() > 9) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    // TODO: this inspection should be wrapped in a method in Utility::Args::SegmentedStringView
    //       it should verify that only the given arguments exist
    //       with some way to flag certain args as optional
    //       + a way of ensuring they aren't empty, if required
    if (args.size() != 7 && args.size() != 9) {
        domain.capture.warning.println("Failed to inspect element: each argument requires a name and a value.");
        return Constants::Event::warning;
    }
    for (size_t i = 1; i < args.size(); i += 2) {
        if (args[i] != "--document" && args[i] != "--id" && args[i] != "--result" && args[i] != "--attribute") {
            domain.capture.warning.println("Failed to inspect element: unknown argument '", args[i], "'.");
            return Constants::Event::warning;
        }
        if (args[i + 1].empty() || args[i + 1].starts_with("--")) {
            domain.capture.warning.println("Failed to inspect element: argument '", args[i], "' requires a value.");
            return Constants::Event::warning;
        }
    }
    auto const name = args.getNamedArgument<"--document">();
    auto const elementId = args.getNamedArgument<"--id">();
    auto const resultKey = args.getNamedArgument<"--result">();
    auto const attributeName = args.getNamedArgument<"--attribute">();
    if (name.empty() || elementId.empty() || resultKey.empty()) {
        domain.capture.warning.println("Failed to inspect element: --document, --id and --result each require a value.");
        return Constants::Event::warning;
    }
    if (args.size() == 9 && attributeName.empty()) {
        domain.capture.warning.println("Failed to inspect element: the optional argument must be --attribute <name>.");
        return Constants::Event::warning;
    }
    auto* const document = Graphics::RmlUi::Interface::instance().getDocument(ctx.self.getId(), name);
    if (!document) {
        domain.capture.warning.println("Failed to inspect element: the context self does not own a document named '", name, "'.");
        return Constants::Event::warning;
    }

    auto const key = ctxScope.self.getRootScope().addMember(resultKey);
    ctxScope.self.removeMember(key); // Drop fields of a previous inspection
    auto* const element = document->GetElementById(Rml::String(elementId));
    ctxScope.self.set(key.addMember("exists"), element != nullptr);
    if (!element) {
        return Constants::Event::success;
    }

    ctxScope.self.set(key.addMember("tagName"), std::string(element->GetTagName()));
    ctxScope.self.set(key.addMember("innerRml"), std::string(element->GetInnerRML()));
    if (!attributeName.empty()) {
        auto const* const attribute = element->GetAttribute(Rml::String(attributeName));
        ctxScope.self.set(key.addMember("attributeExists"), attribute != nullptr);
        if (attribute) {
            Rml::String attributeValue;
            if (!attribute->GetInto(attributeValue)) {
                domain.capture.warning.println("Failed to inspect element: attribute '", attributeName, "' cannot be converted to a string.");
                return Constants::Event::warning;
            }
            ctxScope.self.set(key.addMember("attributeValue"), std::string(attributeValue));
        }
    }
    ctxScope.self.set(key.addMember("visible"), Graphics::RmlUi::isElementDisplayed(*element));
    ctxScope.self.set(key.addMember("selfVisible"), element->GetComputedValues().display() != Rml::Style::Display::None);
    if (auto const* const display = element->GetProperty(Rml::PropertyId::Display)) {
        ctxScope.self.set(key.addMember("display"), std::string(display->ToString()));
    }
    auto const& localProperties = element->GetLocalStyleProperties();
    if (auto const display = localProperties.find(Rml::PropertyId::Display); display != localProperties.end()) {
        ctxScope.self.set(key.addMember("inlineDisplay"), std::string(display->second.ToString()));
    }
    return Constants::Event::success;
}

RmlUi::RmlUi(ConstructorParams const& params) : DomainModule(params) {
    bindCategory(uiName, uiDesc);
    bindCategory(uiDocumentName, uiDocumentDesc);
    bindCategory(uiDebugName, uiDebugDesc);
    bindCategory(uiDebugElementName, uiDebugElementDesc);
    bindFunction(&RmlUi::inspectElement, inspectElementName, inspectElementDesc);
    bindFunction(&RmlUi::listDocuments, listDocumentsName, listDocumentsDesc);
    bindFunction(&RmlUi::loadDocument, loadDocumentName, loadDocumentDesc);
    bindFunction(&RmlUi::removeDocument, removeDocumentName, removeDocumentDesc);
}

} // namespace Nebulite::Module::Domain::Renderer
