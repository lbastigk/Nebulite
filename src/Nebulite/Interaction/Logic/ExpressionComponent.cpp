//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <functional>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponent.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentEval.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentText.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentVariable.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"
#include "Nebulite/Interaction/Logic/VariableNameGenerator.hpp"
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
            if (!value.eval(result, context, recursionDepth)) {
                result = "null";
            }
        } else if constexpr (std::is_same_v<Component, ExpressionComponentEval>) {
            value.eval(result);
        } else if constexpr (std::is_same_v<Component, ExpressionComponentText>) {
            result = value.stringRepresentation;
        } else {
            static_assert(Utility::CompileTimeEvaluate::alwaysFalse(), "Unhandled expression component type");
        }
    }, component);
}

double ExpressionComponent::evalAsDoubleImpl() const {
    assert(isSimpleExpression() || isSimpleExpressionWithIntCast());
    return std::get<ExpressionComponentEval>(component).evalAsDouble();
}

Data::Json ExpressionComponent::evalAsJsonImpl(ContextScope const& context, std::size_t const recursionDepth) const {
    Data::Json jsonResult;
    if (auto const* eval = std::get_if<ExpressionComponentEval>(&component)) {
        if (eval->formatter.cast == Formatter::CastType::none) {
            jsonResult.set<double>("", te_eval(eval->expression.get()));
        }
        else {
            std::string result;
            eval->eval(result);
            jsonResult.set<std::string>("", result);
        }
    } else if (auto const* variable = std::get_if<ExpressionComponentVariable>(&component)) {
        variable->eval(jsonResult, context, recursionDepth);
    } else {
        jsonResult.set<std::string>("", std::get<ExpressionComponentText>(component).stringRepresentation);
    }
    return jsonResult;
}

}  // namespace Nebulite::Interaction::Logic
