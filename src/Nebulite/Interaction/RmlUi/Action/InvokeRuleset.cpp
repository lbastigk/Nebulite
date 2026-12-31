//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Execution/Domain.hpp"
#include "Nebulite/Interaction/GlobalValue.hpp"
#include "Nebulite/Interaction/RmlUi/Action/InvokeRuleset.hpp"
#include "Nebulite/Interaction/Rules/Construction/RulesetCompiler.hpp"
#include "Nebulite/Interaction/Rules/Ruleset.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Action {

void InvokeRuleset::apply(Utility::Io::Capture& cap, Graphics::RmlUi::Interface::ContextAndScope& ctxAndScope) const {
    auto& [ctx, scope] = ctxAndScope;
    if (auto const rs = Rules::Construction::RulesetCompiler::parseSingle(ruleset, ctx.self); rs) {
        auto const global = GlobalValue(scope.global).copy();
        rs.value()->applyContext(ctx, scope, global);
    }
    else {
        cap.warning.println("Could not find ruleset with identifier '", ruleset, "'. Skipping ruleset invocation.");
    }
}

} // namespace Nebulite::Interaction::RmlUi::Action
