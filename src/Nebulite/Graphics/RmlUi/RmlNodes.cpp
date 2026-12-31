// Standard library
#include <algorithm>
#include <string_view>

// Nebulite
#include "Nebulite/Graphics/RmlUi/RmlNodes.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

namespace Nebulite::Graphics::RmlUi::RmlNodes {
namespace {
/**
 * @brief Checks whether a name is empty or starts with a forbidden character.
 * @param name The name to inspect.
 * @return true for an empty name or an initial digit, hyphen, or period.
 */
bool invalidStart(std::string_view const name) {
    return name.empty()
        || Utility::StringHandler::isNumber(name.front())
        || name.front() == '-'
        || name.front() == '.';
}
} // namespace

bool validName(std::string_view const name) {
    if (invalidStart(name)) {
        return false;
    }
    return std::ranges::all_of(name, [](unsigned char const c) {
        return Utility::StringHandler::isAlpha(c)
            || !Utility::StringHandler::isAscii(c)
            || c == '_'
            || c == ':'
            || Utility::StringHandler::isNumber(c)
            || c == '-'
            || c == '.';
    });
}

bool validText(std::string_view const text) {
    return std::ranges::all_of(text, [](unsigned char const c) {
        return !Utility::StringHandler::isC0Control(c) || c == '\t' || c == '\r' || c == '\n';
    });
}

bool validAttribute(std::string_view const name, std::string_view const value) {
    return validName(name) && validText(value);
}

} // namespace Nebulite::Graphics::RmlUi::RmlNodes
