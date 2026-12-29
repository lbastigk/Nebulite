#ifndef NEBULITE_UTILITY_COMPILETIMEEVALUATE_HPP
#define NEBULITE_UTILITY_COMPILETIMEEVALUATE_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <string_view>

//------------------------------------------
namespace Nebulite::Utility::CompileTimeEvaluate {

/**
 * @brief Checks if a string ends with a newline character.
 * @param str The string to check.
 * @return true if the string ends with a newline character, false otherwise.
 */
bool consteval endsWithNewline(std::string_view const str) {
    return !str.empty() && str.back() == '\n';
}

/**
 * @brief A helper function that always evaluates to false.
 * @return false
 */
bool consteval alwaysFalse() {
    return false;
}

/**
 * @brief Checks if a number is a power of two.
 * @param n The number to check.
 * @return true if the number is a power of two, false otherwise.
 */
bool consteval isPowerOfTwo(std::size_t const n) {
    return n > 0 && (n & (n - 1)) == 0; // NOLINT
}

} // namespace Nebulite::Utility::CompileTimeEvaluate
#endif // NEBULITE_UTILITY_COMPILETIMEEVALUATE_HPP
