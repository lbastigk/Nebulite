//------------------------------------------
// Includes

// Standard library
#include <cmath>
#include <cstdint>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Interaction/Logic/Formatter.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"

//------------------------------------------
namespace Nebulite::Interaction::Logic {

Formatter Formatter::readFormatter(std::string_view fmtStr) {
    Formatter fmt;

    if (fmtStr.empty()) {
        return fmt;
    }

    // Format cast
    if (fmtStr.ends_with('i')) {
        fmt.cast = CastType::toInt;
        fmtStr.remove_suffix(1);
    }
    else if (fmtStr.ends_with('f')) {
        fmt.cast = CastType::toDouble;
        fmtStr.remove_suffix(1);
    }
    else if (fmtStr.ends_with('e')) {
        fmt.cast = CastType::toScientificLower;
        fmtStr.remove_suffix(1);
    }
    else if (fmtStr.ends_with('E')) {
        fmt.cast = CastType::toScientificUpper;
        fmtStr.remove_suffix(1);
    }
    else {
        throw std::logic_error("Invalid formatter");
    }

    fmt.leadingZero = fmtStr.starts_with('0');
    if (!fmtStr.empty()) {
        auto const dotPos = fmtStr.find('.');
        if (dotPos != 0) {
            auto const widthStr = fmtStr.substr(0, dotPos);
            fmt.width = Utility::Convert::Cast::String::to<std::uint8_t, Utility::Convert::BooleanString::reject>(widthStr);
            if (!fmt.width) {
                throw std::logic_error("Invalid formatter width");
            }
        }
        if (dotPos != std::string::npos) {
            if (fmt.cast == CastType::toInt) {
                throw std::logic_error("Integer formatters do not support precision");
            }
            auto const precisionStr = fmtStr.substr(dotPos + 1);
            fmt.precision = Utility::Convert::Cast::String::to<std::uint8_t, Utility::Convert::BooleanString::reject>(precisionStr);
            if (!fmt.precision) {
                throw std::logic_error("Invalid formatter precision");
            }
        }
    }
    return fmt;
}

std::int64_t Formatter::toInteger(double const value) {
    auto const truncated = std::trunc(value);
    // The upper bound is exclusive: int64_t's maximum rounds up to 2^63 as a double.
    if (auto constexpr lowerBound = static_cast<double>(std::numeric_limits<std::int64_t>::min()); !std::isfinite(truncated) || truncated < lowerBound || truncated >= -lowerBound) {
        throw std::out_of_range("Value is out of range for signed 64-bit integer conversion");
    }
    return static_cast<std::int64_t>(truncated);
}

std::string Formatter::format(double const value) const {
    auto const formatWidth = static_cast<int>(width.value_or(0));
    switch (cast) {
    case CastType::none:
        return std::format("{}", value);
    case CastType::toInt: {
        auto const integer = toInteger(value);
        if (formatWidth == 0) return std::format("{}", integer);
        if (leadingZero) return std::format("{:0{}}", integer, formatWidth);
        return std::format("{:{}}", integer, formatWidth);
    }
    case CastType::toDouble: {
        auto const digits = static_cast<int>(precision.value_or(6));
        if (formatWidth == 0) return std::format("{:.{}f}", value, digits);
        if (leadingZero) return std::format("{:0{}.{}f}", value, formatWidth, digits);
        return std::format("{:{}.{}f}", value, formatWidth, digits);
    }
    case CastType::toScientificLower: {
        auto const digits = static_cast<int>(precision.value_or(6));
        if (formatWidth == 0) return std::format("{:.{}e}", value, digits);
        if (leadingZero) return std::format("{:0{}.{}e}", value, formatWidth, digits);
        return std::format("{:{}.{}e}", value, formatWidth, digits);
    }
    case CastType::toScientificUpper: {
        auto const digits = static_cast<int>(precision.value_or(6));
        if (formatWidth == 0) return std::format("{:.{}E}", value, digits);
        if (leadingZero) return std::format("{:0{}.{}E}", value, formatWidth, digits);
        return std::format("{:{}.{}E}", value, formatWidth, digits);
    }
    default:
        std::unreachable();
    }
}

} // namespace Nebulite::Interaction::Logic
