#ifndef NEBULITE_INTERACTION_RMLUI_ATTRIBUTECOMMAND_HPP
#define NEBULITE_INTERACTION_RMLUI_ATTRIBUTECOMMAND_HPP

//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>

// External
#include <SDL3/SDL_events.h>

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
} // namespace Rml

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {
/**
 * @class AttributeCommand
 * @brief Identifies a trigger's action attributes and handles relevant RmlUi callbacks.
 */
class AttributeCommand {
public:
    /**
     * @brief Destroys the attribute command.
     */
    virtual ~AttributeCommand() = default;

    /**
     * @brief Disallows copying attribute commands.
     */
    AttributeCommand(AttributeCommand const&) = delete;

    /**
     * @brief Disallows copy assignment.
     */
    AttributeCommand& operator=(AttributeCommand const&) = delete;

    /**
     * @brief Disallows moving attribute commands.
     */
    AttributeCommand(AttributeCommand&&) = delete;

    /**
     * @brief Disallows move assignment.
     */
    AttributeCommand& operator=(AttributeCommand&&) = delete;

    /**
     * @brief Checks whether the element has any action attribute for this trigger.
     * @param element Non-null element to inspect.
     * @return True if at least one supported attribute is present, regardless of its value.
     */
    [[nodiscard]] bool hasSupportedAttribute(Rml::Element* element) const;

    /**
     * @brief Returns the ruleset action attribute name.
     */
    [[nodiscard]] std::string const& rulesetAttribute() const [[clang::lifetimebound]] {
        return rulesetName;
    }

    /**
     * @brief Returns the parse action attribute name.
     */
    [[nodiscard]] std::string const& parseAttribute() const [[clang::lifetimebound]] {
        return parseName;
    }

    /**
     * @brief Returns the special action attribute name.
     */
    [[nodiscard]] std::string const& specialAttribute() const [[clang::lifetimebound]] {
        return specialName;
    }

    /**
     * @brief Handles an SDL input event, if relevant to this trigger.
     * @param manager RmlUi interface used to resolve context and execute actions.
     * @param capture Capture used for warnings and errors.
     * @param event SDL event to inspect.
     * @param keyModifiers RmlUi keyboard modifiers.
     * @param focusElement Focused element, or nullptr if unavailable.
     */
    virtual void onInput(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, SDL_Event const& event, int keyModifiers, Rml::Element* focusElement) const;

    /**
     * @brief Handles element destruction, if relevant to this trigger.
     * @param manager RmlUi interface used to resolve context and execute actions.
     * @param capture Capture used for warnings and errors.
     * @param element Element being destroyed.
     */
    virtual void onElementDestroy(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture, Rml::Element* element) const;

    /**
     * @brief Handles a module update, if relevant to this trigger.
     * @param manager RmlUi interface used to resolve context and execute actions.
     * @param capture Capture used for warnings and errors.
     */
    virtual void onUpdate(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& capture) const;

protected:
    /**
     * @brief Builds the action attribute names for a trigger.
     * @param trigger Trigger name, such as "onClick".
     */
    explicit AttributeCommand(std::string_view trigger);

private:
    std::string rulesetName;
    std::string parseName;
    std::string specialName;
};
} // namespace Nebulite::Interaction::RmlUi
#endif // NEBULITE_INTERACTION_RMLUI_ATTRIBUTECOMMAND_HPP
