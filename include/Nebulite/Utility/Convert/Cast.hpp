#ifndef NEBULITE_UTILITY_CONVERT_CAST_HPP
#define NEBULITE_UTILITY_CONVERT_CAST_HPP

//------------------------------------------
// Includes

// Standard library
#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <system_error> // NOLINT
#include <type_traits>
#include <utility>

// Nebulite
#include "Nebulite/Math/Equality.hpp"

//------------------------------------------
namespace Nebulite::Utility::Convert {
enum class BooleanString : bool {
    allow,
    reject,
};

// Converter helper functions for convertVariant
class Cast {
public:
    class String {
    public:
        /**
         * @brief Converts a string to the requested type.
         * @tparam BooleanPolicy Whether to accept exact "true" and "false" inputs. Defaults to allow.
         * @todo Support scientific notation for numeric targets with range checks and integrality checks where applicable.
         */
        template<typename NewType, BooleanString BooleanPolicy = BooleanString::allow>
        static std::optional<NewType> constexpr to(std::string_view const value) {
            if constexpr (BooleanPolicy == BooleanString::reject) {
                if (value == "true" || value == "false") return std::nullopt;
            }
            if constexpr (std::is_same_v<NewType, bool>){
                if (value == "true") return true;
                if (value == "false") return false;
                if (auto const numeric = to<float, BooleanPolicy>(value); numeric.has_value()) {
                    // Any numeric non-zero value is true
                    return !Math::isZero(numeric.value());
                }
                return std::nullopt;
            }
            else if constexpr (std::is_same_v<NewType, std::string>) {
                return std::string(value);
            }
            else if constexpr (std::is_arithmetic_v<NewType>) {
                if (value.empty()) {
                    return std::nullopt;
                }
                if (value == "true") return static_cast<NewType>(1);
                if (value == "false") return static_cast<NewType>(0);
                NewType result{};
                auto const [ptr, ec] = std::from_chars(
                    value.data(),
                    value.data() + value.size(),
                    result
                );

                if (ec == std::errc{} && ptr == value.data() + value.size()) {
                    return result;
                }

                return std::nullopt;
            }
            else {
                std::unreachable();
            }
        }
    };

    class Bool {
    public:
        static std::optional<std::string> toString(bool value);

        template<typename NewType>
        static std::optional<NewType> to(bool const value) {
            if constexpr (std::is_same_v<NewType, std::string>) {
                return toString(value);
            }
            else {
                std::unreachable();
            }
        }
    };

    class Double {
    public:
        static std::optional<bool> toBool(double value);

        template<typename NewType>
        static std::optional<NewType> to(double const value) {
            if constexpr (std::is_same_v<NewType, bool>) {
                return toBool(value);
            }
            else {
                std::unreachable();
            }
        }
    };
};
} // namespace Nebulite::Utility::Convert
#endif // NEBULITE_UTILITY_CONVERT_CAST_HPP
