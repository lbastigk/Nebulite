//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
#include "Nebulite/Module/RmlUi/ExpressionManager.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {

ExpressionManager::ExpressionManager(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i)
    : RmlUiModule(c,i), directive(c,i) {}

void ExpressionManager::update() {
    directive.update();
}

void ExpressionManager::OnElementDestroy(Rml::Element* element) {
    directive.onElementDestroy(element);
}

} // namespace Nebulite::Module::RmlUi
