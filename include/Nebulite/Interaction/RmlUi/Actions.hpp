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

static_assert(AttributeCommand<"">::specializationCount == 3, "If you added a new Rml attribute command specialization, make sure to add it to the Actions struct as well!");

/**
 * @brief Available Actions performable on a Trigger
 */
template<typename TriggerType>
class Actions {
public:
    explicit Actions(Rml::Element* element) {
        if (auto const* var = element->GetAttribute(TriggerType::Specialization::ruleset.toString()); var) {
            invokeRuleset.emplace(var->template Get<Rml::String>());
        }
        if (auto const* val = element->GetAttribute(TriggerType::Specialization::parse.toString()); val) {
            parseString.emplace(val->template Get<Rml::String>());
        }
        if (auto const* val = element->GetAttribute(TriggerType::Specialization::special.toString()); val) {
            specialAction = Action::Special::fromString(val->template Get<Rml::String>());
        }
    }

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
