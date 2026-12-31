//------------------------------------------
// Includes

// Standard library
#include <array>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/General.hpp"
#include "Nebulite/Module/Transformation/Assertions.hpp"
#include "Nebulite/Module/Transformation/String.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Promise.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

Constants::Event General::expressionNestedErrors() {
    using Interaction::Logic::ExpressionError;
    using Interaction::Logic::ExpressionEvaluationException;
    Data::JsonScope scope;
    Interaction::ContextScope const context{scope, scope, scope};
    using Interaction::Logic::Expression;
    auto constexpr promise = Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsDouble>{};
    struct NestedCase {
        std::string_view source;
        ExpressionError error;
    };
    std::array constexpr nestedCases{
        NestedCase{.source = "$({global:$.2i(1)}+1)", .error = ExpressionError::badFormatter},
        NestedCase{.source = "$({global:$(1+)}+1)", .error = ExpressionError::badExpression},
        NestedCase{.source = "$({global:$1i(1/0)}+1)", .error = ExpressionError::integerOutOfRange},
    };
    for (auto const& [source, expected] : nestedCases) {
        Expression const expression(source);
        if (!expression.isReturnableAsDouble()) {
            throw std::logic_error("Nested expression is not returnable as a double");
        }
        bool caught = false;
        try {
            (void) expression.evalAsDouble(context, promise);
        } catch (ExpressionEvaluationException const& exception) {
            if (exception.error() != expected) {
                throw std::logic_error("Nested numeric evaluation reported the wrong error");
            }
            caught = true;
        }
        if (!caught) {
            throw std::logic_error("Nested numeric evaluation did not throw an expression evaluation exception");
        }
    }
    return Constants::Event::success;
}

namespace {
void checkStringAssertionFailure(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& scope, std::string_view const message) {
    try {
        (void) Transformation::Assertions::assertEqualsString(args, scope);
    } catch (std::runtime_error const& exception) {
        if (std::string_view(exception.what()) == message) {
            return;
        }
        throw std::logic_error("String equality assertion reported an incorrect error");
    }
    throw std::logic_error("String equality assertion unexpectedly succeeded");
}
} // namespace

Constants::Event General::stringTransformationArguments() {
    // Construct empty segments directly: command parsing does not preserve them.
    Data::JsonScope scope;
    scope.set(Data::ScopedKey(""), "abc");
    using Transform = Transformation::String;
    using Args = Utility::Args::SegmentedStringView;
    std::array<std::string_view, 3> constexpr padArgs{"pad", "2", ""};
    std::array<std::string_view, 2> constexpr emptyArg{"name", ""};
    std::array<std::string_view, 3> constexpr replaceArgs{"replace", "", "x"};
    for (auto const fn : {&Transform::lPad, &Transform::rPad, &Transform::lPadNumeric,
                          &Transform::rPadNumeric, &Transform::lPadNonNumeric, &Transform::rPadNonNumeric,}) {
        if (fn(Args(padArgs.data(), padArgs.size()), scope)) {
            throw std::logic_error("Padding accepted an explicitly empty character");
        }
    }
    if (Transform::split(Args(emptyArg.data(), emptyArg.size()), scope)
        || Transform::replace(Args(emptyArg.data(), emptyArg.size()), scope)
        || Transform::replace(Args(replaceArgs.data(), replaceArgs.size()), scope)) {
        throw std::logic_error("String transformation accepted an explicitly empty target or delimiter");
    }
    if (scope.get<std::string>(Data::ScopedKey("")) != "abc") {
        throw std::logic_error("Invalid string transformation changed the input");
    }
    // Non-numeric padding must reject invalid arguments even for numeric input.
    scope.set(Data::ScopedKey(""), "12");
    if (Transform::lPadNonNumeric(Args(padArgs.data(), padArgs.size()), scope)
        || Transform::rPadNonNumeric(Args(padArgs.data(), padArgs.size()), scope)) {
        throw std::logic_error("Conditional padding accepted an empty character on a no-op");
    }

    std::array<std::string_view, 1> constexpr noArgument{"name"};
    std::array<std::string_view, 3> constexpr multipleArgs{"name", "alpha", "beta"};
    std::array<std::string_view, 3> constexpr emptyFirst{"name", "", "alpha"};
    std::array<std::string_view, 3> constexpr emptyLast{"name", "alpha", ""};
    std::array<std::span<std::string_view const>, 5> const comparisonArgs{
        noArgument, emptyArg, multipleArgs, emptyFirst, emptyLast,
    };
    std::array<std::string_view, 7> constexpr comparisonValues{
        "", " ", "alpha", "alpha beta", " alpha beta ", "beta", "beta alpha",
    };
    Data::ScopedKey const rootKey("");
    for (auto const arguments : comparisonArgs) {
        Args const args(arguments);
        auto const expected = args.recombineSubspan(1);
        auto const pattern = args.size() > 1 ? expected : " ";
        for (auto const value : comparisonValues) {
            auto const check = [&](auto const transform, bool const expectedResult) {
                scope.set(rootKey, std::string(value));
                if (!transform(args, scope) || scope.get<bool>(rootKey) != expectedResult) {
                    throw std::logic_error("String comparison did not match recombined argument semantics");
                }
            };
            check(&Transform::strcompareEquals, value == expected);
            check(&Transform::strcompareContains, value.contains(pattern));
            check(&Transform::strcompareStartsWith, value.starts_with(pattern));
            check(&Transform::strcompareEndsWith, value.ends_with(pattern));
        }
        scope.set(rootKey, expected);
        if (!Transformation::Assertions::assertEqualsString(args, scope)) {
            throw std::logic_error("String equality assertion rejected a matching value");
        }
    }
    Args const args(multipleArgs);
    scope.set(rootKey, "different");
    checkStringAssertionFailure(args, scope, "assert equals string: JSON value 'different' does not equal expected string 'alpha beta'");
    scope.setEmptyArray(rootKey);
    checkStringAssertionFailure(args, scope, "assert equals string: Current JSON value is not a basic value, expected string: alpha beta");
    return Constants::Event::success;
}

namespace {
class MathModifier {
public:
    static double add(Utility::Args::SegmentedStringView const& args, double const input) {
        double sum = input;
        // Add all arguments but the first (which is the function name)
        for (auto const& arg : args.subspan(1)) {
            try {
                sum += std::stod(std::string(arg));
            } catch (std::invalid_argument const&) {
                // Ignore invalid arguments
                return std::numeric_limits<double>::quiet_NaN();
            }
        }
        return sum;
    }
};
} // namespace

Constants::Event General::testFuncTree() const {
    // Build a FuncTree
    Utility::Args::FuncTree<double, double> testTree("TestFuncTree", 0.0, std::numeric_limits<double>::quiet_NaN(), domain.capture);

    std::string_view constexpr addName = "add";
    std::string_view constexpr addDesc = "Adds all provided numbers to the input number.\nUsage: <name> add num1 num2 ... numN";

    // Using the DomainModule bindFunctionStatic to bind the add method, otherwise we would need to do some complex template/visit gymnastics here
    bindFunctionStatic(&testTree, &MathModifier::add, addName, addDesc);

    // Call the function
    auto constexpr funcCall = "<name> add 1.5 2.5 3.0";
    double const result = testTree.parseStr(funcCall, 0.0);
    domain.capture.log.println("FuncTree result for call '", funcCall, "': ", result);
    return Constants::Event::success;
}

Constants::Event General::selfOtherGlobalEvaluation() const {
    Data::ScopedKey const key("testKey");
    auto globalScope = Data::JsonScope();
    globalScope.set(key, 3);

    // Test 1: separate scopeBase
    {
        Data::JsonScope self1;
        self1.set(key, 1);
        Data::JsonScope other1;
        other1.set(key, 2);
        Interaction::Logic::Expression const expr("{self:testKey} {other:testKey} {global:testKey}");
        domain.capture.log.println(expr.eval({self1, other1, globalScope}));
    }

    // Test 2: share managed scopeBase
    {
        Data::Json selfAndOther;
        auto& self2 = selfAndOther.shareManagedScope("self.");
        auto& other2 = selfAndOther.shareManagedScope("other.");
        self2.set(key, 5);
        other2.set(key, 4);
        Interaction::Logic::Expression const expr("{self:testKey} {other:testKey} {global:testKey}");
        domain.capture.log.println(expr.eval({self2, other2, globalScope}));
    }
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
