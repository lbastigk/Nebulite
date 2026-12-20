//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/Logic/ExpressionError.hpp"
#include "Nebulite/Math/FFT.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest.hpp"
#include "Nebulite/Module/Transformation/String.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"
#include "Nebulite/Utility/Promise.hpp"
#include "Nebulite/Utility/StringHandler.hpp"
#include "Nebulite/Utility/Testing.hpp"
#include "Nebulite/Utility/Time.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace {

Constants::Event FeatureTest::updateHook() {
    return Constants::Event::success;
}

// General

Constants::Event FeatureTest::expressionErrorMarkers() {
    using Interaction::Logic::ExpressionError;
    using Interaction::Logic::ExpressionEvaluationException;
    std::array constexpr cases{
        std::pair{ExpressionError::badFormatter, std::string_view("[BAD_FORMATTER]")},
        std::pair{ExpressionError::badExpression, std::string_view("[BAD_EXPRESSION]")},
        std::pair{ExpressionError::compilationFailure, std::string_view("[EXPRESSION_COMPILATION_FAILURE]")},
        std::pair{ExpressionError::integerOutOfRange, std::string_view("[INTEGER_OUT_OF_RANGE]")},
        std::pair{ExpressionError::notCompiled, std::string_view("[NOT_COMPILED]")},
        std::pair{ExpressionError::maximumRecursionDepth, std::string_view("[MAXIMUM_RECURSION_DEPTH]")},
    };
    for (auto const& [error, marker] : cases) {
        try {
            throw ExpressionEvaluationException(error);
        } catch (ExpressionEvaluationException const& exception) {
            std::exception const& base = exception;
            if (exception.error() != error || base.what() != marker) {
                throw std::logic_error("Expression evaluation exception has an incorrect error or marker");
            }
        }
    }

    Data::JsonScope scope;
    Interaction::ContextScope const context{scope, scope, scope};
    using Interaction::Logic::Expression;
    auto constexpr promise = Utility::Promise<Utility::PromiseType::FunctionVerified, &Expression::isReturnableAsDouble>{};
    struct NestedCase {
        std::string_view source;
        ExpressionError error;
        std::string_view marker;
    };
    std::array constexpr nestedCases{
        NestedCase{.source = "$({global:$.2i(1)}+1)", .error = ExpressionError::badFormatter, .marker = "[BAD_FORMATTER]"},
        NestedCase{.source = "$({global:$(1+)}+1)", .error = ExpressionError::badExpression, .marker = "[BAD_EXPRESSION]"},
        NestedCase{.source = "$({global:$1i(1/0)}+1)", .error = ExpressionError::integerOutOfRange, .marker = "[INTEGER_OUT_OF_RANGE]"},
    };
    for (auto const& [source, expected, marker] : nestedCases) {
        Expression const expression(source);
        if (!expression.isReturnableAsDouble()) {
            throw std::logic_error("Nested expression is not returnable as a double");
        }
        bool caught = false;
        try {
            (void) expression.evalAsDouble(context, promise);
        } catch (ExpressionEvaluationException const& exception) {
            if (exception.error() != expected || exception.what() != marker) {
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

Constants::Event FeatureTest::stringTransformationArguments() {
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

Constants::Event FeatureTest::testFuncTree() const {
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

Constants::Event FeatureTest::selfOtherGlobalEvaluation() const {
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

// Keys

Constants::Event FeatureTest::keyCombination(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() < 3) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (args.size() > 3) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }
    auto const key1 = args[1] == "<empty>" ? "" : args[1];
    auto const key2 = args[2] == "<empty>" ? "" : args[2];
    auto const key = Data::ScopedKey(key1).addMember(key2);
    domain.capture.log.println(key.view().toString());
    return Constants::Event::success;
}

Constants::Event FeatureTest::findParentKey(Utility::Args::SegmentedStringView const& args) const {
    auto const key = args.recombineSubspan(1);
    domain.capture.log.println(Data::Json::findParentKey(key));
    return Constants::Event::success;
}

Constants::Event FeatureTest::largeFft(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    auto size = Utility::Convert::Cast::String::to<std::size_t>(args[1]);
    if (!size.has_value()) {
        return Constants::StandardCapture::Warning::Functional::invalidArgument(domain.capture);
    }

    std::vector data(size.value(), 0.0);
    for (std::size_t i = 0; i < size.value(); ++i) {
        data[i] = static_cast<double>(i % 100); // Fill with some sample data
    }

    auto const start = Utility::Time::getTime();
    auto const result = Math::Fft::fft(data);
    auto const end = Utility::Time::getTime();

    domain.capture.log.println("FFT of size ", size.value(), " computed. Took ", end - start, " ms. First 10 results of ", result.size(), " total:");
    for (std::size_t i = 0; i < std::min(result.size(), static_cast<std::size_t>(10)); ++i) {
        domain.capture.log.println(result[i]);
    }
    if (result.size() != std::bit_ceil(size.value())) {
        domain.capture.error.println("FFT result size mismatch: expected ", std::bit_ceil(size.value()), " but got ", result.size());
        return Constants::Event::error;
    }
    return Constants::Event::success;
}

namespace {
std::array constexpr strings{
    "a b",
    // Simple whitespace tests
    "",
    " ",
    "  ",
    // Usual inputs
    "Hello world! These are split args.",
    "This  is  a  string  with  multiple  whitespaces",
    "This is  a   string   with  changing whitespaces",
    "ThisIsAStringWithoutWhitespaces",
    "one two three four five",
    "alpha beta gamma delta",
    "abababa",
    "repeat repeat repeat",
    "punctuation,! mixed.with; words?",
    " This is a string with a starting whitespace",
    "This is a string with an ending whitespace ",
    "  This is a string with two starting whitespaces",
    "This is a string with two ending whitespaces  ",
    "  alpha  beta   gamma  ",
    "Whitespaces.",
    "whitespaces.",
    " Whitespaces.",
    " whitespaces. ",
    "Whitespaces. ",
    "whitespaces. ",
    " Whitespaces. ",
    " whitespaces. ",
    // Some more tests with shortest words
    "a",
    " a",
    "a ",
    " a ",
    "  a",
    "a  ",
    "  a  ",
    "a   ",
    "   a",
    "   a   ",
    "a b",
    " a b ",
    "  a b  ",
    "   a b   ",
};
std::array constexpr containsValues = {
    "",
    " ",
    "  ",
    "   ",
    "This is",
    "This  is",
    "world! These",
    "These are split",
    "split args.",
    "multiple whitespaces",
    "changing whitespaces",
    "one two three",
    "two three four",
    "alpha beta",
    "beta gamma delta",
    "ababa",
    "babab",
    "repeat repeat",
    "punctuation,! mixed.with;",
    "not present",
    "a",
    "b",
    "a b",
    "a b ",
    " a b",
    " a b ",
    "  a b  ",
    "string",
    "String",
    "with",
    "With",
    "whitespaces",
    "whitespace",
    "whitespaces ",
    "whitespace ",
    "whitespaces. ",
    "whitespaces.",
    "ThisIsAStringWithoutWhitespaces",
};
} // namespace

Constants::Event FeatureTest::segmentedStringViewCompare() const {
    try{
        // Use test data
        for (auto const* strRaw : strings) {
            auto const str = std::string_view(strRaw);
            auto const args = Utility::StringHandler::split(str, ' ');
            auto const ssv = Utility::Args::SegmentedStringView(args);

            Utility::Testing::assume(ssv.characterCount() == str.size(), "Expected character count to match the source string for '", str, "'");
            Utility::Testing::assume(ssv == ssv, "Expected segmented string view operator== to match itself for '", str, "'"); // NOLINT
            Utility::Testing::assume(ssv == str, "Expected segmented string view operator== to match the source string for '", str, "'");
            Utility::Testing::assume(ssv.beginsWith(ssv), "Expected segmented string view '", str, "' to begin with itself (full)");
            Utility::Testing::assume(ssv.endsWith(ssv), "Expected segmented string view '", str, "' to end with itself (full)");

            // Each string must not be equal with string+" " or " "+string
            auto const strA = std::string(str) + " ";
            auto const strB = std::string(" ") + str;
            auto const argsA = Utility::StringHandler::split(strA, ' ');
            auto const argsB = Utility::StringHandler::split(strB, ' ');
            auto const ssvA = Utility::Args::SegmentedStringView(argsA);
            auto const ssvB = Utility::Args::SegmentedStringView(argsB);
            Utility::Testing::assume(ssv != strA, "Expected segmented string view to not be equal to string '", strA, "'");
            Utility::Testing::assume(ssv != strB, "Expected segmented string view to not be equal to string '", strB, "'");
            Utility::Testing::assume(ssv != ssvA && ssvA != ssv, "Expected segmented string view to not be equal to ssv from string '", strA, "'");
            Utility::Testing::assume(ssv != ssvB && ssvB != ssv, "Expected segmented string view to not be equal to ssv from string '", strB, "'");

            // Compare substrings
            for (size_t i = 0; i < str.size(); ++i) {
                auto const left = str.substr(0, i);
                auto const right = str.substr(i);
                auto const argsLeft = Utility::StringHandler::split(left, ' ');
                auto const argsRight = Utility::StringHandler::split(right, ' ');

                // Compare against substrings
                Utility::Testing::assume(ssv.beginsWith(left), "Expected segmented string view '", str, "' to start with '", left, "'");
                Utility::Testing::assume(ssv.endsWith(right), "Expected segmented string view '", str, "' to end with '", right, "'");

                // Compare against another SegmentedStringView
                auto const ssvLeft = Utility::Args::SegmentedStringView(argsLeft);
                auto const ssvRight = Utility::Args::SegmentedStringView(argsRight);
                Utility::Testing::assume(ssv.beginsWith(ssvLeft), "Expected segmented string view '", str, "' to begin with itself until index ", i);
                Utility::Testing::assume(ssv.endsWith(ssvRight), "Expected segmented string view '", str, "' to end with itself from index ", i);

                // Additional checks, if possible
                if (!str.ends_with(left)) {
                    Utility::Testing::assume(!ssv.endsWith(left), "Expected segmented string view '", str, "' to not end with the left substring '", left, "'");
                    Utility::Testing::assume(!ssv.endsWith(ssvLeft), "Expected segmented string view '", str, "' to not end with the left ssv substring from '", left, "'");
                }
                else {
                    Utility::Testing::assume(ssv.endsWith(left), "Expected segmented string view '", str, "' to end with the left substring '", left, "'");
                    Utility::Testing::assume(ssv.endsWith(ssvLeft), "Expected segmented string view '", str, "' to end with the left ssv substring from '", left, "'");
                }
                if (!str.starts_with(right)) {
                    Utility::Testing::assume(!ssv.beginsWith(right), "Expected segmented string view '", str, "' to not begin with the right substring '", right, "'");
                    Utility::Testing::assume(!ssv.beginsWith(ssvRight), "Expected segmented string view '", str, "' to not begin with the right ssv substring from '", right, "'");
                }
                else {
                    Utility::Testing::assume(ssv.beginsWith(right), "Expected segmented string view '", str, "' to begin with the right substring '", right, "'");
                    Utility::Testing::assume(ssv.beginsWith(ssvRight), "Expected segmented string view '", str, "' to begin with the right ssv substring from '", right, "'");
                }
            }
        }
        domain.capture.log.println("SegmentedStringView test passed.");
        return Constants::Event::success;
    } catch (std::runtime_error& e) {
        domain.capture.log.println("SegmentedStringView test failed: ", e.what());
        return Constants::Event::error;
    }
}

Constants::Event FeatureTest::segmentedStringViewContains() const {
    try {
        for (auto const* strRaw : strings) {
            auto const str = std::string_view(strRaw);
            auto const args = Utility::StringHandler::split(str, ' ');
            auto const ssv = Utility::Args::SegmentedStringView(args);

            // Check for contains values
            for (auto const* valRaw : containsValues) {
                // ssv-string_view compare
                auto const val = std::string_view(valRaw);
                Utility::Testing::assume(
                    ssv.contains(val) == str.contains(val),
                    "Mismatch between contains methods ssv-string_view for value: '", val, "'. String is: '", str, "'"
                );

                // ssv-ssv compare
                auto const valArgs = Utility::StringHandler::split(val, ' ');
                auto const ssvVal = Utility::Args::SegmentedStringView(valArgs);
                Utility::Testing::assume(
                    ssv.contains(ssvVal) == str.contains(val),
                    "Mismatch between contains methods ssv-ssv for value: '", val, "'. String is: '", str, "'"
                );
            }

            // Each string must contain each substring of itself
            for (size_t i = 0; i < str.size(); ++i) {
                auto const left = str.substr(0, i);
                auto const right = str.substr(i);
                auto const argsLeft = Utility::StringHandler::split(left, ' ');
                auto const argsRight = Utility::StringHandler::split(right, ' ');

                // Compare against substrings
                Utility::Testing::assume(ssv.contains(left), "Expected segmented string view to contain '", left, "'");
                Utility::Testing::assume(ssv.contains(right), "Expected segmented string view to contain '", right, "'");

                // Compare against another SegmentedStringView
                auto const ssvLeft = Utility::Args::SegmentedStringView(argsLeft);
                auto const ssvRight = Utility::Args::SegmentedStringView(argsRight);
                Utility::Testing::assume(ssv.contains(ssvLeft), "Expected segmented string view to contain '", left, "' as ssv");
                Utility::Testing::assume(ssv.contains(ssvRight), "Expected segmented string view to contain '", right, "' as ssv");
            }
        }

        domain.capture.log.println("SegmentedStringView test passed.");
        return Constants::Event::success;
    } catch (std::runtime_error& e) {
        domain.capture.log.println("SegmentedStringView test failed: ", e.what());
        return Constants::Event::error;
    }
}

Constants::Event FeatureTest::segmentedStringViewBenchmark(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    auto constexpr nDefault = std::size_t{1'000'000};
    auto const n = args.size() == 2 ? Utility::Convert::Cast::String::to<std::size_t>(args[1]).value_or(nDefault) : nDefault;

    // NOLINTBEGIN
    auto constexpr strRaw = "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua."
        " Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat."
        " Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur."
        " Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.";
    auto constexpr strRawContains = "voluptate velit";
    auto constexpr strRawMissing = "missing string";
    // NOLINTEND

    auto const ssvArgs = Utility::StringHandler::split(strRaw, ' ');
    auto const ssv = Utility::Args::SegmentedStringView(ssvArgs);

    // Second ssv with same string for accurate operator== comparison
    auto const ssvArgs2 = Utility::StringHandler::split(strRaw, ' ');
    auto const ssv2 = Utility::Args::SegmentedStringView(ssvArgs2);

    std::array constexpr queries = {
        std::string_view{strRawContains},
        std::string_view{strRawMissing},
    };

    Utility::Testing::timeBenchmark([&] { return ssv.contains(queries[0]); }, n, "SegmentedStringView contains (true)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return ssv.contains(queries[1]); }, n, "SegmentedStringView contains (false)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return ssv == ssv2; }, n, "SegmentedStringView equality", domain.capture); // NOLINT
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::GlobalSpace
