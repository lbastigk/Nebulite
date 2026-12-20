// IWYU pragma: private, include "Nebulite/Utility/StringHandler.hpp"
#ifndef NEBULITE_UTILITY_STRINGHANDLER_TPP
#define NEBULITE_UTILITY_STRINGHANDLER_TPP

//------------------------------------------
// Includes

// Standard library
#include <concepts>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

//------------------------------------------
// Conditional includes

#ifndef NEBULITE_UTILITY_STRINGHANDLER_HPP
    #include "Nebulite/Utility/StringHandler.hpp"
#endif // NEBULITE_UTILITY_STRINGHANDLER_HPP

//------------------------------------------
// Helper functions

/**
 * @brief Prepares and argument for correct string combination.
 * @details If you notice that certain types aren't turned into the correct string representation,
 *          or the compilation fails, you can modify the behavior here.
 * @tparam T The Type of the argument to prepare
 * @param t The argument to prepare
 * @return The prepared argument for correct string representation.
 */
template<typename T>
static auto prepareArg(T&& t) { // NOLINT
    using U = std::remove_reference_t<T>;

    if constexpr (std::is_array_v<U>) {
        return std::string_view(t); // NOLINT
    } else {
        return std::forward<T>(t);
    }
}

//------------------------------------------
namespace Nebulite::Utility::StringHandler {

template<typename T>
std::string_view constexpr sequenceView(T&& arg) {
    if constexpr (std::is_array_v<std::remove_reference_t<T>>) {
        return std::string_view{static_cast<char const*>(std::forward<T>(arg))};
    } else {
        return std::string_view{std::forward<T>(arg)};
    }
}

template <typename... Args> requires (sizeof...(Args) > 0 && (std::convertible_to<Args, std::string_view> && ...))
bool constexpr startsWithSequence(std::string_view str, Args&&... args) {
    // Calling on each arg and progressively stripping its content from str.
    return (... && [&](std::string_view const seq) {
        if (!str.starts_with(seq)) {
            return false;
        }
        str.remove_prefix(seq.size());
        return true;
    }(sequenceView(std::forward<Args>(args))));
}

template <typename... Args>
std::string combine(Args&&... args) {
    std::ostringstream workingBuffer{};
    if constexpr (sizeof...(args) != 0) {
        (workingBuffer << ... << prepareArg(std::forward<Args>(args)));
    }
    return workingBuffer.str();
}

template <typename... Args>
std::string combineWithNewline(Args&&... args) {
    std::ostringstream workingBuffer{};
    if constexpr (sizeof...(args) != 0) {
        (workingBuffer << ... << prepareArg(std::forward<Args>(args)));
    }
    workingBuffer << '\n';
    return workingBuffer.str();
}

} // namespace Nebulite::Utility::StringHandler
#endif // NEBULITE_UTILITY_STRINGHANDLER_TPP
