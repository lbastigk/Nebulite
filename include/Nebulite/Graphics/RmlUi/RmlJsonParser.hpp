#ifndef NEBULITE_GRAPHICS_RMLUI_RMLJSONPARSER_HPP
#define NEBULITE_GRAPHICS_RMLUI_RMLJSONPARSER_HPP

//------------------------------------------
// Includes

// Standard library
#include <expected>
#include <string>
#include <string_view>
#include <vector>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/BaseXMLParser.h>
#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

//------------------------------------------
namespace Nebulite::Graphics::RmlUi {
/**
 * @class Nebulite::Graphics::RmlUi::RmlJsonParser
 * @brief Builds owning JSON nodes through RmlUi's parser callbacks, without element instancing.
 * @details Does not require a renderer, context, or loaded document.
 */
class RmlJsonParser final : public Rml::BaseXMLParser {
public:
    /**
     * @brief Parses an RML document or fragment into an owning array of JSON nodes.
     * @param source RML markup to parse.
     * @return The node tree, or a diagnostic describing invalid markup.
     */
    [[nodiscard]] static std::expected<rapidjson::Document, std::string> parse(std::string_view source);

    /**
     * @brief Checks whether an element or attribute name is valid for RML conversion.
     */
    [[nodiscard]] static bool validName(std::string_view name);

    /**
     * @brief Rejects C0 control characters except tab, carriage return, and line feed.
     * @details Does not validate UTF-8 or reject DEL and non-ASCII bytes.
     */
    [[nodiscard]] static bool validText(std::string_view text);

    void HandleElementStart(Rml::String const& name, Rml::XMLAttributes const& attributes) override;
    void HandleElementEnd(Rml::String const& name) override;
    void HandleData(Rml::String const& data, Rml::XMLDataType type) override;

private:
    explicit RmlJsonParser(std::string marker);

    [[nodiscard]] bool complete() const;
    void append(rapidjson::Value node);

    rapidjson::Document nodes{rapidjson::kArrayType};
    std::vector<rapidjson::Value> frames;
    std::string endMarker;
    bool started = false;
    bool finished = false;
    bool markerSeen = false;
    bool valid = true;
};
} // namespace Nebulite::Graphics::RmlUi
#endif // NEBULITE_GRAPHICS_RMLUI_RMLJSONPARSER_HPP
