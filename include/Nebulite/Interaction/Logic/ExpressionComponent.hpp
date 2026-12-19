#ifndef NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENT_HPP
#define NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENT_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <cstdint>
#include <expected>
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
    ~ExpressionComponent() = default;

    // disable copying
    ExpressionComponent(ExpressionComponent const&) = delete;
    ExpressionComponent& operator=(ExpressionComponent const&) = delete;

    // enable moving
    ExpressionComponent(ExpressionComponent&& other) = default ;
    ExpressionComponent& operator=(ExpressionComponent&& other) = default ;

    void reset();

    //------------------------------------------
    // Component generation methods

    /**
     * @brief Parses an expression into its text, variable, and eval components.
     * @param expression The full expression to parse.
     * @param registerVariableCallback Called synchronously for each variable inside an eval component.
     *        The callback must copy any string views it needs to keep.
     * @return The parsed components in expression order.
     */
    static std::vector<ExpressionComponent> parseMultiple(std::string_view expression, std::function<void(std::string_view, std::string_view, ContextDeriver::TargetType)> const& registerVariableCallback);

    //------------------------------------------
    // Compile

    /**
     * @brief Compiles a component, if its of type Expression
     * @param teVariables The vector of TinyExpr variables
     */
    int compile(std::vector<te_variable> const& teVariables);

    //------------------------------------------
    // Getter

    [[nodiscard]]  std::string const& getStringRepresentation() const ;

    //------------------------------------------
    // Returnability

    [[nodiscard]] bool isSimpleExpression() const noexcept ;

    [[nodiscard]] bool isSimpleExpressionWithIntCast() const noexcept ;

    [[nodiscard]] bool isReturnableAsString() const noexcept;

    //------------------------------------------
    // Evaluation

    /**
     * @brief Evaluates the component as a string.
     * @param result The string to store the evaluation result.
     * @param context The context to evaluate against.
     * @param recursionDepth The current recursion depth for nested evaluations.
     */
    void eval(std::string& result, ContextScope const& context, std::size_t recursionDepth) const ;

    /**
     * @brief Evaluates the component as a double.
     * @details Only valid if the component is returnable as double or int!
     * @tparam F The type of the function object to update caches.
     * @param cacheUpdater The function object to update caches.
     * @return The evaluation result as a double.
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
     */
    template<typename F>
    [[nodiscard]] Data::Json evalAsJson(ContextScope const& context, std::size_t const recursionDepth, F cacheUpdater) const {
        cacheUpdater();
        return evalAsJsonImpl(context, recursionDepth);
    }

private:
    std::variant<ExpressionComponentText, ExpressionComponentVariable, ExpressionComponentEval> component;

    explicit ExpressionComponent(ExpressionComponentText text) : component(std::move(text)) {}
    explicit ExpressionComponent(ExpressionComponentVariable variable) : component(std::move(variable)) {}
    explicit ExpressionComponent(ExpressionComponentEval eval) : component(std::move(eval)) {}

    enum class KeyEvaluationInfo : std::uint8_t {
        maximumDepthReached, // Could not resolve due to maximum depth reached
        noNesting, // No nested variables found
    };

    /**
     * @brief For variable component handling. Evaluates any inner expressions/variables within the component's key and returns the resulting key.
     * @details If the key, for example is nested: {global:{self:info.requiredKey}}, it turns into {global:evaluatedValueOfRequiredKey}
     *          and fetches that value from the global document.
     * @param context The context to evaluate against.
     * @param recursionDepth The current recursion depth for nested evaluations.
     * @return The evaluated string if successful, or std::nullopt if evaluation fails.
     */
    [[nodiscard]] std::expected<std::string, KeyEvaluationInfo> evaluateKey(ContextScope const& context, std::size_t recursionDepth) const ;

    [[nodiscard]] std::optional<std::pair<std::string, ContextDeriver::TargetType>> handleNesting(ContextScope const& context, std::size_t recursionDepth) const ;

    /**
     * @brief Handles the evaluation of a variable component as a string.
     * @details Takes care of proper conversion to string, with abbreviated representations for non-value types (arrays, objects and null).
     * @param token The string to populate with the evaluated value.
     * @param context The context to evaluate against.
     * @param recursionDepth The current recursion depth for nested evaluations.
     * @return True if the evaluation was successful, false otherwise.
     */
    bool evalComponentTypeVariable(std::string& token, ContextScope const& context, std::size_t recursionDepth) const ;

    /**
     * @brief Handles the evaluation of a variable component as a JSON value.
     * @details Populates the provided JSON object with the evaluated value, preserving its type.
     * @param token The JSON object to populate with the evaluated value.
     * @param context The context to evaluate against.
     * @param recursionDepth The current recursion depth for nested evaluations.
     * @return True if the evaluation was successful, false otherwise.
     */
    bool evalComponentTypeVariable(Data::Json& token, ContextScope const& context, std::size_t recursionDepth) const ;

    /**
     * @brief Handles the evaluation of an eval component.
     * @param token The string to populate with the evaluated value.
     */
    void evalComponentTypeEval(std::string& token) const ;

    //------------------------------------------
    // Evaluation

    [[nodiscard]] double evalAsDoubleImpl() const ;

    [[nodiscard]] Data::Json evalAsJsonImpl(ContextScope const& context, std::size_t recursionDepth) const ;
};

} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_EXPRESSIONCOMPONENT_HPP
