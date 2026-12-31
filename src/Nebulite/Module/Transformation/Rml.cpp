//------------------------------------------
// Includes

// Standard library
#include <string>
#include <string_view>
#include <variant>

// External
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

// Nebulite
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Graphics/RmlUi/JsonRmlParser.hpp"
#include "Nebulite/Graphics/RmlUi/RmlJsonParser.hpp"
#include "Nebulite/Module/Transformation/Rml.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Transformation {

void Rml::bindTransformations() {
    bindCategory("rml", "Transformations for inspecting and serializing RML without loading documents.\n");
    bindTransformation(&Rml::toJson, toJsonName, toJsonDesc);
    bindTransformation(&Rml::toRml, toRmlName, toRmlDesc);
}

bool Rml::toJson(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc) {
    if (args.size() != 1) {
        return false;
    }
    auto const value = jsonDoc.getVariant(rootKey);
    auto const* const source = value ? std::get_if<std::string>(&*value) : nullptr;
    if (!source) {
        return false;
    }
    auto const parsed = Graphics::RmlUi::RmlJsonParser::parse(*source);
    if (!parsed) {
        return false;
    }
    rapidjson::StringBuffer buffer;
    rapidjson::Writer writer(buffer);
    parsed->Accept(writer);
    jsonDoc.deserialize(std::string_view(buffer.GetString(), buffer.GetSize()));
    return true;
}

bool Rml::toRml(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc) {
    if (args.size() != 1) {
        return false;
    }
    auto const serialized = jsonDoc.serialize();
    rapidjson::Document nodes;
    nodes.Parse(serialized.data(), serialized.size());
    if (nodes.HasParseError()) {
        return false;
    }
    auto const result = Graphics::RmlUi::JsonRmlParser::parse(nodes);
    if (!result) {
        return false;
    }
    jsonDoc.set<std::string>(rootKey, *result);
    return true;
}
} // namespace Nebulite::Module::Transformation
