#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENT_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENT_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// External
#include <tinyexpr.h>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentEval.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentText.hpp"
#include "Nebulite/Interaction/Logic/ExpressionComponentVariable.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {
/**
 * @struct Nebulite::Interaction::Logic::ExpressionComponent
 * @brief Represents a single component in an expression, such as a variable, evaluation, or text.
 * @details Holds information about a specific part of the expression,
 *          including its type, source, and any associated metadata.
 */
class ExpressionComponent {
public:
    /**
     * @brief Destroys the component.
     */
    ~ExpressionComponent() noexcept = default;

    // disable copying
    ExpressionComponent(ExpressionComponent const&) = delete;
    ExpressionComponent& operator=(ExpressionComponent const&) = delete;

    /**
     * @brief Moves a component.
     * @param other The component to move from.
     */
    ExpressionComponent(ExpressionComponent&& other) noexcept = default ;
    /**
     * @brief Replaces this component with another.
     * @param other The component to move from.
     * @return This component.
     */
    ExpressionComponent& operator=(ExpressionComponent&& other) noexcept = default ;

    /**
     * @brief Releases a compiled evaluation and resets its compilation state.
     */
    void reset() noexcept;

    //------------------------------------------
    // Component generation methods

    /**
     * @brief Parses an expression into its text, variable, and eval components.
     * @param expression The full expression to parse.
     * @param registerVariableCallback Called synchronously for each variable inside an eval component.
     *        The callback must copy any string views it needs to keep.
     * @return The parsed components in expression order.
     * @throws std::bad_alloc on allocation failure, and exceptions from registerVariableCallback.
     * @throws std::length_error if a string or container exceeds its size limit.
     * @throws std::invalid_argument or std::out_of_range for an invalid evaluation delay.
     */
    static std::vector<ExpressionComponent> parseMultiple(std::string_view expression, std::function<void(std::string_view, std::string_view, ContextDeriver::TargetType)> const& registerVariableCallback);

    //------------------------------------------
    // Compile

    /**
     * @brief Compiles a component, if its of type Expression
     * @param teVariables The vector of TinyExpr variables
     * @return Zero on success, otherwise a TinyExpr error position or a negative error code.
     * @throws Exceptions from registered TinyExpr callbacks.
     */
    int compile(std::vector<te_variable> const& teVariables);

    //------------------------------------------
    // Getter

    /**
     * @brief Gets the component's stored representation.
     * @return A reference valid for the lifetime of this component.
     * @throws std::bad_variant_access if the component variant is valueless.
     */
    [[nodiscard]] std::string const& getStringRepresentation() const;

    //------------------------------------------
    // Returnability

    /**
     * @brief Checks for a compiled, unformatted numeric evaluation.
     * @return True if the component is a simple numeric evaluation.
     */
    [[nodiscard]] bool isSimpleExpression() const noexcept ;

    /**
     * @brief Checks for a compiled evaluation with only an integer cast.
     * @return True if the component has only an integer cast.
     */
    [[nodiscard]] bool isSimpleExpressionWithIntCast() const noexcept ;

    /**
     * @brief Checks whether string evaluation preserves the component's type.
     * @return False for variable components, true otherwise.
     */
    [[nodiscard]] bool isReturnableAsString() const noexcept;

    /**
     * @brief Checks whether an evaluation uses a dynamic variable key.
     * @param key The context-stripped key to find.
     * @return True if the key is used by this evaluation.
     */
    [[nodiscard]] bool usesVariableKey(std::string_view key) const noexcept;

    //------------------------------------------
    // Evaluation

    /**
     * @brief Evaluates the component as a string.
     * @details Failed eval components produce [BAD_FORMATTER], [BAD_EXPRESSION],
     *          [EXPRESSION_COMPILATION_FAILURE], [NOT_COMPILED], or [INTEGER_OUT_OF_RANGE]
     *          as appropriate.
     * @param result The string to store the evaluation result.
     * @param context The context to evaluate against.
     * @param recursionDepth The current recursion depth for nested evaluations.
     * @return The error represented by the marker, or std::nullopt on success.
     * @throws std::bad_alloc or std::length_error on string allocation or growth failure.
     * @throws Exceptions from context access, transformations, nested expressions, or TinyExpr callbacks.
     */
    std::optional<ExpressionError> eval(std::string& result, ContextScope const& context, std::size_t recursionDepth) const ;

    /**
     * @brief Evaluates the component as a double.
     * @details Only valid if the component is returnable as double or int!
     * @tparam F The type of the function object to update caches.
     * @param cacheUpdater The function object to update caches.
     * @return The evaluation result as a double.
     * @throws Exceptions from cacheUpdater or registered TinyExpr callbacks.
     */
    template<typename F>
    [[nodiscard]] double evalAsDouble(F cacheUpdater) const {
        cacheUpdater();
        return evalAsDoubleImpl();
    }

    /**
     * @brief Evaluates the component as a JSON object.
     * @tparam F The type of the function object to update caches.
     * @param context The context of the interaction
     * @param recursionDepth The current recursion depth for nested evaluations.
     * @param cacheUpdater The function object to update caches.
     * @return The evaluation result as a JSON object.
     * @throws std::bad_alloc on allocation failure, or exceptions from cacheUpdater, context access,
     *         transformations, nested expressions, or registered TinyExpr callbacks.
     */
    template<typename F>
    [[nodiscard]] Data::Json evalAsJson(ContextScope const& context, std::size_t const recursionDepth, F cacheUpdater) const {
        cacheUpdater();
        return evalAsJsonImpl(context, recursionDepth);
    }

private:
    std::variant<ExpressionComponentText, ExpressionComponentVariable, ExpressionComponentEval> component;

    /**
     * @brief Wraps a text component.
     * @param text The component to move in.
     */
    explicit ExpressionComponent(ExpressionComponentText text) noexcept : component(std::move(text)) {}
    /**
     * @brief Wraps a variable component.
     * @param variable The component to move in.
     */
    explicit ExpressionComponent(ExpressionComponentVariable variable) noexcept : component(std::move(variable)) {}
    /**
     * @brief Wraps an evaluation component.
     * @param eval The component to move in.
     */
    explicit ExpressionComponent(ExpressionComponentEval eval) noexcept : component(std::move(eval)) {}

    //------------------------------------------
    // Evaluation

    /**
     * @brief Evaluates a compiled numeric component without updating caches.
     * @return The numeric result.
     * @throws Exceptions from registered TinyExpr callbacks.
     */
    [[nodiscard]] double evalAsDoubleImpl() const ;

    /**
     * @brief Evaluates a component as JSON without updating caches.
     * @param context The context to evaluate against.
     * @param recursionDepth The remaining depth for nested evaluations.
     * @return The evaluated JSON value.
     * @throws Exceptions from allocation, context access, nested evaluation, or TinyExpr callbacks.
     */
    [[nodiscard]] Data::Json evalAsJsonImpl(ContextScope const& context, std::size_t recursionDepth) const ;
};

} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENT_HPP
