#ifndef NEBULITE_MATH_EQUALITY_HPP
#define NEBULITE_MATH_EQUALITY_HPP

//------------------------------------------
// Includes

// Standard library
#include <cmath>
#include <concepts>
#include <limits>

// Nebulite
#include "Nebulite/Utility/CompileTimeEvaluate.hpp"

//------------------------------------------
namespace Nebulite::Math {

/**
 * @brief Compares to types for equality, using an appropriate method based on the type.
 * @details For floating-point types, an epsilon comparison is used to account for precision issues.
 * @tparam T The type to compare
 * @param a First value
 * @param b Second value
 * @return True if the values are considered equal, false otherwise.
 */
template <typename T>
bool constexpr isEqual(T const& a, T const& b) {
    // For any floating point, use an epsilon comparison to account for precision issues
    if constexpr (std::is_floating_point_v<T>) {
        if (std::isnan(a) || std::isnan(b)) {
            return false;
        }
        return std::abs(a - b) <= std::numeric_limits<T>::epsilon();
    }
    // For any T with an equality operator, use it
    else if constexpr (requires(T x, T y) { { x == y } -> std::convertible_to<bool>; }) {
        return a == b;
    }
    else {
        // TODO: use concepts instead
        static_assert(Utility::CompileTimeEvaluate::alwaysFalse(), "isEqual does not support this type. It must either be a floating-point type or support operator==.");
    }
}

/**
 * @brief Compares to double values for equality, treating NaN values as equal.
 * @param a First value
 * @param b Second value
 * @return True if the values are considered equal (including if both are NaN), false otherwise.
 */
template <typename T>
bool constexpr isEqualAllowNan(T const& a, T const& b) {
    if (std::isnan(a) && std::isnan(b)) {
        return true; // Treat NaN values as equal
    }
    if (std::isnan(a) || std::isnan(b)) {
        return false; // If only one is NaN, they are not equal
    }
    return std::abs(a - b) <= std::numeric_limits<T>::epsilon();
}

/**
 * @brief Floating-Point safe check if a double value is zero
 * @param value The value to check
 * @return True if the value is considered zero, false if it is considered nonzero (within an epsilon threshold).
 */
template <typename T>
bool constexpr isZero(T const& value) {
    return std::abs(value) <= std::numeric_limits<T>::epsilon();
}

} // namespace Nebulite::Math
#endif // NEBULITE_MATH_EQUALITY_HPP
