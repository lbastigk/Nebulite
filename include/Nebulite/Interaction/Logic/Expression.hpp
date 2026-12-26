#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSION_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSION_HPP

//------------------------------------------
// Includes

// Standard library
#include <array>
#include <cstddef>
#include <cstdint> // NOLINT
#include <cstring>
#include <expected>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponent.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
#include "Nebulite/Interaction/Logic/LinkedNumericValue.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Promise.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Data {
class JsonScope;
class ScopedKey;
class ScopedKeyView;
} // namespace Nebulite::Data

namespace Nebulite::Interaction::Logic {
class LinkedNumericValue;
struct ExpressionComponentVariable;
} // namespace Nebulite::Interaction::Logic

//------------------------------------------
namespace Nebulite::Interaction::Logic {
/**
 * @class Nebulite::Interaction::Logic::Expression
 * @brief The Expression class is responsible for parsing and evaluating expressions.
 * @details It supports variable registration, expression compilation, and evaluation.
 *          Expressions can be parsed from a string format and evaluated against JSON documents.
 *          Expressions are a mix of evaluations, variables and text:
 *          e.g.:
 *          "This script took {global:time.t} Seconds"
 *          "The rounded value is: $03.2f( {global:value} )"
 *          Supports explicit evaluation delay formatting with {n! ... }:
 *          Any variable wrapped in {!...} instead of {...} will be treated as pure text and will not be evaluated
 */
class Expression {
public:
    /**
     * @brief Constructs and parses an expression.
     * @details TinyExpr reports allocation and depth-limit failures as compilation failures
     *          rather than distinguishing them from each other.
     * @param expr The expression string to parse.
     * @throws std::bad_alloc on allocation failure, std::length_error for too many variables or an oversized string,
     *         or std::invalid_argument / std::out_of_range for an invalid evaluation delay.
     * @throws Exceptions from registered TinyExpr callbacks during compilation.
     */
    explicit Expression(std::string_view expr);

    /**
     * @brief Constructs an expression from recombined arguments.
     * @param expr The expression arguments.
     * @throws The same exceptions as the string-view constructor, including allocation failures.
     */
    explicit Expression(Utility::Args::SegmentedStringView const& expr);

    /**
     * @brief Destroys the expression and its compiled components.
     */
    ~Expression() noexcept = default;

    // disable copying
    Expression(Expression const&) = delete;
    Expression& operator=(Expression const&) = delete;

    /**
     * @brief Moves an expression.
     * @param other The expression to move from.
     */
    Expression(Expression&& other) noexcept = default;
    /**
     * @brief Replaces this expression with another.
     * @param other The expression to move from.
     * @return This expression.
     */
    Expression& operator=(Expression&& other) noexcept = default;

    /**
     * @brief Standard maximum recursion depth for nested expression evaluations.
     */
    static std::size_t constexpr standardRecursionDepth = 8;

    //------------------------------------------
    // Returnable checks

    /**
     * @brief Checks if the expression can be returned as a string without loss of information.
     * @return True if the expression can be returned as a string, false otherwise.
     */
    bool isReturnableAsString() const noexcept { return evaluationInfo.returnableAsString; }

    /**
     * @brief Checks if the expression can be returned as a boolean without loss of information.
     * @return True if the expression can be returned as a boolean, false otherwise.
     */
    bool isReturnableAsBool() const noexcept { return evaluationInfo.simpleExpression; }

    /**
     * @brief Checks whether all parsed evaluation components compiled successfully.
     * @details Invalid formatters and failed TinyExpr compilation are reported as failures.
     *          Text and variable components do not require TinyExpr compilation.
     *          Success does not guarantee a particular return type or successful runtime evaluation;
     *          use the returnability checks and, where needed, tryEvalAsBool separately.
     * @return True if no parsed evaluation component reported a compilation error; false otherwise.
     */
    bool isCompiled() const noexcept { return compilationSuccessful; }

    /**
     * @brief Checks if the expression can be returned as an integer without loss of information.
     * @details Not true if the expression is a simple expression with padding, e.g. $05i(...) would be a string, not an int.
     *          Only true for simple expressions with an int cast: $i(...)
     * @return True if the expression can be returned as an integer, false otherwise.
     */
    bool isReturnableAsInt() const noexcept { return evaluationInfo.simpleExpressionWithIntCast; }

    /**
     * @brief Checks if the expression can be returned as a double without loss of information.
     * @details Only true for simple expressions without any formatting, e.g. $(...) would be a double, but $03.2f(...) would be a string.
     * @return True if the expression can be returned as a double, false otherwise.
     * @todo does not work for malformed expressions such as "$("
     */
    bool isReturnableAsDouble() const noexcept { return evaluationInfo.simpleExpression; }

    /**
     * @brief Checks if the expression is always true, meaning it evaluates to a non-zero numeric value.
     * @details This is only true for simple expressions that evaluate to a non-zero numeric value, e.g. $(1) or $i(1).
     *          It is false for expressions that evaluate to zero, non-numeric values or expressions with padding/formatting
     *          that isn't just an integer cast.
     * @return True if the expression is always true, false otherwise.
     */
    bool isAlwaysTrue() const noexcept { return evaluationInfo.alwaysTrue; }

    //------------------------------------------
    // Actual evaluation functions

    /**
     * @brief Evaluates the expression and returns the result as a string.
     * @details Complex variables are allowed, but will be shortened to '[array]' or '{object}' if they are not convertible to a string.
     *          Invalid components produce [BAD_FORMATTER] or [BAD_EXPRESSION]; an invalid
     *          integer result produces [INTEGER_OUT_OF_RANGE]. An undifferentiated TinyExpr
     *          compilation failure produces [EXPRESSION_COMPILATION_FAILURE].
     *          Surrounding text is preserved.
     * @param context The context to evaluate the expression against.
     * @param recursionDepth The maximum recursion depth for nested evaluations. Defaults to standardRecursionDepth.
     * @return The result of the evaluation as a string.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access, transformations,
     *         nested expression construction, and registered TinyExpr callbacks.
     */
    [[nodiscard]] std::string eval(ContextScope const& context, std::size_t recursionDepth = standardRecursionDepth) const ;

    /**
     * @brief Canonical, typesafe evaluation function that returns a JSON document.
     * @details Failed mathematical components use the same markers as eval, stored as JSON strings.
     * @param context The context to evaluate the expression against.
     * @param recursionDepth The maximum recursion depth for nested evaluations. Defaults to standardRecursionDepth.
     * @return The result of the evaluation as a JSON document.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access, transformations,
     *         nested expression construction, and registered TinyExpr callbacks.
     */
    [[nodiscard]] Data::Json evalAsJson(ContextScope const& context, std::size_t recursionDepth = standardRecursionDepth) const ;

    /**
     * @brief Evaluates the expression and returns the result as a double.
     * @param context The context to evaluate the expression against.
     * @param promise A promise that the expression is returnable as a double. This is used to ensure type safety. This reduces conditional checks in hot loops.
     *                The promise itself does not affect the evaluation, it is for the user as a reminder that the expression must be returnable as a double.
     *                If that promise is not fulfilled, the evaluation can result in undefined behavior.
     * @return The result of the evaluation as a double.
     * @throws ExpressionEvaluationException if a nested variable key cannot be evaluated.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access, transformations,
     *         nested expression construction, and registered TinyExpr callbacks.
     */
    [[nodiscard]] double evalAsDouble(ContextScope const& context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsDouble> promise) const ;

    /**
     * @brief Evaluates the expression and returns the result as an integer.
     * @param context The context to evaluate the expression against.
     * @param promise A promise that the expression is returnable as an integer. This is used to ensure type safety. This reduces conditional checks in hot loops.
     *                The promise itself does not affect the evaluation, it is for the user as a reminder that the expression must be returnable as an integer.
     *                If that promise is not fulfilled, the evaluation can result in undefined behavior.
     * @return The result of the evaluation as an integer.
     * @throws std::out_of_range if the result is non-finite or outside the signed 64-bit range.
     * @throws ExpressionEvaluationException if a nested variable key cannot be evaluated.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access, transformations,
     *         nested expression construction, and registered TinyExpr callbacks.
     */
    [[nodiscard]] std::int64_t evalAsInt(ContextScope const& context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsInt> promise) const ;

    /**
     * @brief Evaluates the expression and returns the result as a boolean.
     * @param context The context to evaluate the expression against.
     * @param promise A promise that the expression is returnable as a boolean. This is used to ensure type safety. This reduces conditional checks in hot loops.
     *                The promise itself does not affect the evaluation, it is for the user as a reminder that the expression must be returnable as a boolean.
     *                If that promise is not fulfilled, the evaluation can result in undefined behavior.
     * @return The result of the evaluation as a boolean.
     * @throws ExpressionEvaluationException if a nested variable key cannot be evaluated.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access, transformations,
     *         nested expression construction, and registered TinyExpr callbacks.
     */
    [[nodiscard]] bool evalAsBool(ContextScope const& context, Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsBool> promise) const ;

    /**
     * @brief Evaluates a simple boolean expression without numeric-value fallbacks.
     * @param context The context to evaluate the expression against.
     * @return The boolean result, or std::nullopt on compilation, retrieval, nested-key, or NaN evaluation failure.
     * @throws std::bad_alloc on allocation failure, or exceptions from context access, transformations,
     *         nested expression construction, and registered TinyExpr callbacks.
     */
    [[nodiscard]] std::optional<bool> tryEvalAsBool(ContextScope const& context) const ;

    //------------------------------------------
    // Static functions for one-time evaluation

    /**
     * @brief Constructs and evaluates an expression as text.
     * @param input The expression to evaluate.
     * @param context The context to evaluate against.
     * @return The evaluated text.
     * @throws Exceptions from expression construction or string evaluation.
     */
    static std::string eval(std::string_view input, ContextScope const& context);

    /**
     * @brief Constructs and evaluates an expression as JSON.
     * @param input The expression to evaluate.
     * @param context The context to evaluate against.
     * @return The evaluated JSON value.
     * @throws Exceptions from expression construction or JSON evaluation.
     */
    static Data::Json evalAsJson(std::string_view input, ContextScope const& context);

    //------------------------------------------
    // Getter

    /**
     * @brief Gets the full expression string that was parsed.
     * @return The full expression string.
     */
    [[nodiscard]] std::string const& getFullExpression() const noexcept ;

private:
    friend struct ExpressionComponentVariable;

    /**
     * @brief Evaluates text and reports the first component error separately.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @param error Receives the first evaluation error, or is cleared on success.
     * @return The evaluated text, including any error markers.
     * @throws Exceptions from cache updates, component evaluation, or string allocation.
     */
    [[nodiscard]] std::string evalImpl(ContextScope const& context, std::size_t recursionDepth, std::optional<ExpressionError>& error) const;

    /**
     * @brief The maximum recursion depth without temporary string allocation
     * @details Used for Utility::Coordination::RecursionAllocator
     */
    static auto constexpr allocatedRecursionDepth = 8;

    //------------------------------------------
    // Evaluation info

    /**
     * @brief Info about the expressions evaluation-ability
     * @details Some expressions are not always castable to types like numeric values or strings
     *          without the loss of information
     */
    struct EvaluationInfo {
        /**
         * @brief Only true if the expression consists of a single component of type eval
         * @details No formatting is allowed, just $(...)
         */
        bool simpleExpression = false;

        /**
         * @brief Only true if the expression consists of a single component of type eval with cast to int
         * @details No leading zeros or other formatting is allowed, just $i(...)
         */
        bool simpleExpressionWithIntCast = false;

        /**
         * @brief Only false if the expression consists of a single component of type variable
         * @details This is because retrieving values without any additional text etc. has no implicit cast to string
         *          A single value could hold more complex types: "{global:someObject}",
         *          whereas "My value is: {global:value}" has an implicit cast to a string,
         *          as it is part of a larger string
         */
        bool returnableAsString = false;

        /**
         * @brief True if the expression is a simple non-zero numeric eval to evaluate
         * @details E.g.: $(1)
         */
        bool alwaysTrue = false;
    };

    /**
     * @brief Recalculates the cached returnability and constant-value information.
     */
    void recalculateEvaluationInfo() noexcept;

    /**
     * @brief Checks whether the expression is a nonzero numeric literal.
     * @return True if the literal is nonzero.
     */
    [[nodiscard]] bool calculateIsAlwaysTrue() const noexcept;

    EvaluationInfo evaluationInfo;
    bool compilationSuccessful = true;

    //------------------------------------------
    // Caching

    /**
     * @brief Unique ids for cache lookup
     */
    struct CacheId {
        uint64_t self = 0;
        uint64_t other = 0;
        uint64_t global = 0;
    } cacheId;

    /**
     * @brief TinyExpr variables are shortened using VariableNameGenerator.
     * @details 3 Characters are enough for 26^3 = 17576 unique variable names, which is more than enough for any expression.
     */
    struct ShortName {
        std::array<char, 4> data{};

        /**
         * @brief Constructs an empty short name.
         */
        ShortName() noexcept = default;

        /**
         * @brief Copies a short name into its fixed-size buffer.
         * @param s The name to copy.
         * @throws std::length_error if the name does not fit.
         * @throws std::bad_alloc if construction of the exception fails.
         */
        explicit ShortName(std::string_view const s) {
            if (s.size() >= sizeof(data)) {
                throw std::length_error("ShortName too long! Too many variables in expression.");
            }
            std::memcpy(data.data(), s.data(), s.size());
            data[s.size()] = '\0';
        }

        /**
         * @brief Views the null-terminated short name.
         * @return A view valid for the lifetime of this short name.
         */
        explicit operator std::string_view() const noexcept [[clang::lifetimebound]] {
            return {data.data()};
        }
    };

    /**
     * @brief Value to be registered after all components are parsed, for memory alignment
     */
    struct LateRegistration {
        std::string key;
        ShortName teName;
        ContextDeriver::TargetType contextType;
    };

    /**
     * @brief Memory alignment helper
     */
    struct Cache {
        std::vector<double> values;
        std::vector<ShortName> teNames;
    } cache;

    struct CacheError {
        std::string_view key;
        ExpressionError error;
    };

    /**
     * @struct Nebulite::Interaction::Logic::Expression::LinkedNumericValueLists
     * @brief Holds lists of LinkedNumericValue entries for different contexts.
     */
    mutable struct LinkedNumericValueLists {
        using LnvList = std::vector<std::unique_ptr<LinkedNumericValue>>;

        // Linkable as external cache, no multi-resolve or transformations
        // This works by Caching the first context used. If the new context address matches the first,
        // we can use the stable vd_list and simply copy double values.
        // Otherwise, we need to retrieve them from a document first, which is expensive
        struct Stable {
            LnvList self; // Variables from context self
            LnvList other; // Variables from context other
            LnvList global; // Variables from context global
        } stable;

        // With multi-resolve or transformations, key needs to be resolved each time
        struct Unstable {
            LnvList self; // Variables from context self with transformations or multi-resolve
            LnvList other; // Variables from context other with transformations or multi-resolve
            LnvList local; // Variables from context marrying: self and other
            LnvList global; // Variables from context global with transformations or multi-resolve
            LnvList full; // Variables from context marrying: self, other and global
            LnvList resource; // Variables from context resource with transformations or multi-resolve
            LnvList none; // Variables with no context with transformations or multi-resolve
        } unstable;

        /**
         * @brief Register a new LinkedNumericValue in the appropriate list based on the context type and its key.
         * @param contextType The context type to determine which list to register the value in.
         * @param key The key associated with the value
         * @param v The double reference to register
         * @throws std::bad_alloc or std::length_error if allocation or container growth fails.
         */
        void registerLnv(ContextDeriver::TargetType contextType, std::string_view key, double& v);
    } linkedNumericValues;

    /**
     * @brief Registers a variable
     * @param contextType The context to register for
     * @param k The key to register
     * @param teName The name of the variable in tinyexpr
     * @param v The double reference to register
     * @throws std::bad_alloc or std::length_error if allocation or container growth fails.
     */
    void addTeVariable(ContextDeriver::TargetType contextType, std::string_view k, ShortName const& teName, double& v);

    /**
     * @brief Updates caches to reflect current context
     * @param context The context to update caches for
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The errors encountered while resolving variable keys.
     * @throws Exceptions from context access, nested expression evaluation, or allocation.
     */
    [[nodiscard]] std::vector<CacheError> updateCaches(ContextScope const& context, std::size_t recursionDepth) const;

    /**
     * @brief Updates caches for a typed evaluation.
     * @param context The context to update caches for.
     * @throws ExpressionEvaluationException if a nested variable key fails.
     * @throws Exceptions from cache updates, including allocation and callback failures.
     */
    void updateCachesOrThrow(ContextScope const& context) const;

    /**
     * @brief Evaluates a potentially nested variable key.
     * @param key The key to evaluate.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The evaluated key or the nested evaluation error.
     * @throws Exceptions from expression construction, evaluation, or error reporting.
     */
    [[nodiscard]] static std::expected<std::string, ExpressionError> evaluateVariableKey(std::string_view key, ContextScope const& context, std::size_t recursionDepth);

    /**
     * @brief Updates the stable value caches based on the current context.
     * @details Either copies from first context via pointers (fast),
     *          or copies from the current context via json->get (slow)
     * @param context The current context to update stable value caches for
     * @throws Exceptions from context access or cache allocation.
     */
    void updateStableValues(ContextScope const& context) const ;

    /**
    * @brief Updates the unstable value caches based on the current context.
    * @details Evaluates member and fetches value from the context
    * @param context The current context to update unstable value caches for
    * @param recursionDepth The remaining depth for nested evaluations.
    * @param errors Receives errors encountered while resolving keys.
    * @throws Exceptions from context access, nested expression evaluation, or allocation.
    */
    void updateUnstableValues(ContextScope const& context, std::size_t recursionDepth, std::vector<CacheError>& errors) const;

    //------------------------------------------
    // Data

    /**
     * @brief Holds all parsed components from the expression.
     */
    std::vector<ExpressionComponent> components;

    /**
     * @brief Holds the full expression as a string.
     */
    std::string fullExpression;

    /**
     * @brief Collection of all registered variables and functions
     */
    std::vector<te_variable> teVariables; // Variables for TinyExpr evaluation

    //------------------------------------------
    // Core Helper functions

    /**
     * @brief Provides an empty JSON document that can be used as a context placeholder
     * @return The empty JSON document reference
     * @throws Exceptions from constructing the thread-local JSON document.
     */
    static Data::JsonScope const& emptyDoc();

    //------------------------------------------
    // Parsing and compiling

    /**
     * @brief Parses the internal full expression string with a constant reference to the document cache and the self and global JSON objects.
     * @throws Exceptions from parsing, allocation, or registered TinyExpr callbacks.
     */
    void parseFullExpression();

    /**
     * @brief Parses the given expression into a series of components.
     * @throws std::bad_alloc or std::length_error on allocation or container growth failure.
     * @throws std::invalid_argument or std::out_of_range for an invalid evaluation delay.
     */
    void parseIntoComponents();

    /**
     * @brief Prints a compilation error message to cerr, includes tips for fixing the error.
     * @param component The component that failed to compile.
     * @param error The TinyExpr error position or code.
     * @throws Exceptions from formatting, allocation, or error output.
     */
    void printCompileError(ExpressionComponent const& component, int error) const ;

    /**
     * @brief Registers a variable with the given name and key in the context of the component.
     *        Makes sure to only register variables that are not already registered.
     * @param teName The shortened name of the variable as used in TinyExpr.
     * @param key The key in the JSON document that the variable refers to.
     * @param contextType The context from which the variable is being registered.
     * @param lateRegistrations The list of cache register functions that add values to the cache.
     * @throws std::length_error if the short name or a container exceeds its size limit.
     * @throws std::bad_alloc on allocation failure.
     */
    void registerVariable(std::string_view teName, std::string_view key, ContextDeriver::TargetType contextType, std::vector<LateRegistration>& lateRegistrations);
};

} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSION_HPP
