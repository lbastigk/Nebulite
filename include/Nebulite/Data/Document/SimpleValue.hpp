#ifndef NEBULITE_DATA_DOCUMENT_SIMPLEVALUE_HPP
#define NEBULITE_DATA_DOCUMENT_SIMPLEVALUE_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstdint> // NOLINT
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

// Nebulite
#include "Nebulite/Utility/Convert/Cast.hpp"

//------------------------------------------
namespace Nebulite::Data {

/**
 * @brief Owning variant of the supported non-null JSON scalar types.
 */
using SimpleValue = std::variant<
    std::int32_t,
    std::int64_t,
    std::uint32_t,
    std::uint64_t,
    double,
    std::string,
    bool
>;

/**
 * @struct Nebulite::Data::IsVariantAlternative
 * @brief Checks whether a type is an alternative of a variant, ignoring cv-ref qualifiers.
 */
template<typename T, typename Variant>
struct IsVariantAlternative;

template<typename T, typename... Alternatives>
struct IsVariantAlternative<T, std::variant<Alternatives...>>
    : std::bool_constant<
        (std::is_same_v<std::remove_cvref_t<T>, Alternatives> || ...)
    > {};

/**
 * @brief Checks whether a type is supported by SimpleValue.
 */
template<typename T>
bool consteval isSimpleValue() {
    return IsVariantAlternative<T, SimpleValue>::value;
}

/**
 * @brief Converts a simple value to the requested type.
 * @tparam NewType The type to convert to.
 * @param simpleValue The value to convert.
 * @return The converted value, or std::nullopt if conversion fails.
 * @throws std::bad_variant_access if the variant is valueless.
 * @throws std::bad_alloc if a conversion allocating a string fails.
 * @throws std::length_error if a resulting string exceeds its maximum size.
 * @throws Any exception propagated by a user-defined conversion.
 */
template <typename NewType>
std::optional<NewType> convertSimpleValue(SimpleValue const& simpleValue) {
    return std::visit([&]<typename T>(T const& visitValue){
        // Removing all qualifiers (const, volatile, references, etc.)
        using ValueT = std::decay_t<decltype(visitValue)>;

        //------------------------------------------
        // To float is seen as special case, as we do not store floats.
        // If NewType is float, get double first and convert to float
        if constexpr(std::is_same_v<NewType, float>) {
            if (auto const val = convertSimpleValue<double>(visitValue); val.has_value()) {
                return std::optional<NewType>(static_cast<float>(val.value()));
            }
            return std::optional<NewType>(std::nullopt);
        }

        //------------------------------------------
        // Try some special conversions first

        // [BOOL] -> [STRING]
        else if constexpr(std::is_same_v<ValueT, bool> && std::is_same_v<NewType, std::string>) {
            return Utility::Convert::Cast::Bool::to<std::string>(visitValue);
        }

        // [DOUBLE] -> [BOOL]
        // First, as the static_cast from a direct conversion doesn't work well here
        else if constexpr (std::is_same_v<ValueT, double> && std::is_same_v<NewType, bool>){
            return Utility::Convert::Cast::Double::to<bool>(visitValue);
        }

        // [STRING] -> [ANY]
        else if constexpr (std::is_same_v<ValueT, std::string>) {
            return Utility::Convert::Cast::String::to<NewType>(visitValue);
        }

        //------------------------------------------
        // Try basic direct conversions

        // [ANY] -> [ANY] via static_cast
        else if constexpr (std::is_convertible_v<ValueT, NewType>){
            return std::optional<NewType>{static_cast<NewType>(visitValue)};
        }

        // [ARITHMETIC] -> [STRING]
        else if constexpr (std::is_arithmetic_v<ValueT> && std::is_same_v<NewType, std::string>){
            return std::optional<NewType>{std::to_string(visitValue)};
        }

        //------------------------------------------
        // [ERROR] Unsupported conversion
        else {
            std::unreachable();
        }
    },
    simpleValue);
}

} // namespace Nebulite::Data
#endif // NEBULITE_DATA_DOCUMENT_SIMPLEVALUE_HPP
