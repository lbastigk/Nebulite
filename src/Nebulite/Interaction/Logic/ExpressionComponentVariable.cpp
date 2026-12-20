//------------------------------------------
// Includes

// Standard library
#include <cassert>
#include <cstddef>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

// Nebulite
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Data/Document/SimpleValueError.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentVariable.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/CompileTimeEvaluate.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

namespace {

/**
 * @brief Builds the representation of a delayed variable for the next evaluation.
 * @param variable The variable with a positive evaluation delay.
 * @return The delayed variable representation.
 * @throws std::bad_alloc or std::length_error on allocation or string growth failure.
 */
std::string makeDelayedVariable(ExpressionComponentVariable const& variable) {
    assert(variable.evaluationWait > 0);
    return variable.evaluationWait > 1
        ? "{" + std::to_string(variable.evaluationWait - 1) + "!" + variable.stringRepresentation + "}"
        : "{" + variable.stringRepresentation + "}";
}

/**
 * @brief Writes a delayed variable if evaluation must be deferred.
 * @tparam T The string or JSON output type.
 * @param token The output to populate.
 * @param variable The variable to check.
 * @return True if the variable was deferred.
 * @throws Exceptions from string or JSON construction and assignment.
 */
template<typename T>
bool handleEvaluationWait(T& token, ExpressionComponentVariable const& variable) {
    if (variable.evaluationWait == 0) {
        return false;
    }

    if constexpr (std::is_same_v<T, Data::Json>) {
        token.template set<std::string>("", makeDelayedVariable(variable));
    } else if constexpr (std::is_same_v<T, std::string>) {
        token = makeDelayedVariable(variable);
    } else {
        static_assert(Utility::CompileTimeEvaluate::alwaysFalse(), "Unsupported evaluation output type");
    }
    return true;
}

/**
 * @brief Retrieves a string value or a marker describing a retrieval failure.
 * @tparam DocumentType The document type.
 * @tparam KeyType The key type accepted by the document.
 * @param doc The document to query.
 * @param k The key to retrieve.
 * @return The value or a retrieval marker.
 * @throws Exceptions from document access, transformations, or string allocation.
 */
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

/**
 * @brief Retrieves a variable as text.
 * @param token Receives the value.
 * @param evaluatedKey The resolved key.
 * @param context The context to query.
 * @param source The context source to query.
 * @throws Exceptions from context access, transformations, or allocation.
 */
void setToken(std::string& token, std::string const& evaluatedKey, ContextScope const& context, ContextDeriver::TargetType const source) {
    auto const scopedKey = Data::ScopedKey(evaluatedKey);
    auto const keyView = scopedKey.view();
    switch (source) {
    case ContextDeriver::TargetType::self:
        token = getStringValue(context.self, scopedKey.view());
        break;
    case ContextDeriver::TargetType::other:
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
    case ContextDeriver::TargetType::global:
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
    case ContextDeriver::TargetType::resource:
        token = getStringValue(Global::instance().getDocCache(), evaluatedKey);
        break;
    case ContextDeriver::TargetType::none: {
        // An empty document allows transformations without a referenced document.
        thread_local Data::JsonScope const emptyDoc;
        token = getStringValue(emptyDoc, scopedKey.view());
        break;
    }
    default:
        std::unreachable();
    }
}

/**
 * @brief Retrieves a variable as JSON.
 * @param token Receives the value.
 * @param evaluatedKey The resolved key.
 * @param context The context to query.
 * @param source The context source to query.
 * @throws Exceptions from context access, transformations, or allocation.
 */
void setToken(Data::Json& token, std::string const& evaluatedKey, ContextScope const& context, ContextDeriver::TargetType const source) {
    auto const scopedKey = Data::ScopedKey(evaluatedKey);
    switch (source) {
    case ContextDeriver::TargetType::self:
        token = context.self.getSubDoc(scopedKey.view());
        break;
    case ContextDeriver::TargetType::other:
        token = context.other.getSubDoc(scopedKey.view());
        break;
    case ContextDeriver::TargetType::local: {
        Data::JsonScope merged;
        context.combineLocal(merged);
        token = merged.getSubDoc(scopedKey.view());
        break;
    }
    case ContextDeriver::TargetType::global:
        token = context.global.getSubDoc(scopedKey.view());
        break;
    case ContextDeriver::TargetType::full: {
        Data::JsonScope merged;
        context.combineAll(merged);
        token = merged.getSubDoc(scopedKey.view());
        break;
    }
    case ContextDeriver::TargetType::resource:
        token = Global::instance().getDocCache().getSubDoc(evaluatedKey);
        break;
    case ContextDeriver::TargetType::none: {
        // An empty document allows transformations without a referenced document.
        thread_local Data::JsonScope const emptyDoc;
        token = emptyDoc.getSubDoc(scopedKey.view());
        break;
    }
    default:
        std::unreachable();
    }
}

} // namespace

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

std::optional<ExpressionError> ExpressionComponentVariable::eval(std::string& token, ContextScope const& context, std::size_t const recursionDepth) const {
    if (handleEvaluationWait(token, *this)) {
        return std::nullopt;
    }
    auto nestedEvalResult = handleNesting(context, recursionDepth);
    if (!nestedEvalResult.has_value()) {
        token = expressionErrorMarker(nestedEvalResult.error());
        return nestedEvalResult.error();
    }
    auto const& [evaluatedKey, source] = nestedEvalResult.value();
    setToken(token, evaluatedKey, context, source);
    return std::nullopt;
}

std::optional<ExpressionError> ExpressionComponentVariable::eval(Data::Json& token, ContextScope const& context, std::size_t const recursionDepth) const {
    if (handleEvaluationWait(token, *this)) {
        return std::nullopt;
    }
    auto nestedEvalResult = handleNesting(context, recursionDepth);
    if (!nestedEvalResult.has_value()) {
        token.set<std::string>("", expressionErrorMarker(nestedEvalResult.error()));
        return nestedEvalResult.error();
    }
    auto const& [evaluatedKey, source] = nestedEvalResult.value();
    setToken(token, evaluatedKey, context, source);
    return std::nullopt;
}

std::expected<std::optional<std::string>, ExpressionError> ExpressionComponentVariable::evaluateKey(ContextScope const& context, std::size_t const recursionDepth) const {
    if (stringRepresentation.contains('$') || stringRepresentation.contains('{')) {
        if (recursionDepth == 0) {
            Global::capture().error.println("Error: Maximum recursion depth reached when evaluating variable: ", key);
            return std::unexpected(ExpressionError::maximumRecursionDepth);
        }
        Expression const tempExpr(stringRepresentation);
        std::optional<ExpressionError> error;
        auto result = tempExpr.evalImpl(context, recursionDepth - 1, error);
        if (error) {
            return std::unexpected(*error);
        }
        return std::optional<std::string>(std::move(result));
    }
    return std::optional<std::string>{};
}

std::expected<std::pair<std::string, ContextDeriver::TargetType>, ExpressionError> ExpressionComponentVariable::handleNesting(ContextScope const& context, std::size_t const recursionDepth) const {
    auto s = evaluateKey(context, recursionDepth);
    if (!s.has_value()) {
        return std::unexpected(s.error());
    }
    auto const& nested = s.value();
    std::string const evaluatedKey = nested ? ContextDeriver::stripContext(*nested) : key;
    ContextDeriver::TargetType const source = nested ? ContextDeriver::getTypeFromString(*nested) : contextType;
    return std::make_pair(evaluatedKey, source);
}

} // namespace Nebulite::Interaction::Logic
