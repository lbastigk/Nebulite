#ifndef NEBULITE_DATA_OPTIONALFIXEDSTRING_HPP
#define NEBULITE_DATA_OPTIONALFIXEDSTRING_HPP

//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

//------------------------------------------
namespace Nebulite::Data {
/**
 * @brief A template-parameter-friendly fixed string with absent and external-value states.
 * @details A fixed string (including an empty string), no value, and an external
 *          value are distinct states. Both non-fixed states return false from
 *          hasValue(); requiresExternalValue() distinguishes the external state.
 *          The external state is a marker: this type does not store or resolve
 *          the value supplied by the caller.
 * @tparam N Size of the string including its terminating null character, or 0
 *           for an absent or externally supplied value.
 * @tparam RequiresExternalValue Whether the value must be supplied by the caller.
 */
template <std::size_t N, bool RequiresExternalValue = false>
struct OptionalFixedString {
    std::array<char, std::max(std::size_t{1}, N)> value{};

    consteval OptionalFixedString(char const (&str)[std::max(std::size_t{1}, N)]) { // NOLINT
        static_assert(N > 0, "Use the default constructor for empty strings");
        static_assert(!RequiresExternalValue, "Cannot initialize a string literal when an external value is required");
        for (std::size_t i = 0; i < N; ++i) value[i] = str[i];
    }

    consteval OptionalFixedString() {
        static_assert(N == 0, "Default constructor can only be used for empty strings");
    }

    static std::size_t constexpr length() requires(N > 0 && !RequiresExternalValue) {
        return N-1;
    }

    static bool constexpr hasValue() {
        return N > 0 && !RequiresExternalValue;
    }

    [[nodiscard]] static bool constexpr requiresExternalValue() {
        return RequiresExternalValue;
    }

    // Returns the last character of the string, or '\0' if the string is empty
    [[nodiscard]] char constexpr back() const requires(N > 0 && !RequiresExternalValue) {
        if constexpr (N == 1) { // Empty string, return string terminator
            return '\0';
        } else {
            return value[N - 2];
        }
    }

    [[nodiscard]] std::string_view constexpr view() const requires(N > 0 && !RequiresExternalValue) {
        return {value.data(), N - 1};
    }

    [[nodiscard]] bool constexpr startsWith(std::string_view str) const noexcept requires(N > 0 && !RequiresExternalValue) {
        if (str.size() > N - 1) {
            return false;
        }

        for (std::size_t i = 0; i < str.size(); ++i) {
            if (value[i] != str[i]) {
                return false;
            }
        }
        return true;
    }
};

// CTAD from string_view is difficult ...
// So we use char here
template <std::size_t N>
OptionalFixedString(char const(&)[N]) -> OptionalFixedString<N>; // NOLINT

template <std::size_t N>
OptionalFixedString(std::array<char, N>) -> OptionalFixedString<N>;

OptionalFixedString() -> OptionalFixedString<0>;

namespace FixedStringState {
static auto constexpr noFixedStringProvided = OptionalFixedString();
static auto constexpr externalValueRequired = OptionalFixedString<0, true>();
} // namespace FixedStringState

} // namespace Nebulite::Data
#endif // NEBULITE_DATA_OPTIONALFIXEDSTRING_HPP
