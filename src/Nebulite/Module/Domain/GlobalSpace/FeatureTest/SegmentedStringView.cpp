//------------------------------------------
// Includes

// Standard library
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/SegmentedStringView.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/StringHandler.hpp"
#include "Nebulite/Utility/Testing.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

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
    // Some more tests with various whitespace-word-combinations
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

Constants::Event SegmentedStringView::segmentedStringViewCompare() const {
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

Constants::Event SegmentedStringView::segmentedStringViewContains() const {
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

Constants::Event SegmentedStringView::segmentedStringViewNamedArguments() const {
    try {
        // The returned views point into these arrays
        std::array<std::string_view, 9> constexpr tokens{"cmd", "--first", "a", "--list", "-1", "2", "--first", "b", "--last"};
        auto const ssv = Utility::Args::SegmentedStringView(tokens.data(), tokens.size());

        Utility::Testing::assume(ssv.getNamedArgument<"--first">() == "a", "Expected the first given value of a repeated name");
        Utility::Testing::assume(ssv.getNamedArgument<"--list">() == "-1", "Expected a value with a single dash to be returned");
        Utility::Testing::assume(ssv.getNamedArgument<"--last">().empty(), "Expected no value for a name at the end");
        Utility::Testing::assume(ssv.getNamedArgument<"--missing">().empty(), "Expected no value for a missing name");

        auto const list = ssv.getNamedSpannedArgument<"--list">();
        Utility::Testing::assume(list.size() == 2 && list[0] == "-1" && list[1] == "2", "Expected the values up to the next name");
        Utility::Testing::assume(ssv.getNamedSpannedArgument<"--last">().empty(), "Expected no values for a name at the end");
        Utility::Testing::assume(ssv.getNamedSpannedArgument<"--missing">().empty(), "Expected no values for a missing name");

        std::array<std::string_view, 3> constexpr adjacentTokens{"--first", "--second", "value"};
        auto const adjacent = Utility::Args::SegmentedStringView(adjacentTokens.data(), adjacentTokens.size());
        Utility::Testing::assume(adjacent.getNamedArgument<"--first">().empty(), "Expected a following name to not be returned as value");
        Utility::Testing::assume(adjacent.getNamedArgument<"--second">() == "value", "Expected the value of the following name");
        Utility::Testing::assume(adjacent.getNamedSpannedArgument<"--first">().empty(), "Expected no values between adjacent names");

        domain.capture.log.println("SegmentedStringView test passed.");
        return Constants::Event::success;
    } catch (std::runtime_error& e) {
        domain.capture.log.println("SegmentedStringView test failed: ", e.what());
        return Constants::Event::error;
    }
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
