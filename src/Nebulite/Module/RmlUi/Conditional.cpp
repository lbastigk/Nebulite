//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/Conditional.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

Conditional::Conditional(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i) : RmlUiModule(c,i) {}

void Conditional::update() {
    directive.update(interface);
}

void Conditional::OnElementCreate(Rml::Element* element) {
    directive.onElementCreate(element);
}

void Conditional::OnElementDestroy(Rml::Element* element) {
    directive.onElementDestroy(element);
}

} // namespace Nebulite::Module::RmlUi
