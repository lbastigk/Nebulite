//------------------------------------------
// Includes

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/DataReference.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

DataReference::DataReference(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i)
    : RmlUiModule(c,i), directive(c,i) {}

void DataReference::update() {
    directive.update();
}

void DataReference::OnElementCreate(Rml::Element* element) {
    directive.onElementCreate(element);
}

void DataReference::OnElementDestroy(Rml::Element* element) {
    directive.onElementDestroy(element);
}

} // namespace Nebulite::Module::RmlUi
