#ifndef NEBULITE_UTILITY_STRINGHANDLER_HPP
#define NEBULITE_UTILITY_STRINGHANDLER_HPP

//------------------------------------------
// Includes

// Standard library
#include <concepts>
#include <cstddef> // NOLINT
#include <cstdint> // NOLINT
#include <span>
#include <string>
#include <string_view>
#include <vector>

//------------------------------------------
namespace Nebulite::Utility::StringHandler {
// [COMPARE/CHECK]

/**
 * @brief Converts an argument to a string view.
 * @details Character arrays and pointers must be null-terminated. The returned view
 *          does not own its characters, which must outlive the view.
 * @tparam T The argument type.
 * @param arg The argument to view.
 * @return A view of the argument's characters.
 * @throws Exceptions from a user-defined conversion to std::string_view.
 */
template<typename T>
std::string_view constexpr sequenceView(T&& arg);

/**
 * @brief Checks if a given string_view str starts with a given sequence of string_views.
 * @tparam Args The string_views to consider as the start sequence. Any number of arguments is supported.
 * @param str The string to compare to
 * @param args The start sequence
 * @return True if the string starts with the given sequence, false otherwise
 */
template <typename... Args> requires (sizeof...(Args) > 0 && (std::convertible_to<Args, std::string_view> && ...))
bool constexpr startsWithSequence(std::string_view str, Args&&... args);

// [GENERATE]

/**
 * @brief Pads a list of words with spaces to create a table-like view.
 * @details The padding is based on the longest word.
 * @param words The list of words to pad
 * @param rowSize The maximum character size per row. Set to zero for no newlines
 */
std::string createPaddedTable(std::vector<std::string> const& words, std::size_t rowSize = 0);

/**
 * @brief Replaces all occurrences of a substring within a string.
 * @param target The original string.
 * @param toReplace The substring to replace.
 * @param replacer The replacement substring.
 * @return The modified string with all occurrences replaced.
 */
std::string replaceAll(std::string_view target, std::string_view toReplace, std::string_view replacer);

/**
 * @brief Combines the given arguments to a string.
 * @details No character is inserted inbetween.
 * @tparam Args The type of arguments
 * @param args The arguments being combined.
 * @return A string of the combined arguments.
 */
template <typename... Args>
std::string combine(Args&&... args);

/**
 * @brief Combines the given arguments to a string.
 * @details No character is inserted inbetween, but a newline is added at the end.
 * @tparam Args The type of arguments
 * @param args The arguments being combined.
 * @return A string of the combined arguments, with a newline at the end.
 */
template <typename... Args>
std::string combineWithNewline(Args&&... args);

// [VALIDATE]

/**
 * @brief Checks if a string contains any characters from a given set.
 * @param str The input string to check.
 * @param chars The set of characters to look for.
 * @return true if any character from chars is found in str, false otherwise.
 */
bool containsAnyOf(std::string_view str, std::string_view chars);

/**
 * @brief Checks if a character is an ASCII letter, independent of locale.
 * @param c The character to check.
 * @return true for A-Z or a-z, false otherwise.
 */
bool isAlpha(unsigned char c);

/**
 * @brief Checks if a character is an ASCII byte.
 * @param c The character to check.
 * @return true if the byte's high bit is unset, false otherwise.
 */
bool isAscii(unsigned char c);

/**
 * @brief Checks if a character is a C0 control character (before ASCII space).
 * @details Does not include DEL or non-ASCII bytes.
 * @param c The character to check.
 * @return true for C0 control characters, false otherwise.
 */
bool isC0Control(unsigned char c);

/**
 * @brief Checks if a character is an ASCII digit, independent of locale.
 * @param c The character to check.
 * @return true for 0-9, false otherwise.
 */
bool isNumber(unsigned char c);

/**
 * @brief Checks if a string represents a valid number.
 * @param str The input string to check.
 * @return true if the string is a valid number, false otherwise.
 */
bool isNumber(std::string_view str);

// [STRIP]

/**
 * @brief Extracts the substring from the start of the input until a special character is found.
 * @param str The string to modify
 * @param specialChar The special character to look for.
 */
void untilSpecialChar(std::string_view& str, char specialChar);

/**
 * @brief Extracts the substring from the input after a special character is found.
 * @param str The string to modify
 * @param specialChar The special character to look for.
 */
void afterSpecialChar(std::string_view& str, char specialChar);

/**
 * @brief Left strips a string of a special character.
 * @param str The string to modify
 * @param specialChar The special character to remove.
 */
void lStrip(std::string_view& str, char specialChar = ' ');

/**
 * @brief Right strips a string of a special character.
 * @param str The string to modify
 * @param specialChar The special character to remove.
 */
void rStrip(std::string_view& str, char specialChar = ' ');

/**
 * @brief Left and right strips a string of a special character.
 * @param str The string to modify
 * @param specialChar The special character to remove.
 */
void strip(std::string_view& str, char specialChar = ' ');

/**
 * @brief Strips any characters from the given set from both ends of a string view.
 * @param str The view to modify without copying its contents.
 * @param chars The set of characters to remove.
 */
void strip(std::string_view& str, std::string_view chars);

// [ARGS]

struct ParseResult {
    std::vector<std::string_view> args;
    bool unclosedQuote = false;
};

/**
 * @brief Parses a command string into individual arguments, taking quotes into account.
 * @details Due to quote handling, ParseResult::args is a vector of strings, not a vector of string_views.
 * @param cmd The command string to parse.
 * @todo Returning a vector of string_views should be possible. Large refactor might be necessary
 */
ParseResult parseQuotedArguments(std::string_view cmd);
bool parseQuotedArguments(std::vector<std::string_view>& existingArgs, std::string_view cmd);

/**
 * @brief Recombines a span of string_views into a single string with spaces.
 *        Ensures that no extra spaces are added if the original arguments contained spaces.
 * @param args The span of argument strings.
 * @return The recombined argument string.
 */
[[deprecated("Use SegmentedStringView::recombine() instead.")]]
std::string recombineArgs(std::span<std::string_view const> args);

// [SPLIT]

/**
 * @brief Splits a string into tokens based on a delimiter.
 * @details The delimiter is kept at the front of the next token
 * @param input The original string.
 * @param delimiter The character to split the string on.
 * @param keepDelimiter Whether to keep the delimiter in the tokens. (Optional, default: false)
 * @return A vector of tokens extracted from the input string.
 */
std::vector<std::string_view> split(std::string_view input, char delimiter, bool keepDelimiter = false);

/**
 * @brief Splits a string at a given delimiter, only if the depth of braces, parentheses and brackets is 0.
 * @param input The original string.
 * @param delimiter The delimiter to split on
 * @return A vector of strings split on the same depth of parentheses.
 */
std::vector<std::string_view> splitOnSameDepth(std::string_view input, char delimiter);

/**
 * @brief Type of delimiter:
 * @details - parentheses: '(' and ')'
 *          - brace: '{' and '}'
 *          - bracket: '[' and ']'
 */
enum class Delimiter : std::uint8_t {
    parentheses = 0,
    brace,
    bracket,
};

/**
 * @brief Converts a Delimiter enum value to its corresponding opening character.
 * @param delimiter The Delimiter enum value to convert.
 * @return The corresponding opening character for the given Delimiter.
 */
char delimiterToOpeningChar(Delimiter delimiter);

/**
 * @brief Converts a Delimiter enum value to its corresponding closing character.
 * @param delimiter The Delimiter enum value to convert.
 * @return The corresponding closing character for the given Delimiter.
 */
char delimiterToClosingChar(Delimiter delimiter);

/**
 * @brief Splits a string at a given delimiter, not respecting the depth of any other characters.
 * @param input The input string to split
 * @param delimiter The delimiter to split on
 * @return A vector of strings split on the same depth of the given delimiter
 */
std::vector<std::string_view> splitOnSameDepthOf(std::string_view input, Delimiter delimiter);
} // namespace Nebulite::Utility::StringHandler
#include "Nebulite/Utility/StringHandler.tpp" // NOLINT(misc-include-cleaner)
#endif // NEBULITE_UTILITY_STRINGHANDLER_HPP
