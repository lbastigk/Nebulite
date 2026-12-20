//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <format>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentEval.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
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

    try {
        formatter = Formatter::readFormatter(formatterToken);
    } catch (std::logic_error const&) {
        compilationState = CompilationState::invalidFormatter;
        stringRepresentation = expressionToken;
        return;
    }
    stringRepresentation.reserve(expressionToken.length() / 4);
    for (auto const& subToken : Utility::StringHandler::splitOnSameDepthOf(expressionToken, Utility::StringHandler::Delimiter::brace)) {
        if (subToken.starts_with('{')) {
            auto const teName = varNameGen.getUniqueName(subToken);
            auto const key = ContextDeriver::stripContext(subToken.substr(1, subToken.length() - 2));
            auto const contextType = ContextDeriver::getTypeFromString(subToken.substr(1, subToken.length() - 2));
            if (key.find_first_of("{}$|") != std::string::npos) {
                variableKeys.push_back(ContextDeriver::stripContext(key));
            }
            registerVariableCallback(teName, key, contextType);
            stringRepresentation += teName;
        } else {
            stringRepresentation += subToken;
        }
    }
}

std::optional<ExpressionError> ExpressionComponentEval::eval(std::string& token) const {
    auto const setError = [&](ExpressionError const error) -> std::optional<ExpressionError> {
        token = expressionErrorMarker(error);
        return error;
    };
    switch (compilationState) {
    case CompilationState::invalidFormatter:
        return setError(ExpressionError::badFormatter);
    case CompilationState::invalidExpression:
        return setError(ExpressionError::badExpression);
    case CompilationState::compilationFailure:
        return setError(ExpressionError::compilationFailure);
    case CompilationState::notCompiled:
        return setError(ExpressionError::notCompiled);
    case CompilationState::success:
        break;
    }
    auto const value = te_eval(expression.get());
    try {
        token = formatter.format(value);
    } catch (std::out_of_range const&) {
        return setError(ExpressionError::integerOutOfRange);
    } catch (std::format_error const&) {
        return setError(ExpressionError::badFormatter);
    }
    return std::nullopt;
}

double ExpressionComponentEval::evalAsDouble() const {
    assert(expression != nullptr);
    return te_eval(expression.get());
}

bool ExpressionComponentEval::usesVariableKey(std::string_view const key) const noexcept {
    return std::ranges::find(variableKeys, key) != variableKeys.end();
}

} // namespace Nebulite::Interaction::Logic
