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

class InvokeRuleset {
public:
    explicit InvokeRuleset(std::string value) : ruleset(std::move(value)) {}

    void apply(Utility::Io::Capture& cap, Graphics::RmlUi::Interface::ContextAndScope& ctxAndScope) const;

private:
    std::string ruleset;
};

} // namespace Nebulite::Interaction::RmlUi::Action
#endif // NEBULITE_INTERACTION_RMLUI_ACTION_INVOKERULESET_HPP
