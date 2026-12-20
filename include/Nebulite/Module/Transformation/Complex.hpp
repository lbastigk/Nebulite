#ifndef NEBULITE_MODULE_TRANSFORMATION_COMPLEX_HPP
#define NEBULITE_MODULE_TRANSFORMATION_COMPLEX_HPP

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
 * @class Nebulite::Module::Transformation::Complex
 * @brief Various transformations for complex numbers
 */
class Complex final : public Base::TransformationModule {
public:
    explicit Complex(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    //------------------------------------------
    // Available Transformations

    static bool numberToComplex(Data::JsonScope& jsonDoc);
    static auto constexpr numberToComplexName = "numberToComplex";
    static auto constexpr numberToComplexDesc = "Converts the current JSON value to double and stores it as a complex object with zero imaginary part.\n"
        "Numeric strings and booleans are convertible.\n"
        "Complex literals such as 1+2i are not parsed.\n"
        "The transformation fails if the current value cannot be converted to double.\n"
        "Usage: |numberToComplex -> {complex-object}\n";

    static bool complexAbs(Data::JsonScope& jsonDoc);
    static auto constexpr complexAbsName = "complexAbs";
    static auto constexpr complexAbsDesc = "Converts the current JSON value to double and calculates its absolute value.\n"
        "Complex objects are not accepted.\n"
        "The transformation fails if the value cannot be converted to double.\n"
        "Usage: |complexAbs -> {absolute-value}\n";

    static bool complexArg(Data::JsonScope& jsonDoc);
    static auto constexpr complexArgName = "complexArg";
    static auto constexpr complexArgDesc = "Converts the current JSON value to double, treats it as a real complex number, and calculates its phase angle in radians.\n"
        "Complex objects are not accepted.\n"
        "The transformation fails if the value cannot be converted to double.\n"
        "Usage: |complexArg -> {argument}\n";

    static bool complexToString(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr complexToStringName = "complexToString";
    static auto constexpr complexToStringDesc = "Formats the contained complex number object to a string.\n"
        "If the stored value is not a complex number, the value is not modified.\n"
        "An optional format specifier can be provided to control the formatting of the real and imaginary parts.\n"
        "An invalid formatter fails the transformation.\n"
        "Precision is supported only for floating-point formatters.\n"
        "Example formatters: 04.2f, 5i, 06i, .2e, .2E\n"
        "Usage: |complexToString [formatter] -> {string}\n";

    static bool formatComplexNumberString(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr formatComplexNumberStringName = "formatComplexNumberString";
    static auto constexpr formatComplexNumberStringDesc = "If the current value is a simple value convertible to string, formats it when it has complex-number string form.\n"
        "Otherwise it is unchanged.\n"
        "A formatter is required. Values that are not simple or cannot convert to string fail the transformation.\n"
        "Valid forms include 1+1i and 1e-20-500i.\n"
        "Malformed numeric components may throw an exception.\n"
        "Precision is supported only for floating-point formatters.\n"
        "Example formatters: 04.2f, 5i, 06i, .2e, .2E\n"
        "Usage: |formatComplexNumberString <formatter> -> {string}";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_COMPLEX_HPP
