//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint> // NOLINT
#include <expected>
#include <memory>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/MappedOrderedCacheList.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponent.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"
#include "Nebulite/Interaction/Logic/LinkedNumericValue.hpp"
#include "Nebulite/Math/Equality.hpp"
#include "Nebulite/Math/ExpressionPrimitives.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/CompileTimeEvaluate.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"
#include "Nebulite/Utility/Coordination/RecursionAllocator.hpp"
#include "Nebulite/Utility/Promise.hpp"
#include "Nebulite/Utility/Ranges.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

//------------------------------------------
// Helper

namespace {

/**
 * @brief Checks if the expression can be returned as a double pointer.
 *        Meaning no nested expressions or transformations are used.
 * @param key The key to check, without context!
 * @return true if the expression can be returned as a double pointer, false otherwise.
 */
bool isAvailableAsDoublePtr(std::string_view const key) noexcept {
    return !key.contains('{')
        && !key.contains('}')
        && !key.contains('$')
        && !key.contains('|');
}

} // anonymous namespace

//------------------------------------------
// General

Expression::Expression(std::string_view const expr) : fullExpression(expr) {
    Math::ExpressionPrimitives::registerExpressions(teVariables); // Register built-in functions
    parseFullExpression();
    cacheId.self = Data::MappedOrderedCacheList::generateUniqueId(fullExpression, "self");
    cacheId.other = Data::MappedOrderedCacheList::generateUniqueId(fullExpression, "other");
    cacheId.global = Data::MappedOrderedCacheList::generateUniqueId(fullExpression, "global");
}

Expression::Expression(Utility::Args::SegmentedStringView const& expr) : fullExpression(expr.recombine()) {
    Math::ExpressionPrimitives::registerExpressions(teVariables); // Register built-in functions
    parseFullExpression();
    cacheId.self = Data::MappedOrderedCacheList::generateUniqueId(fullExpression, "self");
    cacheId.other = Data::MappedOrderedCacheList::generateUniqueId(fullExpression, "other");
    cacheId.global = Data::MappedOrderedCacheList::generateUniqueId(fullExpression, "global");
}

//------------------------------------------
// Actual evaluation functions

std::string Expression::eval(ContextScope const& context, std::size_t const recursionDepth) const {
    std::optional<ExpressionError> error;
    return evalImpl(context, recursionDepth, error);
}

std::string Expression::evalImpl(ContextScope const& context, std::size_t const recursionDepth, std::optional<ExpressionError>& error) const {
    //------------------------------------------
    // Update caches so that tinyexpr has the correct references
    auto const cacheErrors = updateCaches(context, recursionDepth);
    error.reset();

    //------------------------------------------
    // Resource allocators

    // Avoid reallocation of string for each component, as this is a hot path
    thread_local Utility::Coordination::RecursionAllocator<std::string, void, allocatedRecursionDepth> tokenWrapper;
    thread_local Utility::Coordination::RecursionAllocator<std::string, std::string, allocatedRecursionDepth> resultWrapper;

    //------------------------------------------
    // Evaluate expression
    // Concatenate results of each component
    return resultWrapper.use(
        [](auto& result) noexcept {
            result.resize(0);
        },
        [&](auto& result) {
            for (auto const& component : components) {
                tokenWrapper.use(
                    [](auto& token) noexcept {
                        token.resize(0);
                    },
                    [&](auto& token) {
                        auto const cacheError = std::ranges::find_if(cacheErrors, [&](CacheError const& entry) {
                            return component.usesVariableKey(entry.key);
                        });
                        auto const componentError = [&] -> std::optional<ExpressionError> {
                            if (cacheError != cacheErrors.end()) {
                                token = expressionErrorMarker(cacheError->error);
                                return cacheError->error;
                            }
                            return component.eval(token, context, recursionDepth);
                        }();
                        if (!error && componentError) {
                            error = componentError;
                        }
                        result += token;
                    }
                );
            }
            return result;
        }
    );
}

Data::Json Expression::evalAsJson(ContextScope const& context, std::size_t const recursionDepth) const {
    if (components.size() == 1) {
        if (auto const errors = updateCaches(context, recursionDepth); !errors.empty()) {
            Data::Json jsonResult;
            jsonResult.set<std::string>("", expressionErrorMarker(errors.front().error));
            return jsonResult;
        }
        return components[0].evalAsJson(context, recursionDepth, [] {});
    }
    Data::Json jsonResult;
    jsonResult.set<std::string>("", eval(context, recursionDepth));
    return jsonResult;
}

double Expression::evalAsDouble(ContextScope const& context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsDouble> /*promise*/) const {
    assert(isReturnableAsDouble() && "Expression is not returnable as double! Promise not fulfilled.");
    return components[0].evalAsDouble([&]{updateCachesOrThrow(context);});
}

int64_t Expression::evalAsInt(ContextScope const& context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsInt> /*promise*/) const {
    assert(isReturnableAsInt() && "Expression is not returnable as int! Promise not fulfilled.");
    return Formatter::toInteger(components[0].evalAsDouble([&]{updateCachesOrThrow(context);}));
}

bool Expression::evalAsBool(ContextScope const& context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsBool> /*promise*/) const {
    assert(isReturnableAsBool() && "Expression is not returnable as bool! Promise not fulfilled.");
    double const result = evalAsDouble(context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsDouble>{});
    if (std::isnan(result)) {
        // We consider NaN as false
        return false;
    }
    return !Math::isZero(result);
}

std::optional<bool> Expression::tryEvalAsBool(ContextScope const& context) const {
    if (!compilationSuccessful || !isReturnableAsBool()) {
        return std::nullopt;
    }

    auto const updateFromJson = [&]<typename DataType>(DataType const& jsonScope, auto const& values) {
        for (auto const& value : values) {
            auto const key = evaluateVariableKey(value->getKey(), context, standardRecursionDepth);
            if (!key) {
                return false;
            }
            auto const retrieved = [&] {
                if constexpr (requires { jsonScope.template get<double>(Data::ScopedKey(*key)); }) {
                    return jsonScope.template get<double>(Data::ScopedKey(*key));
                } else {
                    return jsonScope.template get<double>(*key);
                }
            }();
            if (!retrieved || std::isnan(*retrieved)) {
                return false;
            }
            value->setDirect(*retrieved);
        }
        return true;
    };

    if (!updateFromJson(context.self, linkedNumericValues.stable.self)
        || !updateFromJson(context.other, linkedNumericValues.stable.other)
        || !updateFromJson(context.global, linkedNumericValues.stable.global)
        || !updateFromJson(context.self, linkedNumericValues.unstable.self)
        || !updateFromJson(context.other, linkedNumericValues.unstable.other)
        || !updateFromJson(context.global, linkedNumericValues.unstable.global)
        || !updateFromJson(Global::instance().getDocCache(), linkedNumericValues.unstable.resource)
        || !updateFromJson(emptyDoc(), linkedNumericValues.unstable.none)) {
        return std::nullopt;
    }
    if (!linkedNumericValues.unstable.local.empty()) {
        Data::JsonScope merged;
        context.combineLocal(merged);
        if (!updateFromJson(merged, linkedNumericValues.unstable.local)) return std::nullopt;
    }
    if (!linkedNumericValues.unstable.full.empty()) {
        Data::JsonScope merged;
        context.combineAll(merged);
        if (!updateFromJson(merged, linkedNumericValues.unstable.full)) return std::nullopt;
    }
    double const result = components[0].evalAsDouble([] {});
    if (std::isnan(result)) {
        return std::nullopt;
    }
    return !Math::isZero(result);
}

//------------------------------------------
// Static functions for one-time evaluation

std::string Expression::eval(std::string_view const input, ContextScope const& context) {
    Expression const expr(input);
    return expr.eval(context);
}

Data::Json Expression::evalAsJson(std::string_view const input, ContextScope const& context) {
    Expression const expr(input);
    return expr.evalAsJson(context);
}

//------------------------------------------
// Getter

std::string const& Expression::getFullExpression() const noexcept {
    return fullExpression;
}

//------------------------------------------
// Evaluation info

void Expression::recalculateEvaluationInfo() noexcept {
    evaluationInfo = {
        .simpleExpression = components.size() == 1 && components[0].isSimpleExpression(),
        .simpleExpressionWithIntCast = components.size() == 1 && components[0].isSimpleExpressionWithIntCast(),
        .returnableAsString = components.size() != 1 || components[0].isReturnableAsString(),
        .alwaysTrue = calculateIsAlwaysTrue(),
    };
}

bool Expression::calculateIsAlwaysTrue() const noexcept {
    std::string_view value = fullExpression;
    if (value.starts_with("$(") && value.ends_with(')')) {
        value.remove_prefix(2);
        value.remove_suffix(1);
    }
    auto const numeric = Utility::Convert::Cast::String::to<double, Utility::Convert::BooleanString::reject>(value);
    return numeric && !Math::isEqual(0.0, *numeric);
}

//------------------------------------------
// Caching

void Expression::LinkedNumericValueLists::registerLnv(ContextDeriver::TargetType const contextType, std::string_view const key, double& v){
    auto vd = std::make_unique<LinkedNumericValue>(key, v);
    switch (contextType) {
    case ContextDeriver::TargetType::self:
        if (isAvailableAsDoublePtr(key)) {
            stable.self.push_back(std::move(vd));
        } else {
            unstable.self.push_back(std::move(vd));
        }
        break;
    case ContextDeriver::TargetType::other:
        // Type other is always non-remanent, as other document reference can change
        // However, we need to distinguish between stable and unstable double pointers
        // Meaning the ones we can get from an ordered list, and the ones we need to resolve each time
        // (e.g. with multi-resolve or transformations)
        if (isAvailableAsDoublePtr(key)) {
            stable.other.push_back(std::move(vd));
        } else {
            unstable.other.push_back(std::move(vd));
        }
        break;
    case ContextDeriver::TargetType::local:
        unstable.local.push_back(std::move(vd));
        break;
    case ContextDeriver::TargetType::global:
        if (isAvailableAsDoublePtr(key)) {
            stable.global.push_back(std::move(vd));
        } else {
            unstable.global.push_back(std::move(vd));
        }
        break;
    case ContextDeriver::TargetType::full:
        unstable.full.push_back(std::move(vd));
        break;
    case ContextDeriver::TargetType::resource:
        unstable.resource.push_back(std::move(vd));
        break;
    case ContextDeriver::TargetType::none:
        // Use an empty document
        unstable.none.push_back(std::move(vd));
        break;
    default:
        // Should not happen
        Global::capture().error.println(__FUNCTION__, ": Tried to register variable with no known context!");
        std::unreachable();
    }
}

void Expression::addTeVariable(ContextDeriver::TargetType const contextType, std::string_view const k, ShortName const& teName, double& v) {
    // Register cache based on context
    linkedNumericValues.registerLnv(contextType, k, v);

    // Push back into variable components
    teVariables.push_back({
        .name=teName.data.data(), // NOLINT
        .address=&v,
        .type=TE_VARIABLE,
        .context=nullptr,
    });
}

std::vector<Expression::CacheError> Expression::updateCaches(ContextScope const& context, std::size_t const recursionDepth) const {
    updateStableValues(context);
    std::vector<CacheError> errors;
    updateUnstableValues(context, recursionDepth, errors);
    return errors;
}

void Expression::updateCachesOrThrow(ContextScope const& context) const {
    if (auto const errors = updateCaches(context, standardRecursionDepth); !errors.empty()) {
        throw ExpressionEvaluationException(errors.front().error);
    }
}

std::expected<std::string, ExpressionError> Expression::evaluateVariableKey(std::string_view const key, ContextScope const& context, std::size_t const recursionDepth) {
    bool const hasNesting = key.contains('$') || key.contains('{');
    if (hasNesting && recursionDepth == 0) {
        Global::capture().error.println("Error: Maximum recursion depth reached when evaluating variable: ", key);
        return std::unexpected(ExpressionError::maximumRecursionDepth);
    }
    Expression const keyExpression(key);
    std::optional<ExpressionError> error;
    auto result = keyExpression.evalImpl(context, hasNesting ? recursionDepth - 1 : recursionDepth, error);
    if (error) {
        return std::unexpected(*error);
    }
    return result;
}

void Expression::updateStableValues(ContextScope const& context) const {
    auto const updateFromCacheList = [](auto& jsonScope, auto& vdList, uint64_t id) {
        if (vdList.empty()) {
            return;
        }
        auto const* v = jsonScope.ensureOrderedCacheList(
            id,
            vdList | std::views::transform([](auto const& vde) { return vde->getScopedKey(); })
        );
        for (auto [i, vde] : vdList | Utility::Ranges::enumerate) {
            vde->setDirect(*v[i]);
        }
    };
    updateFromCacheList(context.self, linkedNumericValues.stable.self, cacheId.self);
    updateFromCacheList(context.other, linkedNumericValues.stable.other, cacheId.other);
    updateFromCacheList(context.global, linkedNumericValues.stable.global, cacheId.global);
}

void Expression::updateUnstableValues(ContextScope const& context, std::size_t const recursionDepth, std::vector<CacheError>& errors) const {
    auto const updateFromJson = [&]<typename DataType>(DataType const& jsonScope, auto& vdList) {
        for (auto& vde : vdList) {
            auto const evaluatedKey = evaluateVariableKey(vde->getKey(), context, recursionDepth);
            if (!evaluatedKey) {
                errors.push_back(CacheError{vde->getKey(), evaluatedKey.error()});
                continue;
            }
            if constexpr (requires { jsonScope.template get<double>(Data::ScopedKey(*evaluatedKey)); }) {
                auto const key = Data::ScopedKey(*evaluatedKey);
                vde->setDirect(jsonScope.template get<double>(key).value_or(0.0));
            } else if constexpr (requires { jsonScope.template get<double>(*evaluatedKey); }) {
                vde->setDirect(jsonScope.template get<double>(*evaluatedKey).value_or(0.0));
            } else {
                static_assert(Utility::CompileTimeEvaluate::alwaysFalse(), "Unsupported key type for get()");
            }
        }
    };
    updateFromJson(context.self, linkedNumericValues.unstable.self);
    updateFromJson(context.other, linkedNumericValues.unstable.other);
    updateFromJson(context.global, linkedNumericValues.unstable.global);
    updateFromJson(Global::instance().getDocCache(), linkedNumericValues.unstable.resource);
    updateFromJson(emptyDoc(), linkedNumericValues.unstable.none);

    // Merge docs for context-married values using a temporary JSON
    if (!linkedNumericValues.unstable.local.empty()) {
        Data::JsonScope merged;
        context.combineLocal(merged);
        updateFromJson(merged, linkedNumericValues.unstable.local);
    }
    if (!linkedNumericValues.unstable.full.empty()) {
        Data::JsonScope merged;
        context.combineAll(merged);
        updateFromJson(merged, linkedNumericValues.unstable.full);
    }
}

//------------------------------------------
// Core Helper functions

Data::JsonScope const& Expression::emptyDoc() {
    thread_local Data::JsonScope const emptyDoc;
    return emptyDoc;
}

//------------------------------------------
// Parsing and compiling

void Expression::parseFullExpression() {
    parseIntoComponents();
    for (auto& component : components) {
        if (component.compile(teVariables) != 0) {
            compilationSuccessful = false;
        }
    }
    recalculateEvaluationInfo();
}

void Expression::parseIntoComponents() {
    std::vector<LateRegistration> lateRegistrations;
    components = ExpressionComponent::parseMultiple(
        fullExpression,
        [&](std::string_view const teName, std::string_view const key, ContextDeriver::TargetType const contextType) {
            registerVariable(teName, key, contextType, lateRegistrations);
        }
    );
    cache.values.resize(lateRegistrations.size());
    cache.teNames.resize(lateRegistrations.size());
    for (auto [i, lr] : lateRegistrations | Utility::Ranges::enumerate) {
        cache.teNames[i] = lr.teName;
        addTeVariable(lr.contextType, lr.key, cache.teNames[i], cache.values[i]);
    }
}

void Expression::printCompileError(ExpressionComponent const& component, int const error) const {
    std::string offendingChar;
    if (error <= 0 || static_cast<size_t>(error) > component.getStringRepresentation().size()) {
        offendingChar = "N/A (error position out of bounds)";
    } else {
        offendingChar = std::string(1, component.getStringRepresentation()[static_cast<size_t>(error) - 1]);
    }
    std::stringstream ss;
    ss << "-----------------------------------------------------------------" << "\n";
    ss << "Error compiling expression: '" << component.getStringRepresentation() << "' At position: " << std::to_string(error) << ", offending character: " << offendingChar << "\n";
    ss << "You might see this message multiple times due to expression parallelization." << "\n";
    ss << "\n";
    ss << "If you only see the start of your expression, make sure to encompass your expression in quotes" << "\n";
    ss << "Some functions assume that the expression is inside, e.g. argv[1]." << "\n";
    ss << "Example: " << "\n";
    ss << "if $(1+1)     echo here! # works" << "\n";
    ss << "if $(1 + 1)   echo here! # doesnt work!" << "\n";
    ss << "if '$(1 + 1)' echo here! # works" << "\n";
    ss << "\n";
    ss << "Registered functions and variables:\n";
    for (auto const& var : teVariables) {
        ss << "\t'" << var.name << "'\n";
    }
    ss << "\n";
    ss << "Expression evaluation will report an error marker." << "\n";
    ss << "\n";
    ss << "\n";

    // Send whole message to cerr at once, to avoid interleaving with other messages
    Global::capture().error.println(ss.str());
}

void Expression::registerVariable(std::string_view const teName, std::string_view const key, ContextDeriver::TargetType const contextType, std::vector<LateRegistration>& lateRegistrations) {
    // Check if variable exists in variables vector:
    bool const found = std::ranges::any_of(teVariables, [&](auto const& teVar) {
        return teVar.name == teName;
    });

    if (!found) {
        lateRegistrations.emplace_back(LateRegistration{
            .key = std::string(key),
            .teName = ShortName(teName),
            .contextType = contextType,
        });
    }
}

}   // namespace Nebulite::Interaction::Logic
