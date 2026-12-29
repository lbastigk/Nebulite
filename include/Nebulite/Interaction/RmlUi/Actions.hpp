#ifndef NEBULITE_INTERACTION_RMLUI_ACTIONS_HPP
#define NEBULITE_INTERACTION_RMLUI_ACTIONS_HPP

//------------------------------------------
// Includes

// Standard library
#include <optional>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Element.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/RmlUi/Action/InvokeRuleset.hpp"
#include "Nebulite/Interaction/RmlUi/Action/ParseString.hpp"
#include "Nebulite/Interaction/RmlUi/Action/Special.hpp"
#include "Nebulite/Interaction/RmlUi/AttributeCommand.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi {

/**
 * @class Actions
 * @brief Stores the actions specified on an element for a trigger.
 */
class Actions {
public:
    /**
     * @brief Reads the trigger's action attributes from an element.
     * @param element Non-null element whose attributes provide the actions.
     * @param trigger Attribute command identifying the trigger.
     */
    Actions(Rml::Element* element, AttributeCommand const& trigger) {
        if (auto const* var = element->GetAttribute(trigger.rulesetAttribute()); var) {
            invokeRuleset.emplace(var->Get<Rml::String>());
        }
        if (auto const* val = element->GetAttribute(trigger.parseAttribute()); val) {
            parseString.emplace(val->Get<Rml::String>());
        }
        if (auto const* val = element->GetAttribute(trigger.specialAttribute()); val) {
            specialAction = Action::Special::fromString(val->Get<Rml::String>());
        }
    }

    /**
     * @brief Applies the ruleset, parse, and special actions in that order, if present.
     * @param manager RmlUi interface used by special actions.
     * @param cap Capture used for warnings and errors.
     * @param ctxAndScope Context and scope used to execute rulesets and commands.
     * @param element Active element, or nullptr if unavailable.
     * @param document Owner document, or nullptr if unavailable.
     */
    void apply(Graphics::RmlUi::Interface& manager, Utility::Io::Capture& cap, Graphics::RmlUi::Interface::ContextAndScope& ctxAndScope, Rml::Element* element, Rml::ElementDocument* document) const {
        if (invokeRuleset) invokeRuleset->apply(cap, ctxAndScope);
        if (parseString) parseString->apply(cap, ctxAndScope);
        if (specialAction) specialAction->apply(manager, element, document);
    }

private:
    std::optional<Action::InvokeRuleset> invokeRuleset = std::nullopt;
    std::optional<Action::ParseString> parseString = std::nullopt;
    std::optional<Action::Special> specialAction = std::nullopt; // TODO: support multiple special actions using comma separation
};

} // namespace Nebulite::Interaction::RmlUi
#endif // NEBULITE_INTERACTION_RMLUI_ACTIONS_HPP
