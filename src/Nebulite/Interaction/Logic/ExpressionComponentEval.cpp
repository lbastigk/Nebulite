//------------------------------------------
// Includes

// Standard library
#include <cassert>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentEval.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"
#include "Nebulite/Interaction/Logic/VariableNameGenerator.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

ExpressionComponentEval::ExpressionComponentEval(std::string_view token, VariableNameGenerator& varNameGen, std::function<void(std::string_view, std::string_view, ContextDeriver::TargetType)> const& registerVariableCallback) {
    assert(token.starts_with('$') && "ExpressionComponentEval expects a token starting with '$'");

    std::size_t const exprStart = token.find('(');
    auto const formatterToken = token.substr(1, exprStart - 1);
    auto const expressionToken = token.substr(exprStart);

    formatter = Formatter::readFormatter(formatterToken);
    stringRepresentation.reserve(expressionToken.length() / 4);
    for (auto const& subToken : Utility::StringHandler::splitOnSameDepthOf(expressionToken, Utility::StringHandler::Delimiter::brace)) {
        if (subToken.starts_with('{')) {
            auto const teName = varNameGen.getUniqueName(subToken);
            auto const key = ContextDeriver::stripContext(subToken.substr(1, subToken.length() - 2));
            auto const contextType = ContextDeriver::getTypeFromString(subToken.substr(1, subToken.length() - 2));
            registerVariableCallback(teName, key, contextType);
            stringRepresentation += teName;
        } else {
            stringRepresentation += subToken;
        }
    }
}

void ExpressionComponentEval::eval(std::string& token) const {
    token = formatter.format(te_eval(expression.get()));
}

double ExpressionComponentEval::evalAsDouble() const {
    assert(expression != nullptr);
    return te_eval(expression.get());
}

} // namespace Nebulite::Interaction::Logic
