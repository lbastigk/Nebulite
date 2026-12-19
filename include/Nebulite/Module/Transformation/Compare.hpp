#ifndef NEBULITE_MODULE_TRANSFORMATION_COMPARE_HPP
#define NEBULITE_MODULE_TRANSFORMATION_COMPARE_HPP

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
 * @class Nebulite::Module::Transformation::Compare
 * @brief Various transformations for comparing JSON values.
 */
class Compare final : public Base::TransformationModule {
public:
    explicit Compare(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    //------------------------------------------
    // Available Transformations

    static bool eq(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr eqName = "eq";
    static auto constexpr eqDesc = "Converts the current JSON value and one argument to double, then checks whether they are equal.\n"
        "Numeric strings and boolean current values are converted.\n"
        "An unconvertible operand or incorrect argument count fails.\n"
        "Usage: |eq <number> -> {bool}\n";

    static bool neq(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr neqName = "neq";
    static auto constexpr neqDesc = "Converts the current JSON value and one argument to double, then checks whether they are not equal.\n"
        "Numeric strings and boolean current values are converted.\n"
        "An unconvertible operand or incorrect argument count fails.\n"
        "Usage: |neq <number> -> {bool}\n";

    static bool gt(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr gtName = "gt";
    static auto constexpr gtDesc = "Converts the current JSON value and one argument to double, then checks whether the current value is greater.\n"
        "Numeric strings and boolean current values are converted.\n"
        "An unconvertible operand or incorrect argument count fails.\n"
        "Usage: |gt <number> -> {bool}\n";

    static bool geq(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr geqName = "geq";
    static auto constexpr geqDesc = "Converts the current JSON value and one argument to double, then checks whether the current value is greater than or equal.\n"
        "Numeric strings and boolean current values are converted.\n"
        "An unconvertible operand or incorrect argument count fails.\n"
        "Usage: |geq <number> -> {bool}\n";

    static bool lt(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr ltName = "lt";
    static auto constexpr ltDesc = "Converts the current JSON value and one argument to double, then checks whether the current value is less.\n"
        "Numeric strings and boolean current values are converted.\n"
        "An unconvertible operand or incorrect argument count fails.\n"
        "Usage: |lt <number> -> {bool}\n";

    static bool leq(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr leqName = "leq";
    static auto constexpr leqDesc = "Converts the current JSON value and one argument to double, then checks whether the current value is less than or equal.\n"
        "Numeric strings and boolean current values are converted.\n"
        "An unconvertible operand or incorrect argument count fails.\n"
        "Usage: |leq <number> -> {bool}\n";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_COMPARE_HPP
