//------------------------------------------
// Includes

// Standard library
#include <cassert>
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentVariable.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

ExpressionComponentVariable::ExpressionComponentVariable(std::string_view const token) {
    assert(token.starts_with('{') && "ExpressionComponentVariable expects a token starting with '{'");
    assert(token.ends_with('}') && "ExpressionComponentVariable expects a token ending with '}'");

    auto inner = token.substr(1, token.length() - 2);
    if (auto const exclamationMarkPosition = inner.find('!'); exclamationMarkPosition != std::string::npos) {
        if (auto const beforeExclamation = inner.substr(0, exclamationMarkPosition); Utility::StringHandler::isNumber(beforeExclamation)) {
            if (!beforeExclamation.empty()) {
                evaluationWait = std::stoul(std::string(beforeExclamation));
            }
            inner = inner.substr(exclamationMarkPosition + 1);
        }
    }

    stringRepresentation = inner;
    contextType = ContextDeriver::getTypeFromString(inner);
    key = ContextDeriver::stripContext(inner);
}

} // namespace Nebulite::Interaction::Logic
