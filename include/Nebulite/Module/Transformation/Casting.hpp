#ifndef NEBULITE_MODULE_TRANSFORMATION_CASTING_HPP
#define NEBULITE_MODULE_TRANSFORMATION_CASTING_HPP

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
 * @class Nebulite::Module::Transformation::Casting
 * @brief Casting transformation functions for simple values.
 */
class Casting final : public Base::TransformationModule {
public:
    explicit Casting(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    //------------------------------------------
    // Available Transformations

    static bool toInt(Data::JsonScope& jsonDoc);
    static auto constexpr toIntName = "toInt";
    static auto constexpr toIntDesc = "Casts the current JSON value to an integer.\n"
        "Usage: |toInt -> {value:int}\n"
        "Non-numeric values default to 0, but fails if the value is null.\n";

    static bool toString(Data::JsonScope& jsonDoc);
    static auto constexpr toStringName = "toString";
    static auto constexpr toStringDesc = "Converts the current JSON value to a string representation.\n"
        "Usage: |toString -> {string}\n"
        "Either the value as string, or '[array]' or '{object}' or 'null'\n";

    static bool toBool(Data::JsonScope& jsonDoc);
    static auto constexpr toBoolName = "toBool";
    static auto constexpr toBoolDesc = "Converts the current JSON value to a boolean.\n"
        "Usage: |toBool -> {value:bool}\n"
        "'true' values: true, 1, '1', 'true', 'yes', 'on' (case-insensitive)\n"
        "'false' values: false, 0, '0', 'false', 'no', 'off' (case-insensitive)\n"
        "Any other value defaults to false, but fails if the value is null.\n";

    static bool toDouble(Data::JsonScope& jsonDoc);
    static auto constexpr toDoubleName = "toDouble";
    static auto constexpr toDoubleDesc = "Converts the current JSON value to a double.\n"
        "Usage: |toDouble -> {value:double}\n"
        "Non-numeric values default to 0.0, but fails if the value is null.\n";

    static bool toBoolString(Data::JsonScope& jsonDoc);
    static auto constexpr toBoolStringName = "toBoolString";
    static auto constexpr toBoolStringDesc = "Converts the current JSON value to a boolean string.\n"
        "Usage: |toBoolString -> {value:string}\n"
        "Either 'true' or 'false'. Fails if the current value is null.\n";

    static bool formatNumber(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr formatNumberName = "formatNumber";
    static auto constexpr formatNumberDesc = "Formats the current simple value when it converts to numeric text.\n"
        "A non-numeric simple value is unchanged.\n"
        "Usage: |formatNumber <format> -> {string}\n"
        "If the stored value is not a simple value, the transformation fails.\n"
        "Precision is supported only for floating-point formatters.\n"
        "Example formatters: 04.2f, 5i, 06i, .2e, .2E\n";

    static bool roundUp(Data::JsonScope& jsonDoc);
    static auto constexpr roundUpName = "roundUp";
    static auto constexpr roundUpName2 = "ceiling";
    static auto constexpr roundUpDesc = "Rounds the current JSON numeric value up to the nearest integer.\n"
        "Usage: |roundUp/ceiling -> {value:int}\n"
        "Uses the JSON double conversion.\n"
        "An unconvertible non-null value defaults to 0. Null or missing values fail.\n";

    static bool roundDown(Data::JsonScope& jsonDoc);
    static auto constexpr roundDownName = "roundDown";
    static auto constexpr roundDownName2 = "floor";
    static auto constexpr roundDownDesc = "Rounds the current JSON numeric value down to the nearest integer.\n"
        "Usage: |roundDown/floor -> {value:int}\n"
        "Uses the JSON double conversion.\n"
        "An unconvertible non-null value defaults to 0. Null or missing values fail.\n";

    static bool round(Data::JsonScope& jsonDoc);
    static auto constexpr roundName = "round";
    static auto constexpr roundDesc = "Rounds the current JSON numeric value to the nearest integer.\n"
        "Usage: |round -> {value:int}\n"
        "Uses the JSON double conversion.\n"
        "An unconvertible non-null value defaults to 0. Null or missing values fail.\n";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_CASTING_HPP
