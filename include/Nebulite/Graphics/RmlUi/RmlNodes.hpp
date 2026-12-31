#ifndef NEBULITE_GRAPHICS_RMLUI_RMLNODES_HPP
#define NEBULITE_GRAPHICS_RMLUI_RMLNODES_HPP

//------------------------------------------
// Includes

// Standard library
#include <string_view>

// External
#include <rapidjson/rapidjson.h>

//------------------------------------------
/**
 * @namespace Nebulite::Graphics::RmlUi::RmlNodes
 * @brief Shared node-schema constants and validation for RML parsers.
 */
namespace Nebulite::Graphics::RmlUi::RmlNodes {
/**
 * @brief Number of element-node members: type, tagName, attributes, and children.
 */
inline rapidjson::SizeType constexpr elementNodeMemberCount = 4;

/**
 * @brief Number of text-node members: type and text.
 */
inline rapidjson::SizeType constexpr textNodeMemberCount = 2;

/**
 * @brief Checks whether an element or attribute name is valid for RML conversion.
 * @param name The name to validate.
 * @return true if the name satisfies the supported RML naming rules.
 */
[[nodiscard]] bool validName(std::string_view name);

/**
 * @brief Rejects C0 control characters except tab, carriage return, and line feed.
 * @details Does not validate UTF-8 or reject DEL and non-ASCII bytes.
 * @param text The text to validate.
 * @return true if the text contains no unsupported control characters.
 */
[[nodiscard]] bool validText(std::string_view text);

/**
 * @brief Validates an attribute's name and text value.
 * @param name The attribute name.
 * @param value The attribute value.
 * @return true if both the name and value are valid.
 */
[[nodiscard]] bool validAttribute(std::string_view name, std::string_view value);

} // namespace Nebulite::Graphics::RmlUi::RmlNodes
#endif // NEBULITE_GRAPHICS_RMLUI_RMLNODES_HPP
