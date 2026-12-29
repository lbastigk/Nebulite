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

/**
 * @class Special
 * @brief Stores a supported RmlUi-specific special action.
 */
class Special {
    /**
     * @enum Type
     * @brief Supported special action kinds.
     */
    enum class Type : std::uint8_t {
        blurElement,
        deleteDocument,
    };

    /**
     * @brief Creates an action of the specified kind.
     * @param value Special action kind.
     */
    explicit Special(Type value) : action(value) {}

public:
    /**
     * @brief Looks up a special action by its attribute value.
     * @param name Supported action name.
     * @return The action, or std::nullopt if the name is not supported.
     */
    static std::optional<Special> fromString(std::string_view name);

    /**
     * @brief Blurs the element or removes the document, depending on the action.
     * @param manager RmlUi interface used to remove documents.
     * @param element Element to blur; nullptr makes a blur action a no-op.
     * @param document Document to remove; nullptr makes a removal action a no-op.
     */
    void apply(Graphics::RmlUi::Interface& manager, Rml::Element* element, Rml::ElementDocument* document) const;

private:
    Type action;
};

} // namespace Nebulite::Interaction::RmlUi::Action
#endif // NEBULITE_INTERACTION_RMLUI_ACTION_SPECIAL_HPP
