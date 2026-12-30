//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cstdio>
#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// External
#include <RmlUi/Core/BaseXMLParser.h>
#include <RmlUi/Core/StreamMemory.h>
#include <RmlUi/Core/StringUtilities.h>
#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/RmlJsonParser.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Graphics::RmlUi {
namespace {
rapidjson::Value jsonString(std::string_view const text, rapidjson::Document::AllocatorType& allocator) {
    return {text.data(), static_cast<rapidjson::SizeType>(text.size()), allocator};
}

bool invalidStart(std::string_view const name) {
    return name.empty()
        || Utility::StringHandler::isNumber(name.front())
        || name.front() == '-'
        || name.front() == '.';
}

} // namespace

bool RmlJsonParser::validName(std::string_view const name) {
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

bool RmlJsonParser::validText(std::string_view const text) {
    return std::ranges::all_of(text, [](unsigned char const c) {
        return !Utility::StringHandler::isC0Control(c) || c == '\t' || c == '\r' || c == '\n';
    });
}

std::expected<rapidjson::Document, std::string> RmlJsonParser::parse(std::string_view source) {
    if (!validText(source)) {
        return std::unexpected("RML contains invalid control characters.");
    }
    auto const first = source.find_first_not_of(" \t\r\n");
    if (first != std::string_view::npos && source.substr(first).starts_with("<?xml")) {
        auto const end = source.find("?>", first);
        if (end == std::string_view::npos) {
            return std::unexpected("RML contains an unterminated XML declaration.");
        }
        source.remove_prefix(end + 2);
    }

    // The parser stops after its first root and returns no success status. The
    // wrapper supports fragments with multiple roots and top-level text, but user
    // markup could close it prematurely, leaving the remaining input unparsed.
    // A trailing marker confirms that parsing reached the end of the fragment.
    // It must not occur in the input, or user text could impersonate that marker.
    // HandleData removes it from top-level text; completion also requires the
    // wrapper to close and all user elements to close without validation errors.
    std::string marker = "__nebulite_rml_end__";
    while (source.contains(marker)) {
        marker += '_';
    }
    std::string const wrapped = "<nebulite-fragment>" + std::string(source) + marker + "</nebulite-fragment>";
    Rml::StreamMemory stream;
    stream.Write(wrapped.data(), wrapped.size());
    stream.Seek(0, SEEK_SET);
    RmlJsonParser parser(std::move(marker));
    parser.Parse(&stream);
    if (!parser.complete()) {
        return std::unexpected("Malformed or incomplete RML.");
    }
    return std::move(parser.nodes);
}

RmlJsonParser::RmlJsonParser(std::string marker) : endMarker(std::move(marker)) {
    RegisterCDATATag("style");
    RegisterCDATATag("script");
}

bool RmlJsonParser::complete() const {
    return valid && finished && markerSeen && frames.empty();
}

void RmlJsonParser::HandleElementStart(Rml::String const& name, Rml::XMLAttributes const& attributes) {
    if (!started) {
        started = true;
        return;
    }
    if (!valid || finished || !validName(name)) {
        valid = false;
        return;
    }
    auto& allocator = nodes.GetAllocator();
    rapidjson::Value node(rapidjson::kObjectType);
    node.AddMember("type", "element", allocator);
    node.AddMember("tagName", jsonString(name, allocator), allocator);
    rapidjson::Value members(rapidjson::kObjectType);
    std::vector<std::pair<std::string, std::string>> sortedAttributes;
    for (auto const& [key, attribute] : attributes) {
        Rml::String value;
        if (!validName(key) || !attribute.GetInto(value) || !validText(value)) {
            valid = false;
            return;
        }
        sortedAttributes.emplace_back(key, std::move(value));
    }
    std::ranges::sort(sortedAttributes);
    for (auto const& [key, value] : sortedAttributes) {
        members.AddMember(jsonString(key, allocator), jsonString(value, allocator), allocator);
    }
    node.AddMember("attributes", std::move(members), allocator);
    node.AddMember("children", rapidjson::Value(rapidjson::kArrayType), allocator);
    frames.push_back(std::move(node));
}

void RmlJsonParser::HandleElementEnd(Rml::String const& name) {
    if (!valid) {
        return;
    }
    if (frames.empty()) {
        valid = name == "nebulite-fragment" && markerSeen && !finished;
        finished = true;
        return;
    }
    auto const& tagName = frames.back()["tagName"];
    if (std::string_view(tagName.GetString(), tagName.GetStringLength()) != name) {
        valid = false;
        return;
    }
    auto node = std::move(frames.back());
    frames.pop_back();
    append(std::move(node));
}

void RmlJsonParser::HandleData(Rml::String const& data, Rml::XMLDataType const type) {
    if (!valid) {
        return;
    }
    std::string_view text = data;
    if (frames.empty() && text.ends_with(endMarker)) {
        text.remove_suffix(endMarker.size());
        markerSeen = true;
    }
    if (text.empty()) {
        return;
    }
    auto const decoded = type == Rml::XMLDataType::CDATA
        ? std::string(text)
        : Rml::StringUtilities::DecodeRml(std::string(text));
    if (!validText(decoded)) {
        valid = false;
        return;
    }
    auto& allocator = nodes.GetAllocator();
    rapidjson::Value node(rapidjson::kObjectType);
    node.AddMember("type", "text", allocator);
    node.AddMember("text", jsonString(decoded, allocator), allocator);
    append(std::move(node));
}

void RmlJsonParser::append(rapidjson::Value node) {
    auto& children = frames.empty() ? static_cast<rapidjson::Value&>(nodes) : frames.back()["children"];
    children.PushBack(std::move(node), nodes.GetAllocator());
}
} // namespace Nebulite::Graphics::RmlUi
