//------------------------------------------
// Includes

// Standard library
#include <string>

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Interaction/RmlUi/Attribute/OnDestroy.hpp"
#include "Nebulite/Interaction/RmlUi/BridgeEntry.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Attribute {

void OnDestroy::processTrigger(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, Rml::Element* element) {
    if (!element) return;
    if (!hasSupportedAttribute(element)) return;
    if (std::string const tag = element->GetTagName(); tag == "rml" || tag == "head" || tag == "body") {
        capture.warning.println("Unsupported EventBridge invocation position at tag: ", tag, ". Tags rml, head and body are not supported!");
        capture.warning.println("Please place the tag in a separate div inside the body tag.");
        return;
    }
    BridgeEntry<OnDestroy> const entry(element);
    entry.apply(manager, capture, element);
}

} // namespace Nebulite::Interaction::RmlUi::Attribute
