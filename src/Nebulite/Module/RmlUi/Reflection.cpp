//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/Reflection.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

Reflection::Reflection(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i)
    : RmlUiModule(c,i), directive(c,i) {}

void Reflection::update() {
    directive.update();
}

void Reflection::beforeContextUpdate() {
    directive.beforeContextUpdate();
}

void Reflection::afterContextUpdate() {
    directive.afterContextUpdate();
}

void Reflection::OnElementCreate(Rml::Element* element) {
    directive.onElementCreate(element);
}

void Reflection::OnElementDestroy(Rml::Element* element) {
    directive.onElementDestroy(element);
}

void Reflection::OnDocumentLoad(Rml::ElementDocument* document) {
    directive.onDocumentLoad(document);
}

void Reflection::OnDocumentUnload(Rml::ElementDocument* document) {
    directive.onDocumentUnload(document);
}

} // namespace Nebulite::Module::RmlUi
