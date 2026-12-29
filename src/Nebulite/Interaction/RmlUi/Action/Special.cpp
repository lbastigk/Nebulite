//------------------------------------------
// Includes

// Standard library
#include <initializer_list>
#include <optional>
#include <string_view>
#include <utility>

// External
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/RmlUi/Action/Special.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Action {

std::optional<Special> Special::fromString(std::string_view const name) {
    static auto constexpr supported = {
        std::make_pair("blurElement", Type::blurElement),
        std::make_pair("deleteDocument", Type::deleteDocument),
    };
    for (auto const& [supportedName, action] : supported) {
        if (name == supportedName) {
            return Special(action);
        }
    }
    return std::nullopt;
}

void Special::apply(Graphics::RmlUi::Interface& manager, Rml::Element* element, Rml::ElementDocument* document) const {
    switch (action) {
    case Type::blurElement:
        if (element) element->Blur();
        break;
    case Type::deleteDocument:
        if (document) manager.removeDocument(document);
        break;
    default:
        std::unreachable();
    }
}

} // namespace Nebulite::Interaction::RmlUi::Action
