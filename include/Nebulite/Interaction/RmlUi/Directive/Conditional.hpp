#ifndef NEBULITE_INTERACTION_RMLUI_DIRECTIVE_CONDITIONAL_HPP
#define NEBULITE_INTERACTION_RMLUI_DIRECTIVE_CONDITIONAL_HPP

//------------------------------------------
// Includes

// External
#include <RmlUi/Core/StyleTypes.h>
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Interaction/Logic/Expression.hpp"

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
} // namespace Rml

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Directive {
/**
 * @class Conditional
 * @brief Tracks and evaluates the Nebulite "if" directive on RmlUi elements.
 */
class Conditional {
public:
    /**
     * @brief Checks whether an element has the conditional directive.
     * @param element Non-null element to inspect.
     * @return True if the element has an "if" attribute.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element const* element);

    /**
     * @brief Updates the display of registered elements using their current contexts.
     * @param interface RmlUi interface used to resolve element contexts.
     */
    void update(Graphics::RmlUi::Interface& interface);

    /**
     * @brief Registers an element with an "if" attribute.
     * @param element Created element, or nullptr to skip registration.
     */
    void onElementCreate(Rml::Element* element);

    /**
     * @brief Removes a registered element when it is destroyed.
     * @param element Destroyed element, or nullptr to skip removal.
     */
    void onElementDestroy(Rml::Element* element);

private:
    static auto constexpr attributeName = "if";

    /**
     * @struct RegisteredEntry
     * @brief Stores a conditional expression and the element's original display.
     */
    struct RegisteredEntry {
        Rml::Element* element;
        Rml::Style::Display originalDisplay;
        Logic::Expression condition;

        /**
         * @brief Evaluates the condition and updates the element's display.
         * @param interface RmlUi interface used to resolve the element context.
         */
        void resolve(Graphics::RmlUi::Interface& interface) const;

        /**
         * @brief Hides the element.
         */
        void hideElement() const;

        /**
         * @brief Restores the element's original display.
         */
        void showElement() const;
    };

    absl::flat_hash_map<Rml::Element*, RegisteredEntry> registeredEntries;
};
} // namespace Nebulite::Interaction::RmlUi::Directive
#endif // NEBULITE_INTERACTION_RMLUI_DIRECTIVE_CONDITIONAL_HPP
