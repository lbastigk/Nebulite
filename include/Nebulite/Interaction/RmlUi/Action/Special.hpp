#ifndef NEBULITE_INTERACTION_RMLUI_ACTION_SPECIAL_HPP
#define NEBULITE_INTERACTION_RMLUI_ACTION_SPECIAL_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstdint>
#include <optional>
#include <string_view>

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
class ElementDocument;
} // namespace Rml

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Action {

class Special {
    enum class Type : std::uint8_t {
        blurElement,
        deleteDocument,
    };

    explicit Special(Type value) : action(value) {}

public:
    static std::optional<Special> fromString(std::string_view name);

    void apply(Graphics::RmlUi::Interface& manager, Rml::Element* element, Rml::ElementDocument* document) const;

private:
    Type action;
};

} // namespace Nebulite::Interaction::RmlUi::Action
#endif // NEBULITE_INTERACTION_RMLUI_ACTION_SPECIAL_HPP
