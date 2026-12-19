#ifndef NEBULITE_MODULE_TRANSFORMATION_STATISTICS_HPP
#define NEBULITE_MODULE_TRANSFORMATION_STATISTICS_HPP

//------------------------------------------
// Includes

// Standard library
#include <memory>

// Nebulite
#include "Nebulite/Module/Base/TransformationModule.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Data {
class JsonScope;
} // namespace Nebulite::Data

//------------------------------------------
namespace Nebulite::Module::Transformation {
/**
 * @class Nebulite::Module::Transformation::Statistics
 * @brief Statistical analysis transformations
 */
class Statistics final : public Base::TransformationModule {
public:
    explicit Statistics(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override ;

    //------------------------------------------
    // Available Transformations

    static bool sum(Data::JsonScope& jsonDoc);
    static auto constexpr sumName = "sum";
    static auto constexpr sumDesc = "Sums the elements of the array in the current JSON value.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Usage: |sum -> {number}\n";

    static bool product(Data::JsonScope& jsonDoc);
    static auto constexpr productName = "product";
    static auto constexpr productDesc = "Multiplies the elements of the array in the current JSON value.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Usage: |product -> {number}\n";

    static bool min(Data::JsonScope& jsonDoc);
    static auto constexpr minName = "min";
    static auto constexpr minDesc = "Finds the minimum value among the elements of the array in the current JSON value.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Usage: |min -> {number}\n";

    static bool max(Data::JsonScope& jsonDoc);
    static auto constexpr maxName = "max";
    static auto constexpr maxDesc = "Finds the maximum value among the elements of the array in the current JSON value.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Usage: |max -> {number}\n";

    static bool mean(Data::JsonScope& jsonDoc);
    static auto constexpr meanName1 = "mean";
    static auto constexpr meanName2 = "average";
    static auto constexpr meanDesc = "Calculates the mean of the elements of the array in the current JSON value.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Usage: |mean -> {number} (alias: |average)\n";

    static bool median(Data::JsonScope& jsonDoc);
    static auto constexpr medianName = "median";
    static auto constexpr medianDesc = "Calculates the median of the elements of the array in the current JSON value.\n"
        "For an even-sized array, the median is the average of the two middle values.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Usage: |median -> {number}\n";

    static bool medianLower(Data::JsonScope& jsonDoc);
    static auto constexpr medianLowerName = "medianLower";
    static auto constexpr medianLowerDesc = "Finds the lower median of the elements of the array in the current JSON value.\n"
        "For an even-sized array, this is the lower of the two middle values; otherwise it is the middle value.\n"
        "Input must be a non-empty array whose elements convert to double.\n"
        "Numeric strings and booleans are accepted.\n"
        "Usage: |medianLower -> {number}\n";

    static bool medianUpper(Data::JsonScope& jsonDoc);
    static auto constexpr medianUpperName = "medianUpper";
    static auto constexpr medianUpperDesc = "Finds the upper median of the elements of the array in the current JSON value.\n"
        "For an even-sized array, this is the upper of the two middle values; otherwise it is the middle value.\n"
        "Input must be a non-empty array whose elements convert to double.\n"
        "Numeric strings and booleans are accepted.\n"
        "Usage: |medianUpper -> {number}\n";

    static bool stddev(Data::JsonScope& jsonDoc);
    static auto constexpr stddevName = "stddev";
    static auto constexpr stddevDesc = "Calculates the standard deviation of the elements of the array in the current JSON value.\n"
        "Input must be a non-empty array. Elements are converted to double.\n"
        "Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.\n"
        "Calculates the population standard deviation (divides by the number of elements).\n"
        "Usage: |stddev -> {number}\n";

    static bool range(Data::JsonScope& jsonDoc);
    static auto constexpr rangeName = "range";
    static auto constexpr rangeDesc = "Calculates the range of the elements of the array in the current JSON value.\n"
        "The range is the maximum value minus the minimum value.\n"
        "Input must be a non-empty array whose elements convert to double.\n"
        "Numeric strings and booleans are accepted.\n"
        "Usage: |range -> {number}\n";

    static bool mode(Data::JsonScope& jsonDoc);
    static auto constexpr modeName = "mode";
    static auto constexpr modeDesc = "Finds the most frequent value in the array in the current JSON value.\n"
        "If multiple values are tied, the first value in the array is returned.\n"
        "Input must be a non-empty array whose elements convert to double.\n"
        "Numeric strings and booleans are accepted.\n"
        "Usage: |mode -> {number}\n";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_STATISTICS_HPP
