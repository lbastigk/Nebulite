//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <string_view>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/Renderer.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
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

RmlUi::RmlUi(ConstructorParams const& params) : DomainModule(params) {
    bindCategory(uiName, uiDesc);
    bindCategory(uiDocumentName, uiDocumentDesc);
    bindFunction(&RmlUi::listDocuments, listDocumentsName, listDocumentsDesc);
    bindFunction(&RmlUi::loadDocument, loadDocumentName, loadDocumentDesc);
    bindFunction(&RmlUi::removeDocument, removeDocumentName, removeDocumentDesc);
}

} // namespace Nebulite::Module::Domain::Renderer
