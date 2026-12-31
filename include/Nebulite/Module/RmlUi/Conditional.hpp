#ifndef NEBULITE_MODULE_RMLUI_CONDITIONAL_HPP
#define NEBULITE_MODULE_RMLUI_CONDITIONAL_HPP

//------------------------------------------
// Includes

// External
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/ElementVisibility.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
} // namespace Rml

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

//------------------------------------------
namespace Nebulite::Module::RmlUi {
/**
 * @class Conditional
 * @brief Tracks and evaluates the Nebulite "if" directive on RmlUi elements.
 */
class Conditional final : public Base::RmlUiModule {
public:
    explicit Conditional(Utility::Io::Capture& capture, Graphics::RmlUi::Interface& interface);

    /**
     * @brief Checks whether an element has the conditional directive.
     * @param element Non-null element to inspect.
     * @return True if the element has an "if" attribute.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element const* element);

    /**
     * @brief Updates the display of registered elements using their current contexts.
     */
    void update() override;

    /**
     * @brief Registers an element with an "if" attribute.
     * @param element Created element, or nullptr to skip registration.
     */
    void OnElementCreate(Rml::Element* element) override;

    /**
     * @brief Removes a registered element when it is destroyed.
     * @param element Destroyed element, or nullptr to skip removal.
     */
    void OnElementDestroy(Rml::Element* element) override;

private:
    static auto constexpr attributeName = "if";

    /**
     * @struct RegisteredEntry
     * @brief Stores a conditional expression and the element's visibility state.
     */
    struct RegisteredEntry {
        Rml::Element* element;
        Interaction::Logic::Expression condition;
        Graphics::RmlUi::ElementVisibilityState visibility;

        /**
         * @brief Evaluates the condition and updates the element's display.
         * @param interface RmlUi interface used to resolve the element context.
         */
        void resolve(Graphics::RmlUi::Interface& interface);
    };

    absl::flat_hash_map<Rml::Element*, RegisteredEntry> registeredEntries;
};
} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_CONDITIONAL_HPP
