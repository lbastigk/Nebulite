#ifndef NEBULITE_MODULE_TRANSFORMATION_TYPES_HPP
#define NEBULITE_MODULE_TRANSFORMATION_TYPES_HPP

//------------------------------------------
// Includes

// Standard library
#include <memory>

// Nebulite
#include "Nebulite/Module/Base/TransformationModule.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Data {
class JsonScope;
} // namespace Nebulite::Data

//------------------------------------------
namespace Nebulite::Module::Transformation {
/**
 * @class Nebulite::Module::Transformation::Types
 * @brief Various type metadata extraction and marshaling transformations
 */
class Types final : public Base::TransformationModule {
public:
    explicit Types(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    //------------------------------------------
    // Available Transformations

    static bool defaultToString(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr defaultToStringName = "default";
    static auto constexpr defaultToStringDesc = "Replaces a null or missing value with the given string.\n"
        "Non-null values are unchanged. Omitting the string defaults to an empty string.\n"
        "Usage: |default [string] -> {currentValue/string}\n";

    static bool typeAsNumber(Data::JsonScope& jsonDoc);
    static auto constexpr typeAsNumberName = "typeAsNumber";
    static auto constexpr typeAsNumberDesc = "Converts the current JSON type value to a number.\n"
        "Usage: |typeAsNumber -> {number}\n"
        "where the number reflects the enum value JsonMetadata::KeyType.\n";

    static bool typeAsSimpleString(Data::JsonScope& jsonDoc);
    static auto constexpr typeAsSimpleStringName = "typeAsSimpleString";
    static auto constexpr typeAsSimpleStringDesc = "Converts the current JSON type value to a string.\n"
        "Usage: |typeAsSimpleString -> {null,value,array,object}\n";

    static bool typeAsString(Data::JsonScope& jsonDoc);
    static auto constexpr typeAsStringName = "typeAsString";
    static auto constexpr typeAsStringDesc = "Converts the current JSON type value to a string with metadata.\n"
        "Usage: |typeAsString -> {value:metadata,array:metadata,object:metadata}\n";

    static bool serialize(Data::JsonScope& jsonDoc);
    static auto constexpr serializeName = "serialize";
    static auto constexpr serializeDesc = "Serializes the current JSON value to a string.\n"
        "Object keys are sorted recursively and array order is preserved; the output is not canonical JSON.\n"
        "Usage: |serialize -> {string}\n";

    static bool deserialize(Data::JsonScope& jsonDoc);
    static auto constexpr deserializeName = "deserialize";
    static auto constexpr deserializeDesc = "Deserializes the current JSON string value stored in root.\n"
        "Accepts JSON and JSONC, including scalar values. Invalid or empty input fails.\n"
        "Usage: |deserialize -> {value}\n";

    static bool exists(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr existsName = "exists";
    static auto constexpr existsDesc = "Checks whether the current value or a specified key is non-null.\n"
        "Missing and null values do not exist; empty strings, arrays, and objects do.\n"
        "Usage: |exists [key] -> {bool}\n";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_TYPES_HPP
