#ifndef NEBULITE_GRAPHICS_RMLUI_JSONRMLPARSER_HPP
#define NEBULITE_GRAPHICS_RMLUI_JSONRMLPARSER_HPP

//------------------------------------------
// Includes

// Standard library
#include <expected>
#include <string>
#include <string_view>

// External
#include <rapidjson/document.h>

//------------------------------------------
/**
 * @namespace Nebulite::Graphics::RmlUi::JsonRmlParser
 * @brief Serializes JSON nodes into RML without creating UI elements.
 * @details Does not require a renderer, context, or loaded document.
 */
namespace Nebulite::Graphics::RmlUi::JsonRmlParser {
/**
 * @brief Wraps text in CDATA without entity-encoding its contents.
 * @details Embedded closing delimiters are split across adjacent CDATA sections.
 * @param text The text to wrap.
 * @return CDATA markup preserving the supplied text.
 */
[[nodiscard]] std::string wrapCData(std::string_view text);

/**
 * @brief Converts a JSON node or node array into canonical RML markup.
 * @param nodes The node tree to serialize.
 * @return The RML string, or a diagnostic describing an invalid node tree.
 */
[[nodiscard]] std::expected<std::string, std::string> parse(rapidjson::Value const& nodes);
} // namespace Nebulite::Graphics::RmlUi::JsonRmlParser
#endif // NEBULITE_GRAPHICS_RMLUI_JSONRMLPARSER_HPP
