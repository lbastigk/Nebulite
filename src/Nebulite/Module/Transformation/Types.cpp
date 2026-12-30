//------------------------------------------
// Includes

// Standard library
#include <string>
#include <utility>

// Nebulite
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Module/Transformation/Types.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Transformation {

void Types::bindTransformations() {
    bindTransformation(&Types::defaultToString, defaultToStringName, defaultToStringDesc);
    bindTransformation(&Types::typeAsNumber, typeAsNumberName, typeAsNumberDesc);
    bindTransformation(&Types::typeAsSimpleString, typeAsSimpleStringName, typeAsSimpleStringDesc);
    bindTransformation(&Types::typeAsString, typeAsStringName, typeAsStringDesc);
    bindTransformation(&Types::serialize, serializeName, serializeDesc);
    bindTransformation(&Types::deserialize, deserializeName, deserializeDesc);
    bindTransformation(&Types::exists, existsName, existsDesc);
}

bool Types::defaultToString(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc){
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        jsonDoc.set<std::string>(rootKey, args.recombineSubspan(1));
    }
    return true;
}

bool Types::typeAsNumber(Data::JsonScope& jsonDoc) {
    jsonDoc.set<int>(rootKey, std::to_underlying(jsonDoc.memberType(rootKey)));
    return true;
}

bool Types::typeAsSimpleString(Data::JsonScope& jsonDoc){
    switch (jsonDoc.memberType(rootKey)) {
        case Data::JsonMetadata::KeyType::null:
            jsonDoc.set<std::string>(rootKey, "null");
            break;
        case Data::JsonMetadata::KeyType::value:
            jsonDoc.set<std::string>(rootKey, "value");
            break;
        case Data::JsonMetadata::KeyType::array:
            jsonDoc.set<std::string>(rootKey, "array");
            break;
        case Data::JsonMetadata::KeyType::object:
            jsonDoc.set<std::string>(rootKey, "object");
            break;
        default:
            std::unreachable();
    }
    return true;
}

bool Types::typeAsString(Data::JsonScope& jsonDoc) {
    std::string const type = jsonDoc.memberTypeString(rootKey);
    jsonDoc.set<std::string>(rootKey, type);
    return true;
}

bool Types::serialize(Data::JsonScope& jsonDoc) {
    std::string const serialized = jsonDoc.serialize();
    jsonDoc.set<std::string>(rootKey, serialized);
    return true;
}

bool Types::deserialize(Data::JsonScope& jsonDoc) {
    auto const serialized = jsonDoc.get<std::string>(rootKey).value_or("");
    if (!Data::Json::isJsonOrJsonc(serialized)) {
        return false;
    }
    Data::Json tempDoc;
    tempDoc.deserialize(serialized);
    jsonDoc.setSubDoc(rootKey, tempDoc);
    return true;
}

bool Types::exists(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc) {
    if (args.size() > 2) {
        return false;
    }
    if (jsonDoc.memberType(rootKey.addMember(args.size() == 2 ? args[1] : "")) == Data::JsonMetadata::KeyType::null) {
        jsonDoc.set<bool>(rootKey, false);
    }
    else {
        jsonDoc.set<bool>(rootKey, true);
    }
    return true;
}

} // namespace Nebulite::Module::Transformation
