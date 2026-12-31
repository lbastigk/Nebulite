//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Execution/Domain.hpp"
#include "Nebulite/Interaction/RmlUi/Action/ParseString.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Action {

void ParseString::apply(Utility::Io::Capture& cap, Graphics::RmlUi::Interface::ContextAndScope& ctxAndScope) const {
    // TODO use a taskqueue instead? Some refactoring of taskQueue for accepting a long string with ';' is required
    auto& [ctx, scope] = ctxAndScope;
    for (auto const& task : Utility::StringHandler::split(stringToParse, ';')) {
        std::string_view taskView = task;
        Utility::StringHandler::lStrip(taskView);
        // Keep the original task origin after moving this code out of parseString.
        switch (std::string const str = std::string("parseString ") + taskView; ctx.self.parseStr(str,ctx, scope)) {
        case Constants::Event::warning:
            cap.warning.println("Parsing string resulted in warning. String: ", str);
            break;
        case Constants::Event::error:
            cap.error.println("Parsing string resulted in error. String: ", str);
            break;
        case Constants::Event::success:
            break;
        default:
            std::unreachable();
        }
    }
}

} // namespace Nebulite::Interaction::RmlUi::Action
