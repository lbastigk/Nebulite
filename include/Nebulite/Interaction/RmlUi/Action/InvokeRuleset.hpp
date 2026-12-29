#ifndef NEBULITE_INTERACTION_RMLUI_ACTION_INVOKERULESET_HPP
#define NEBULITE_INTERACTION_RMLUI_ACTION_INVOKERULESET_HPP

//------------------------------------------
// Includes

// Standard library
#include <string>
#include <utility>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Action {

/**
 * @class InvokeRuleset
 * @brief Stores and invokes a ruleset specified by an RmlUi attribute.
 */
class InvokeRuleset {
public:
    /**
     * @brief Stores the ruleset to invoke.
     * @param value Ruleset link or static ruleset.
     */
    explicit InvokeRuleset(std::string value) : ruleset(std::move(value)) {}

    /**
     * @brief Resolves and applies the stored ruleset, warning if it cannot be resolved.
     * @param cap Capture used for warnings.
     * @param ctxAndScope Context and scope in which to apply the ruleset.
     */
    void apply(Utility::Io::Capture& cap, Graphics::RmlUi::Interface::ContextAndScope& ctxAndScope) const;

private:
    std::string ruleset;
};

} // namespace Nebulite::Interaction::RmlUi::Action
#endif // NEBULITE_INTERACTION_RMLUI_ACTION_INVOKERULESET_HPP
