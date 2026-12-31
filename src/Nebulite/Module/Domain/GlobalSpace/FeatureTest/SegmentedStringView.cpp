//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/SegmentedStringView.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Args/StringIterators.hpp"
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

void checkCharacterAdvancement(Utility::Args::SegmentedStringView const& view) {
    auto const text = view.recombine();
    for (char const c : std::array{' ', 'a', 'b', '\0'}) {
        Utility::Testing::assume(view.beginsWith(c) == text.starts_with(c), "Character prefix did not match recombined text");
        Utility::Testing::assume(view.endsWith(c) == text.ends_with(c), "Character suffix did not match recombined text");
    }
    auto const length = text.size();
    auto start = Utility::Args::SpanIterator{view.begin(), view.end()};
    for (std::size_t offset = 0; offset <= length; ++offset) {
        auto reference = start;
        for (std::size_t count = 0; count <= length - offset; ++count) {
            auto advanced = start;
            advanced.advanceBy(count);
            Utility::Testing::assume(
                advanced.endReached() == reference.endReached(),
                "Character advancement reached the wrong boundary at ", offset, " + ", count
            );
            if (!reference.endReached()) {
                Utility::Testing::assume(advanced.get() == reference.get(), "Character advancement skipped the wrong character at ", offset, " + ", count);
                ++reference;
            }
        }

        auto const suffix = std::string_view(text).substr(offset);
        std::array const suffixTokens{suffix};
        auto const suffixView = Utility::Args::SegmentedStringView(suffixTokens.data(), suffixTokens.size());
        Utility::Testing::assume(view.endsWith(suffix), "String suffix did not match at ", offset);
        Utility::Testing::assume(view.endsWith(suffixView), "View suffix did not match at ", offset);
        Utility::Testing::assume(view.substring(offset, 3) == suffix.substr(0, 3), "Substring did not match at ", offset);
        if (!start.endReached()) {
            ++start;
        }
    }
}
} // namespace

Constants::Event SegmentedStringView::segmentedStringViewCompare() const {
    try{
        std::array<std::string_view, 6> constexpr boundaryTokens{"", "abc", "", "", "def ghi", ""};
        checkCharacterAdvancement(Utility::Args::SegmentedStringView(boundaryTokens.data(), boundaryTokens.size()));
        std::array<std::string_view, 1> constexpr emptyToken{""};
        checkCharacterAdvancement(Utility::Args::SegmentedStringView(emptyToken.data(), emptyToken.size()));
        std::array<std::string_view, 2> constexpr leadingEmpty{"", "abc"};
        checkCharacterAdvancement(Utility::Args::SegmentedStringView(leadingEmpty.data(), leadingEmpty.size()));
        std::array<std::string_view, 2> constexpr trailingEmpty{"abc", ""};
        checkCharacterAdvancement(Utility::Args::SegmentedStringView(trailingEmpty.data(), trailingEmpty.size()));
        std::array<std::string_view, 2> constexpr emptyTokens{"", ""};
        checkCharacterAdvancement(Utility::Args::SegmentedStringView(emptyTokens.data(), emptyTokens.size()));
        checkCharacterAdvancement(Utility::Args::SegmentedStringView{});
        std::array<std::string_view, 10> constexpr namedTokens{
            "--selected", "", "abc",
            "--other", "ignored",
            "--selected", "", "", "def ghi", "",
        };
        auto const named = Utility::Args::SegmentedStringView(namedTokens.data(), namedTokens.size()).getNamedArgument<"--selected">();
        checkCharacterAdvancement(named);
        checkCharacterAdvancement(named.subspan(0, 1));
        checkCharacterAdvancement(named.subspan(0, 2));
        checkCharacterAdvancement(named.subspan(named.size() - 2, 2));
        checkCharacterAdvancement(named.subspan(1, 3));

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
        using View = Utility::Args::SegmentedStringView;
        auto const verify = [](View const& haystack, View const& needle) {
            auto const haystackText = haystack.recombine();
            auto const needleText = needle.recombine();
            auto const expected = haystackText.contains(needleText);
            Utility::Testing::assume(haystack.contains(needle) == expected, "View contains differs from recombined strings");
            Utility::Testing::assume(haystack.contains(std::string_view(needleText)) == expected, "String-view contains differs from recombined strings");
        };
        std::array<std::string_view, 1> constexpr emptyToken{""};
        std::array constexpr singleToken{std::string_view{"ab\0 cd", 6}};
        std::array constexpr embeddedNull{std::string_view{"b\0 c", 4}};
        std::array<std::string_view, 1> constexpr missingToken{"missing"};
        std::array<std::string_view, 3> constexpr multipleTokens{"ab", "", "cd"};
        std::array<std::string_view, 3> constexpr spanningNeedle{"b", "", "c"};
        std::array<std::string_view, 5> constexpr selectedTokens{"--selected", "ab cd", "--ignored", "ignored", "--selected"};
        std::array<std::string_view, 2> constexpr selectedNeedleTokens{"--selected", "b c"};
        auto const selected = View(selectedTokens.data(), selectedTokens.size()).getNamedArgument<"--selected">();
        auto const selectedNeedle = View(selectedNeedleTokens.data(), selectedNeedleTokens.size()).getNamedArgument<"--selected">();
        verify(View{}, View{});
        verify(View(emptyToken.data(), emptyToken.size()), View{});
        verify(View(emptyToken.data(), emptyToken.size()), View(emptyToken.data(), emptyToken.size()));
        verify(View(emptyToken.data(), emptyToken.size()), View(singleToken.data(), singleToken.size()));
        verify(View(singleToken.data(), singleToken.size()), View{});
        verify(View(singleToken.data(), singleToken.size()), View(emptyToken.data(), emptyToken.size()));
        verify(View(singleToken.data(), singleToken.size()), View(embeddedNull.data(), embeddedNull.size()));
        verify(View(singleToken.data(), singleToken.size()), View(missingToken.data(), missingToken.size()));
        verify(View(multipleTokens.data(), multipleTokens.size()), View(spanningNeedle.data(), spanningNeedle.size()));
        verify(selected, selectedNeedle);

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

namespace {
using View = Utility::Args::SegmentedStringView;
using NamedArgument = View::NamedArgument;

bool checkNamedSelections(View const& args, View const& first, View const& list, auto const& check) {
    return check(std::ranges::equal(first, std::array<std::string_view, 2>{"a", "b"}), "Repeated names must preserve value order")
        && check(first.size() == 2 && first.recombine() == "a b" && !first.single(), "Multiple values must not be silently reduced to one")
        && check(list.size() == 2 && list.recombine() == "-1 2", "Single-dash values must not start a group")
        && check(args.getNamedArgument<"--last">().empty(), "A trailing name has no values")
        && check(args.getNamedArgument<"--missing">().empty(), "A missing name has no values")
        && check(!args.getNamedArgument<"--missing">().single(), "A missing name has no single value");
}

bool checkNamedTokenOperations(View const& first, auto const& check) {
    std::array<std::string_view, 2> constexpr expected{"a", "b"};
    auto const expectedView = View(expected.data(), expected.size());
    std::string characters;
    first.forEachCharacter([&](char const c) { characters += c; });
    return check(first == expectedView && first == "a b", "Selected views must compare like raw token views")
        && check(first[1] == "b" && first.at(0) == "a" && first.front() == "a" && first.back() == "b", "Indexing must address selected tokens")
        && check(first.characterCount() == 3 && characters == "a b", "Character operations must omit unselected tokens");
}

bool checkNamedStringOperations(View const& first, View const& list, auto const& check) {
    std::array<std::string_view, 2> constexpr expected{"a", "b"};
    auto const expectedView = View(expected.data(), expected.size());
    return check(first.beginsWith("a ") && first.endsWith(" b") && first.contains("a b"), "String matching must use selected characters")
        && check(first.beginsWith(expectedView) && first.endsWith(expectedView) && first.contains(expectedView), "View matching must use selected characters")
        && check(first.checkEachCharacter([](char const c) { return c == 'b'; }), "Character predicates must visit selected values")
        && check(first.substring(1, 10) == " b", "Substring must stop at the selected character count")
        && check(list.tryGetAs<int>(1) == 2 && !list.tryGetAs<int>(2), "Conversions must address selected tokens");
}

bool checkNamedSlices(View const& first, auto const& check) {
    auto const slicedSingle = first.subspan(0, 2).subspan(1, 1).single();
    return check(slicedSingle && slicedSingle.value() == "b", "Nested slices must count logical values")
        && check(first.subspan(0, 1).recombine() == "a" && first.subspan(2).empty(), "Slice boundaries must not include extra groups")
        && check(first.recombineSubspan(1, 10) == "b", "Partial recombination must use logical indices")
        && check(first.getNamedArgument().recombine() == "a b" && first.getNamedArgument<"--first">().empty(), "Selected values have no remaining name markers");
}

bool checkNamedCopying(View const& first, auto const& check) {
    std::vector<std::string_view> copiedViews;
    first.copy(copiedViews);
    first.copySubspan(copiedViews, 1, 1);
    std::vector<std::string> copiedStrings;
    first.subspan(1).copy(copiedStrings);
    return check(std::ranges::equal(copiedViews, std::array<std::string_view, 3>{"a", "b", "b"}), "View copying must omit skipped groups")
        && check(copiedStrings == std::vector<std::string>{"b"}, "Owning copying must use selected tokens");
}

bool checkAnonymousGroups(auto const& check) {
    std::array<std::string_view, 10> constexpr example{
        "myFoo", "implicitlyNoName", "--myName", "hasName", "hasNameAsWell",
        "--", "explicitlyNoName", "alsoNoName", "--myName", "hasNameAgain",
    };
    auto const exampleArgs = View(example.data(), example.size()).subspan(1);
    auto const anonymous = exampleArgs.getNamedArgument();
    return check(exampleArgs.getNamedArgument<"--myName">().recombine() == "hasName hasNameAsWell hasNameAgain", "All repeated named groups must be collected")
        && check(anonymous.size() == 3 && anonymous.recombine() == "implicitlyNoName explicitlyNoName alsoNoName", "Anonymous groups must exclude the command and named values")
        && check(exampleArgs.getNamedArgument<"--">().recombine() == anonymous.recombine(), "Bare '--' must select anonymous values");
}

bool checkAdjacentGroups(auto const& check) {
    std::array<std::string_view, 10> constexpr adjacent{
        "--first", "--", "anonymous", "--second", "--first", "value", "--", "--", "tail", "--",
    };
    auto const adjacentArgs = View(adjacent.data(), adjacent.size());
    auto const single = adjacentArgs.getNamedArgument<"--first">().single();
    return check(single && single.value() == "value", "Later values must be found after an empty occurrence")
        && check(adjacentArgs.getNamedArgument<"--second">().empty(), "Adjacent names must not be returned as values")
        && check(adjacentArgs.getNamedArgument().recombine() == "anonymous tail", "Consecutive anonymous markers must not create values")
        && check(View().getNamedArgument().empty(), "Empty input has no anonymous values");
}

bool checkEmptyNamedValues(auto const& check) {
    std::array<std::string_view, 6> constexpr emptyTokens{"--value", "", "--", "ignored", "--value", "text with spaces"};
    auto const emptyArgs = View(emptyTokens.data(), emptyTokens.size());
    auto const emptySingle = emptyArgs.subspan(0, 2).getNamedArgument<"--value">().single();
    if (!check(emptySingle && emptySingle.value().empty(), "One empty token is distinct from no value")
        || !check(!emptyArgs.subspan(0, 2).getNamedArgument<"--value">().empty(), "An empty string token still belongs to the view")
        || !check(emptyArgs.getNamedArgument<"--value">().recombine() == " text with spaces", "Recombination must preserve empty values and token content")) {
        return false;
    }
    auto const emptyValues = emptyArgs.getNamedArgument<"--value">();
    std::string emptyCharacters;
    emptyValues.forEachCharacter([&](char const c) { emptyCharacters += c; });
    return check(emptyCharacters == emptyValues.recombine() && emptyValues == " text with spaces", "Empty and quoted values must have consistent character iteration")
        && check(emptyValues.subspan(0, 1).characterCount() == 0 && emptyValues.subspan(0, 1) == "", "A single empty token has no characters"); // NOLINT(readability-container-size-empty): An empty token is not an empty view.
}

bool checkNamedIterators(View const& first, auto const& check) {
    auto iterator = first.begin();
    auto copy = iterator;
    ++iterator;
    if (!check(*copy == "a" && *iterator == "b", "Iterator copies must advance independently")) {
        return false;
    }
    auto const previous = copy++;
    return check(*previous == "a" && copy == iterator, "Post-increment must preserve the previous iterator")
        && check(first.recombine() == "a b", "Traversing a view must not consume it");
}

bool checkBorrowedValues(auto const& check) {
    std::string text = "value";
    std::array<std::string_view, 2> const borrowedTokens{"--value", text};
    auto const borrowed = View(borrowedTokens.data(), borrowedTokens.size()).getNamedArgument<"--value">();
    text[0] = 'V';
    auto const borrowedSingle = borrowed.single();
    return check(borrowedSingle && borrowedSingle.value() == "Value", "Argument views must reference the original strings");
}

bool checkValidNamedArguments(std::span<NamedArgument const> const specifications, auto const& check) {
    return check(specifications, {"--first", "a", "--second", "b"})
        && check(specifications, {"--optional", "text with spaces", "--second", "-1", "--first", "a"})
        && check(specifications, {}, "missing required argument '--first'.")
        && check(specifications, {"--first", "a"}, "missing required argument '--second'.");
}

bool checkInvalidNamedArguments(std::span<NamedArgument const> const specifications, auto const& check) {
    return check(specifications, {"--unknown", "a"}, "unknown argument '--unknown'.")
        && check(specifications, {"positional"}, "unknown argument 'positional'.")
        && check(specifications, {"--first", "a", "--second", "b", "extra"}, "unknown argument 'extra'.")
        && check(specifications, {"--first", "a", "--first", "b"}, "duplicate argument '--first'.")
        && check(specifications, {"--optional", "a", "--optional", "b"}, "duplicate argument '--optional'.");
}

bool checkMissingNamedValues(std::span<NamedArgument const> const specifications, auto const& check) {
    return check(specifications, {"--first"}, "argument '--first' requires a value.")
        && check(specifications, {"--first", "--second", "b"}, "argument '--first' requires a value.")
        && check(specifications, {"--first", ""}, "argument '--first' requires a non-empty value.")
        && check(specifications, {"--first", "a", "--second", "b", "--optional"}, "argument '--optional' requires a value.")
        && check(specifications, {"--first", "a", "--second", "b", "--optional", ""}, "argument '--optional' requires a non-empty value.");
}

bool checkAllowedEmptyValues(auto const& check) {
    std::array constexpr emptyValueSpecifications{NamedArgument{.name = "--value", .allowEmpty = true}};
    std::array constexpr optionalSpecifications{NamedArgument{.name = "--value", .requirement = NamedArgument::Requirement::optional, .allowEmpty = true}};
    return check(emptyValueSpecifications, {"--value", ""})
        && check(emptyValueSpecifications, {}, "missing required argument '--value'.")
        && check(emptyValueSpecifications, {"--value"}, "argument '--value' requires a value.")
        && check(optionalSpecifications, {})
        && check(optionalSpecifications, {"--value", ""})
        && check({}, {})
        && check({}, {"--value", "a"}, "unknown argument '--value'.");
}

bool checkInvalidSpecifications(auto const& check) {
    std::array constexpr invalidSpecifications{NamedArgument{.name = "value"}};
    std::array constexpr duplicateSpecifications{NamedArgument{.name = "--value"}, NamedArgument{.name = "--value"}};
    return check(invalidSpecifications, {}, "invalid argument specification 'value'.")
        && check(duplicateSpecifications, {}, "duplicate argument specification '--value'.");
}
} // namespace

Constants::Event SegmentedStringView::segmentedStringViewNamedArguments() const {
    static_assert(std::ranges::forward_range<View>);
    static_assert(std::ranges::borrowed_range<View>);
    static_assert(!std::ranges::sized_range<View>);
    auto const check = [&](bool const condition, std::string_view const message) {
        if (!condition) {
            domain.capture.error.println("SegmentedStringView named arguments failed: ", message);
        }
        return condition;
    };
    std::array<std::string_view, 9> constexpr tokens{"cmd", "--first", "a", "--list", "-1", "2", "--first", "b", "--last"};
    auto const args = View(tokens.data(), tokens.size()).subspan(1);
    auto const first = args.getNamedArgument<"--first">();
    auto const list = args.getNamedArgument<"--list">();
    if (!checkNamedSelections(args, first, list, check)
        || !checkNamedTokenOperations(first, check)
        || !checkNamedStringOperations(first, list, check)
        || !checkNamedSlices(first, check)
        || !checkNamedCopying(first, check)
        || !checkAnonymousGroups(check)
        || !checkAdjacentGroups(check)
        || !checkEmptyNamedValues(check)
        || !checkNamedIterators(first, check)
        || !checkBorrowedValues(check)) {
        return Constants::Event::error;
    }

    domain.capture.log.println("SegmentedStringView test passed.");
    return Constants::Event::success;
}

Constants::Event SegmentedStringView::segmentedStringViewArgumentValidation() const {
    std::array constexpr specifications{
        NamedArgument{.name = "--first"},
        NamedArgument{.name = "--second"},
        NamedArgument{.name = "--optional", .requirement = NamedArgument::Requirement::optional},
    };
    auto const check = [&](std::span<NamedArgument const> const rules,
                           std::initializer_list<std::string_view> const tokens,
                           std::optional<std::string_view> const expectedError = std::nullopt) {
        auto const validation = View(tokens.begin(), tokens.size()).validateNamedArguments(rules);
        if ((validation && !expectedError) || (!validation && expectedError && validation.error() == expectedError.value())) {
            return true;
        }
        domain.capture.error.println(
            "Named argument validation failed: expected '", expectedError.value_or("no error"),
            "', got '", validation ? "no error" : std::string_view(validation.error()), "'.");
        return false;
    };

    if (!checkValidNamedArguments(specifications, check)
        || !checkInvalidNamedArguments(specifications, check)
        || !checkMissingNamedValues(specifications, check)
        || !checkAllowedEmptyValues(check)
        || !checkInvalidSpecifications(check)) {
        return Constants::Event::error;
    }

    domain.capture.log.println("SegmentedStringView test passed.");
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
