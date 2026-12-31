//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cstddef>
#include <expected>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// External
#include <RmlUi/Core/StringUtilities.h>
#include <rapidjson/document.h>

// Nebulite
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Graphics/RmlUi/JsonRmlParser.hpp"
#include "Nebulite/Graphics/RmlUi/RmlNodes.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Graphics::RmlUi::JsonRmlParser {
namespace {
using Data::RjDirectAccess::stringView;

/**
 * @brief Checks whether a tag requires raw-text serialization, ignoring case.
 * @param name The element's tag name.
 * @return true for style or script tags, false otherwise.
 */
bool rawTextTag(std::string_view const name) {
    auto const lower = Rml::StringUtilities::ToLower(std::string(name));
    return lower == "style" || lower == "script";
}

/**
 * @brief Checks whether raw text contains its enclosing element's closing tag.
 * @details Scans non-overlapping tag candidates in a single forward pass.
 * @param text The raw content to inspect.
 * @param tag The enclosing tag name.
 * @return true if a closing tag is found, ignoring case and surrounding tag whitespace.
 */
bool closesRawTextTag(std::string_view const text, std::string_view const tag) {
    std::string_view constexpr whitespace = " \t\r\n";
    std::size_t start = std::string_view::npos;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] == '<') {
            // Earlier candidates containing another '<' cannot be valid closing tags.
            start = index;
            continue;
        }
        if (text[index] != '>' || start == std::string_view::npos) {
            continue;
        }
        auto candidate = text.substr(start + 1, index - start - 1);
        start = std::string_view::npos;
        Utility::StringHandler::strip(candidate, whitespace);
        if (!candidate.starts_with('/')) {
            continue;
        }
        candidate.remove_prefix(1);
        Utility::StringHandler::strip(candidate, whitespace);
        Rml::StringView const candidateView(candidate.data(), candidate.data() + candidate.size());
        Rml::StringView const tagView(tag.data(), tag.data() + tag.size());
        if (Rml::StringUtilities::StringCompareCaseInsensitive(candidateView, tagView)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Validates and serializes a text node, respecting raw-text elements.
 * @details Ordinary text is entity-encoded; text containing braces uses CDATA.
 * @param node The text node to serialize.
 * @param raw Whether to leave the text unescaped.
 * @pre node is an object.
 * @return Serialized text, or a diagnostic for invalid content or node shape.
 */
std::expected<std::string, std::string> serializeText(rapidjson::Value const& node, bool const raw) {
    if (node.MemberCount() != RmlNodes::textNodeMemberCount || !node.HasMember("text") || !node["text"].IsString()
        || !RmlNodes::validText(stringView(node["text"]))) {
        return std::unexpected("Text nodes require type and a valid text string.");
    }
    auto text = std::string(stringView(node["text"]));
    if (raw) {
        return text;
    }
    auto const encoded = Rml::StringUtilities::EncodeRml(text);
    // CDATA prevents literal braces from terminating RmlUi's markup parser early.
    return text.find_first_of("{}") == std::string::npos ? encoded : wrapCData(encoded);
}

/**
 * @brief Validates and concatenates a raw-text element's children before checking closing tags.
 * @details Checking the combined content also detects tags split across child boundaries.
 * @param children The child-node array.
 * @param tag The enclosing raw-text tag name.
 * @pre children is an array.
 * @return The raw content, or a diagnostic for invalid children or an enclosing closing tag.
 */
std::expected<std::string, std::string> serializeRawText(rapidjson::Value const& children, std::string_view const tag) {
    std::string result;
    for (auto const& child : children.GetArray()) {
        if (!child.IsObject() || !child.HasMember("type") || !child["type"].IsString()
            || stringView(child["type"]) != "text") {
            return std::unexpected("Style and script elements may only contain text nodes.");
        }
        auto const text = serializeText(child, true);
        if (!text) {
            return std::unexpected(text.error());
        }
        result += *text;
    }
    if (closesRawTextTag(result, tag)) {
        return std::unexpected("Raw text must not contain its enclosing style or script closing tag.");
    }
    return result;
}

/**
 * @brief Validates an element node and builds its opening-tag prefix.
 * @details Attributes are sorted by name and their values are entity-encoded.
 * @param node The element node to serialize.
 * @pre node is an object with a string-valued type member.
 * @return The tag prefix without the final closing delimiter, or a validation diagnostic.
 */
std::expected<std::string, std::string> elementOpeningTag(rapidjson::Value const& node) {
    static_assert(RmlNodes::elementNodeMemberCount == 4, "New node members detected. Please expand the Json->Rml parser.");
    if (stringView(node["type"]) != "element"
        || node.MemberCount() != RmlNodes::elementNodeMemberCount
        || !node.HasMember("tagName") || !node["tagName"].IsString() || !RmlNodes::validName(stringView(node["tagName"]))
        || !node.HasMember("attributes") || !node["attributes"].IsObject()
        || !node.HasMember("children") || !node["children"].IsArray()
    ) {
        return std::unexpected("Element nodes require type, a valid tagName, attributes, and children.");
    }
    std::vector<std::pair<std::string, std::string>> attributes;
    for (auto const& member : node["attributes"].GetObject()) {
        if (!member.value.IsString()
            || !RmlNodes::validAttribute(stringView(member.name), stringView(member.value))
        ) {
            return std::unexpected("Attributes require valid names and string values.");
        }
        attributes.emplace_back(stringView(member.name), stringView(member.value));
    }
    std::ranges::sort(attributes);
    std::string result = '<' + std::string(stringView(node["tagName"]));
    for (auto const& [key, value] : attributes) {
        result += ' ' + key + "=\"" + Rml::StringUtilities::EncodeRml(value) + '"';
    }
    return result;
}

/**
 * @struct Frame
 * @brief Tracks iterative node serialization and deferred closing tags.
 */
struct Frame {
    rapidjson::Value const* node;
    bool closing;
};

/**
 * @brief Pushes children in reverse order so stack traversal preserves their original order.
 * @param children The child-node array.
 * @param frames The traversal stack receiving the child frames.
 * @pre children is an array.
 */
void pushChildren(rapidjson::Value const& children, std::vector<Frame>& frames) {
    for (auto const& child : children.GetArray() | std::views::reverse) {
        frames.push_back({.node = &child, .closing = false});
    }
}
} // namespace

std::string wrapCData(std::string_view const text) {
    return "<![CDATA[" + Utility::StringHandler::replaceAll(text, "]]>", "]]]]><![CDATA[>") + "]]>";
}

std::expected<std::string, std::string> parse(rapidjson::Value const& nodes) {
    // Seed the traversal with a single node or a fragment's roots.
    std::vector<Frame> frames;
    if (nodes.IsArray()) {
        pushChildren(nodes, frames);
    } else if (nodes.IsObject()) {
        frames.push_back({.node = &nodes, .closing = false});
    } else {
        return std::unexpected("Expected a node object or an array of nodes.");
    }

    // Traverse iteratively, placing children ahead of deferred closing tags.
    std::string result;
    while (!frames.empty()) {
        auto const frame = frames.back();
        frames.pop_back();
        auto const& node = *frame.node;

        // Emit deferred closing tags after their children have been serialized.
        if (frame.closing) {
            result += "</" + std::string(stringView(node["tagName"])) + ">";
            continue;
        }

        // Validate the node shape before dispatching by type.
        if (!node.IsObject() || !node.HasMember("type") || !node["type"].IsString()) {
            return std::unexpected("Every node must be an object with a string type.");
        }

        // Serialize ordinary text; raw-text children are handled with their parent.
        auto const type = stringView(node["type"]);
        if (type == "text") {
            auto const text = serializeText(node, false);
            if (!text) {
                return std::unexpected(text.error());
            }
            result += *text;
            continue;
        }

        // Validate the element and emit its opening-tag prefix.
        auto const openingTag = elementOpeningTag(node);
        if (!openingTag) {
            return std::unexpected(openingTag.error());
        }
        auto const name = std::string(stringView(node["tagName"]));
        result += *openingTag;

        // Close empty elements now, or schedule children and a deferred closing tag.
        auto const& children = node["children"];
        if (children.Empty()) {
            result += "/>";
            continue;
        }
        result += '>';

        // Validate raw content as a whole, including boundaries between text children.
        if (rawTextTag(name)) {
            auto const text = serializeRawText(children, name);
            if (!text) {
                return std::unexpected(text.error());
            }
            result += *text + "</" + name + ">";
            continue;
        }
        frames.push_back({.node = &node, .closing = true});
        pushChildren(children, frames);
    }
    return result;
}
} // namespace Nebulite::Graphics::RmlUi::JsonRmlParser
