#ifndef NEBULITE_INTERACTION_LOGIC_FORMATTER_HPP
#define NEBULITE_INTERACTION_LOGIC_FORMATTER_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

//------------------------------------------
namespace Nebulite::Interaction::Logic {
/**
 * @struct Nebulite::Interaction::Logic::Formatter
 * @brief Represents formatting options for the component.
 */
struct Formatter {
    std::optional<std::uint8_t> width = std::nullopt;
    std::optional<std::uint8_t> precision = std::nullopt;

    /**
     * @enum Nebulite::Interaction::Logic::Formatter::CastType
     * @brief Represents the type of cast to apply to an expression component.
     */
    enum class CastType : std::uint8_t {
        none, // No formatting
        toInt, // Cast to integer
        toDouble, // Cast to double
        toScientificLower,
        toScientificUpper,
    } cast = CastType::none; // Default to none

    bool leadingZero = false; // If true, pad with leading zeros

    /**
     * @brief Parses a formatter string into a formatter struct
     * @param fmtStr The formatter string to parse.
     * @return a formatter
     * @throws std::logic_error if the formatter string is invalid.
     * @throws std::bad_alloc on allocation failure.
     */
    static Formatter readFormatter(std::string_view fmtStr);

    /**
     * @brief Truncates a finite double to a signed 64-bit integer.
     * @param value The value to convert.
     * @return The truncated integer.
     * @throws std::out_of_range if the truncated value is not representable.
     * @throws std::bad_alloc if construction of the exception fails.
     */
    static std::int64_t toInteger(double value);

    /**
     * @brief Formats a numeric value according to this formatter.
     * @param value The value to format.
     * @return The formatted value.
     * @throws std::out_of_range if an integer result is not representable.
     * @throws std::format_error on a formatting error.
     * @throws std::bad_alloc or std::length_error on allocation or string growth failure.
     */
    [[nodiscard]] std::string format(double value) const ;
};
} // namespace Nebulite::Interaction::Logic
#endif // NEBULITE_INTERACTION_LOGIC_FORMATTER_HPP
