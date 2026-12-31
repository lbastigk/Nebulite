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
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Graphics/RmlUi/RmlJsonParser.hpp"
#include "Nebulite/Graphics/RmlUi/RmlNodes.hpp"

//------------------------------------------
namespace Nebulite::Graphics::RmlUi {
std::expected<rapidjson::Document, std::string> RmlJsonParser::parse(std::string_view source) {
    // Reject unsupported control characters before invoking the parser.
    if (!RmlNodes::validText(source)) {
        return std::unexpected("RML contains invalid control characters.");
    }

    // Remove an optional XML declaration before wrapping the fragment.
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

    // Parse the wrapped input into owning nodes through RmlUi callbacks.
    Rml::StreamMemory stream;
    stream.Write(wrapped.data(), wrapped.size());
    stream.Seek(0, SEEK_SET);
    RmlJsonParser parser(std::move(marker));
    parser.Parse(&stream);

    // Reject incomplete parsing before returning the node tree.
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
    if (!valid || finished || !RmlNodes::validName(name)) {
        valid = false;
        return;
    }
    auto& allocator = nodes.GetAllocator();
    rapidjson::Value node(rapidjson::kObjectType);
    node.AddMember("type", "element", allocator);
    node.AddMember("tagName", Data::RjDirectAccess::makeOwningString(name, allocator), allocator);
    rapidjson::Value members(rapidjson::kObjectType);
    std::vector<std::pair<std::string, std::string>> sortedAttributes;
    for (auto const& [key, attribute] : attributes) {
        Rml::String value;
        if (!attribute.GetInto(value) || !RmlNodes::validAttribute(key, value)) {
            valid = false;
            return;
        }
        sortedAttributes.emplace_back(key, std::move(value));
    }
    std::ranges::sort(sortedAttributes);
    for (auto const& [key, value] : sortedAttributes) {
        members.AddMember(Data::RjDirectAccess::makeOwningString(key, allocator),
                          Data::RjDirectAccess::makeOwningString(value, allocator), allocator);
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
    if (Data::RjDirectAccess::stringView(tagName) != name) {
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
    if (!RmlNodes::validText(decoded)) {
        valid = false;
        return;
    }
    auto& allocator = nodes.GetAllocator();
    rapidjson::Value node(rapidjson::kObjectType);
    node.AddMember("type", "text", allocator);
    node.AddMember("text", Data::RjDirectAccess::makeOwningString(decoded, allocator), allocator);
    append(std::move(node));
}

void RmlJsonParser::append(rapidjson::Value node) {
    auto& children = frames.empty() ? static_cast<rapidjson::Value&>(nodes) : frames.back()["children"];
    children.PushBack(std::move(node), nodes.GetAllocator());
}
} // namespace Nebulite::Graphics::RmlUi
