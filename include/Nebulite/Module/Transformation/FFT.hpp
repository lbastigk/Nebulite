#ifndef NEBULITE_MODULE_TRANSFORMATION_FFT_HPP
#define NEBULITE_MODULE_TRANSFORMATION_FFT_HPP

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
 * @class Nebulite::Module::Transformation::Fft
 * @brief Various FFT transformations
 */
class Fft final : public Base::TransformationModule {
public:
    explicit Fft(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    //------------------------------------------
    // Available Transformations

    [[nodiscard]] static bool applyFft(Data::JsonScope& jsonDoc);
    static auto constexpr applyFftName = "fft";
    static auto constexpr applyFftDesc = "Replaces the current JSON array with its FFT as an array of complex values.\n"
        "Each element is converted to double.\n"
        "Numeric strings and booleans are convertible. An empty array remains empty.\n"
        "Usage: |fft -> {complex-array}\n";

    [[nodiscard]] static bool applyIfft(Data::JsonScope& jsonDoc);
    static auto constexpr applyIfftName = "ifft";
    static auto constexpr applyIfftDesc = "Replaces the current JSON array with its inverse FFT.\n"
        "Array elements may be real values or complex objects with real and imaginary components, in any mix.\n"
        "Usage: |ifft -> {array}\n";

    [[nodiscard]] static bool applyTransferFunctionFrequencyDomain(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr applyTransferFunctionName = "applyTfDomainF";
    static auto constexpr applyTransferFunctionDesc = "Applies a frequency-domain transfer function to the current JSON array, whose elements are converted to double.\n"
        "Usage: |applyTfDomainF --num <numerator-coefficients...> --den <denominator-coefficients...> -> {array}\n"
        "Numerator and denominator coefficients are supplied as named arguments, from highest to lowest order.\n"
        "Repeated --num and --den groups concatenate their coefficients in input order.\n"
        "Example coefficients: 4 -1 0 1 -> 4z^-3 - z^-2 + 1\n";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_FFT_HPP
