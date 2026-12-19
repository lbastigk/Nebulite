//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <expected>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/SimpleValueError.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponent.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentEval.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentText.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentVariable.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"
#include "Nebulite/Interaction/Logic/VariableNameGenerator.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/CompileTimeEvaluate.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

namespace {

bool isTypeVariable(std::string_view const str) {
    return str.starts_with('{') && str != "{object}";
}

int countB(std::string_view const token) {
    return static_cast<int>(std::ranges::count(token, '{')) - static_cast<int>(std::ranges::count(token, '}'));
}

int countP(std::string_view const token) {
    return static_cast<int>(std::ranges::count(token, '(')) - static_cast<int>(std::ranges::count(token, ')'));
}

std::vector<std::string_view> getTokens(std::string_view const expr) {
    // First, we must split the expression into tokens
    // Split, keep delimiter(at start)
    // "abc$def$ghi" -> ["abc", "$def", "$ghi"]
    auto const tokensPhase1 = Utility::StringHandler::split(expr, '$', true);

    size_t currentStart = std::string_view::npos;
    size_t currentEnd = 0;

    // Combine tokens where the amount of `(` + `{` and `}` + `)` are not the same
    std::vector<std::string_view> tokensPhase2;
    for (auto const& token : tokensPhase1) {
        // TODO: needs some more logic so that, for example, the following is still split properly:
        //       "Value is: ($(1+1))" -> ["Value is: (", "$(1+1)", ")"]
        //       Currently, this would be split into a single token
        //       Sadly this isn't as straightforward as it seems...
        //       pCount/bCount needs more info to find end of an eval or var
        //       - local pCount 0 (check for every ')' -> pushback
        //       - local bCount 0 and not in eval -> pushback

        auto const diff = static_cast<size_t>(token.data() - expr.data());
        if (currentStart == std::string_view::npos) {
            currentStart = diff;
        }
        currentEnd = diff + token.size();

        // If the current token has no mismatch, push back
        if (countP(token) == 0 && countB(token) == 0) {
            tokensPhase2.emplace_back(
                expr.data() + currentStart,
                currentEnd - currentStart
            );
            currentStart = std::string_view::npos;
        }
    }
    // Push back the last token if it wasn't pushed back yet
    if (currentStart != std::string_view::npos) {
        tokensPhase2.emplace_back(
            expr.data() + currentStart,
            currentEnd - currentStart
        );
    }

    // Now we need to split on same depth
    std::vector<std::string_view> tokens;
    for (auto const& token : tokensPhase2) {
        // If the first token starts with '$', it means the string started with '$'
        // If not, the first token is text before the first '$'
        if (token.starts_with('$')) {
            // Remove everything until a '('
            // This part represents the '$' + formatter
            // Cannot be used, as splitOnSameDepth expects the first character to be the opening parenthesis
            auto const start = token.substr(0, token.find('('));
            auto const tokenWithoutStart = token.substr(start.length()); // Remove the leading '$' + formatter
            if (auto subTokens = Utility::StringHandler::splitOnSameDepthOf(tokenWithoutStart, Utility::StringHandler::Delimiter::parentheses); !subTokens.empty()) {
                // Add the removed part
                auto const first = std::string_view(
                    start.data(),
                    start.size() + subTokens[0].size()
                );
                tokens.push_back(first);
                // Add the rest
                std::ranges::copy(
                    subTokens | std::views::drop(1), // Remove the first token, as we already added it
                    std::back_inserter(tokens)
                );
            }
        } else {
            // If it doesn't start with a '$', it's a text token / potentially with variables inside
            // Just add the text token
            tokens.emplace_back(token);
        }
    }
    return tokens;
}

} // namespace

std::vector<ExpressionComponent> ExpressionComponent::parseMultiple(std::string_view const expression, std::function<void(std::string_view, std::string_view, ContextDeriver::TargetType)> const& registerVariableCallback) {
    VariableNameGenerator variableNameGenerator;
    std::vector<ExpressionComponent> components;
    for (auto const& token : getTokens(expression)) {
        if (token.starts_with('$')) {
            components.push_back(ExpressionComponent(ExpressionComponentEval(token, variableNameGenerator, registerVariableCallback)));
        } else {
            for (auto const& subToken : Utility::StringHandler::splitOnSameDepthOf(token, Utility::StringHandler::Delimiter::brace)) {
                if (isTypeVariable(subToken)) {
                    components.push_back(ExpressionComponent(ExpressionComponentVariable(subToken)));
                } else {
                    components.push_back(ExpressionComponent(ExpressionComponentText(subToken)));
                }
            }
        }
    }
    return components;
}

namespace {

template<typename DocumentType, typename KeyType>
std::string getStringValue(DocumentType const& doc, KeyType const& k) {
    std::expected<std::string, Data::SimpleValueRetrievalError> value = doc.template get<std::string>(k);
    if (value.has_value()) {
        return value.value();
    }
    switch (value.error()) {
    case Data::SimpleValueRetrievalError::conversionFailure:
        return "[TO_STRING_CONVERSION_FAILURE]";
    case Data::SimpleValueRetrievalError::transformationFailure:
        return "[TRANSFORMATION_FAILURE]";
    case Data::SimpleValueRetrievalError::malformedKey:
        return "[MALFORMED_KEY]";
    case Data::SimpleValueRetrievalError::isNull:
        return "null";
    case Data::SimpleValueRetrievalError::isArray:
        return "[array]";
    case Data::SimpleValueRetrievalError::isObject:
        return "{object}";
    default:
        std::unreachable();
    }
}

void setToken(std::string& token, std::string const& evaluatedKey, ContextScope const& context, ContextDeriver::TargetType const source) {
    auto const scopedKey = Data::ScopedKey(evaluatedKey);
    auto const keyView = scopedKey.view();
    switch (source) {
    case ContextDeriver::TargetType::self: // {self:<key><transformations>}
        token = getStringValue(context.self, scopedKey.view());
        break;
    case ContextDeriver::TargetType::other: // {other:<key><transformations>}
        token = getStringValue(context.other, scopedKey.view());
        break;
    case ContextDeriver::TargetType::local:{
        Data::JsonScope merged;
        Data::ScopedKey const self("self.");
        Data::ScopedKey const other("other.");
        merged.setSubDoc(self, context.self);
        merged.setSubDoc(other, context.other);
        token = getStringValue(merged, scopedKey.view());
        break;
    }
    case ContextDeriver::TargetType::global: // {global:<key><transformations>}
        token = getStringValue(context.global, keyView);
        break;
    case ContextDeriver::TargetType::full: {
        Data::JsonScope merged;
        Data::ScopedKey const self("self.");
        Data::ScopedKey const other("other.");
        Data::ScopedKey const global("global:");
        merged.setSubDoc(self, context.self);
        merged.setSubDoc(other, context.other);
        merged.setSubDoc(global, context.global);
        token = getStringValue(merged, scopedKey.view());
        break;
    }
    case ContextDeriver::TargetType::resource: // {<link><resource_key_or_transformations>}
        token = getStringValue(Global::instance().getDocCache(), evaluatedKey);
        break;
    case ContextDeriver::TargetType::none: {
        // No document referenced, direct use of transformations: {|my|Transformations|come|directly|at|the|beginning}
        // This requires an empty document that acts as a parsing mechanism for the transformations
        thread_local Data::JsonScope const emptyDoc;
        token = getStringValue(emptyDoc, scopedKey.view());
        break;
    }
    default:
        std::unreachable();
    }
}

void setToken(Data::Json& token, std::string const& evaluatedKey, ContextScope const& context, ContextDeriver::TargetType const source) {
    auto const scopedKey = Data::ScopedKey(evaluatedKey);
    switch (source) {
    case ContextDeriver::TargetType::self: // {self:<key><transformations>}
        token = context.self.getSubDoc(scopedKey.view());
        break;
    case ContextDeriver::TargetType::other: // {other:<key><transformations>}
        token = context.other.getSubDoc(scopedKey.view());
        break;
    case ContextDeriver::TargetType::local: {
        Data::JsonScope merged;
        context.combineLocal(merged);
        token = merged.getSubDoc(scopedKey.view());
        break;
    }
    case ContextDeriver::TargetType::global: // {global:<key><transformations>}
        token = context.global.getSubDoc(scopedKey.view());
        break;
    case ContextDeriver::TargetType::full: {
        Data::JsonScope merged;
        context.combineAll(merged);
        token = merged.getSubDoc(scopedKey.view());
        break;
    }
    case ContextDeriver::TargetType::resource: // {<link><resource_key_or_transformations>}
        token = Global::instance().getDocCache().getSubDoc(evaluatedKey);
        break;
    case ContextDeriver::TargetType::none: {
        // No document referenced, direct use of transformations: {|my|Transformations|come|directly|at|the|beginning}
        // This requires an empty document that acts as a parsing mechanism for the transformations
        thread_local Data::JsonScope const emptyDoc;
        token = emptyDoc.getSubDoc(scopedKey.view());
        break;
    }
    default:
        std::unreachable();
    }
}

} // namespace

//------------------------------------------
// Compile

/**
 * @brief Compiles a component, if its of type Expression
 * @param teVariables The vector of TinyExpr variables
 */
int ExpressionComponent::compile(std::vector<te_variable> const& teVariables) {
    int error{};
    if (auto* eval = std::get_if<ExpressionComponentEval>(&component)) {
        eval->expression.reset(te_compile(eval->stringRepresentation.c_str(), teVariables.data(), static_cast<int>(teVariables.size()), &error));
        eval->compilationState = error ? ExpressionComponentEval::CompilationState::invalidExpression : ExpressionComponentEval::CompilationState::success;
        if (error) {
            int fallbackError{};
            eval->expression.reset(te_compile("abs(0/0)", teVariables.data(), static_cast<int>(teVariables.size()), &fallbackError));
        }
    }
    return error;
}

void ExpressionComponent::reset() {
    if (auto* eval = std::get_if<ExpressionComponentEval>(&component)) {
        eval->expression.reset();
        eval->compilationState = ExpressionComponentEval::CompilationState::notCompiled;
    }
}

//------------------------------------------
// Getter

std::string const& ExpressionComponent::getStringRepresentation() const {
    return std::visit([]([[clang::lifetimebound]] auto const& value) -> std::string const& {
        return value.stringRepresentation;
    }, component);
}

//------------------------------------------
// Returnability

bool ExpressionComponent::isSimpleExpression() const noexcept {
    auto const* eval = std::get_if<ExpressionComponentEval>(&component);
    return eval && eval->formatter.cast == Formatter::CastType::none;
}

bool ExpressionComponent::isSimpleExpressionWithIntCast() const noexcept {
    auto const* eval = std::get_if<ExpressionComponentEval>(&component);
    return eval && eval->formatter.cast == Formatter::CastType::toInt
        && !eval->formatter.width
        && !eval->formatter.leadingZero
        && !eval->formatter.precision;
}

bool ExpressionComponent::isReturnableAsString() const noexcept {
    return !std::holds_alternative<ExpressionComponentVariable>(component); // Returning variables as string loses information
}

//------------------------------------------
// Evaluation

void ExpressionComponent::eval(std::string& result, ContextScope const& context, std::size_t const recursionDepth) const {
    std::visit([&](auto const& value) {
        using Component = std::remove_cvref_t<decltype(value)>;
        if constexpr (std::is_same_v<Component, ExpressionComponentVariable>) {
            if (!evalComponentTypeVariable(result, context, recursionDepth)) {
                result = "null";
            }
        } else if constexpr (std::is_same_v<Component, ExpressionComponentEval>) {
            evalComponentTypeEval(result);
        } else if constexpr (std::is_same_v<Component, ExpressionComponentText>) {
            result = value.stringRepresentation;
        } else {
            static_assert(Utility::CompileTimeEvaluate::alwaysFalse(), "Unhandled expression component type");
        }
    }, component);
}

double ExpressionComponent::evalAsDoubleImpl() const {
    assert(isSimpleExpression() || isSimpleExpressionWithIntCast());
    auto const& eval = std::get<ExpressionComponentEval>(component);
    assert(eval.expression != nullptr);
    return te_eval(eval.expression.get());
}

Data::Json ExpressionComponent::evalAsJsonImpl(ContextScope const& context, std::size_t const recursionDepth) const {
    Data::Json jsonResult;
    if (auto const* eval = std::get_if<ExpressionComponentEval>(&component)) {
        if (eval->formatter.cast == Formatter::CastType::none) {
            jsonResult.set<double>("", te_eval(eval->expression.get()));
        }
        else {
            std::string result;
            evalComponentTypeEval(result);
            jsonResult.set<std::string>("", result);
        }
    } else if (std::holds_alternative<ExpressionComponentVariable>(component)) {
        evalComponentTypeVariable(jsonResult, context, recursionDepth);
    } else {
        jsonResult.set<std::string>("", std::get<ExpressionComponentText>(component).stringRepresentation);
    }
    return jsonResult;
}

bool ExpressionComponent::evalComponentTypeVariable(std::string& token, ContextScope const& context, std::size_t const recursionDepth) const {
    auto const& variable = std::get<ExpressionComponentVariable>(component);
    // Do not evaluate if wait is active
    if (variable.evaluationWait > 1) {
        token = "{" + std::to_string(variable.evaluationWait - 1) + "!" + variable.stringRepresentation + "}";
        return true;
    }
    if (variable.evaluationWait == 1) {
        token = "{" + variable.stringRepresentation + "}";
        return true;
    }

    // Evaluate inner variables/expressions if necessary, for example in {global:{self:info.requiredKey}}
    auto nestedEvalResult = handleNesting(context, recursionDepth);
    if (!nestedEvalResult.has_value()) {
        return false;
    }
    auto const& [evaluatedKey, source] = nestedEvalResult.value();

    // Now, use the key to get the value from the correct document
    setToken(token, evaluatedKey, context, source);
    return true;
}

bool ExpressionComponent::evalComponentTypeVariable(Data::Json& token, ContextScope const& context, std::size_t const recursionDepth) const {
    auto const& variable = std::get<ExpressionComponentVariable>(component);
    // Do not evaluate if wait is active
    if (variable.evaluationWait > 1) {
        token.set<std::string>("", "{" + std::to_string(variable.evaluationWait - 1) + "!" + variable.stringRepresentation + "}");
        return true;
    }
    if (variable.evaluationWait == 1) {
        token.set<std::string>("", "{" + variable.stringRepresentation + "}");
        return true;
    }

    // Evaluate inner variables/expressions if necessary, for example in {global:{self:info.requiredKey}}
    auto nestedEvalResult = handleNesting(context, recursionDepth);
    if (!nestedEvalResult.has_value()) {
        return false;
    }
    auto const& [evaluatedKey, source] = nestedEvalResult.value();

    // Now, use the key to get the value from the correct document
    setToken(token, evaluatedKey, context, source);
    return true;
}

void ExpressionComponent::evalComponentTypeEval(std::string& token) const {
    auto const& eval = std::get<ExpressionComponentEval>(component);
    token = eval.formatter.format(te_eval(eval.expression.get()));
}

std::expected<std::string, ExpressionComponent::KeyEvaluationInfo> ExpressionComponent::evaluateKey(ContextScope const& context, std::size_t const recursionDepth) const {
    auto const& variable = std::get<ExpressionComponentVariable>(component);
    // See if the variable contains an inner expression
    if (variable.stringRepresentation.contains('$') || variable.stringRepresentation.contains('{')) {
        if (recursionDepth == 0) {
            Global::capture().error.println("Error: Maximum recursion depth reached when evaluating variable: ", variable.key);
            return std::unexpected(KeyEvaluationInfo::maximumDepthReached);
        }
        // Create a temporary expression to evaluate the inner expression
        Expression const tempExpr(variable.stringRepresentation);
        return tempExpr.eval(context, recursionDepth - 1);
    }
    return std::unexpected(KeyEvaluationInfo::noNesting);
}

std::optional<std::pair<std::string, ContextDeriver::TargetType>> ExpressionComponent::handleNesting(ContextScope const& context, std::size_t const recursionDepth) const {
    auto const& variable = std::get<ExpressionComponentVariable>(component);
    auto s = evaluateKey(context, recursionDepth);

    // If max depth was reached, return false
    if (!s.has_value() && s.error() == KeyEvaluationInfo::maximumDepthReached) {
        return std::nullopt;
    }

    // If the evaluation changed anything, we must re-evaluate the context of the source
    std::string const evaluatedKey = s.has_value() ? ContextDeriver::stripContext(s.value()) : variable.key;
    ContextDeriver::TargetType const source = s.has_value() ? ContextDeriver::getTypeFromString(s.value()) : variable.contextType;
    return std::make_pair(evaluatedKey, source);
}

}  // namespace Nebulite::Interaction::Logic
