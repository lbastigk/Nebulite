#ifndef NEBULITE_MODULE_TRANSFORMATION_FILTER_HPP
#define NEBULITE_MODULE_TRANSFORMATION_FILTER_HPP

//------------------------------------------
// Includes

// Standard library
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Nebulite
#include "Nebulite/Data/Document/ScopedKey.hpp"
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

class Filter final : public Base::TransformationModule {
public:
    explicit Filter(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override ;

    //------------------------------------------
    // Available Transformations

    static bool filterRegex(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr filterRegexName = "filterRegex";
    static auto constexpr filterRegexDesc = "Filters members of the current JSON array/object by full-string regular-expression match against member names.\n"
        "For arrays, the member names are the indices as strings: [0], [1], [2], ...\n"
        "Matched values and the input collection type are preserved. Wrap the pattern in {!...} to avoid conflicts with the pipe character.\n"
        "Usage: |filterRegex {!<pattern>} -> {filtered JSON}\n"
        "       |filterRegex <pattern>    -> {filtered JSON}\n";

    static bool filterGlob(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr filterGlobName = "filterGlob";
    static auto constexpr filterGlobDesc = "Filters members of the current JSON array/object by glob pattern against member names.\n"
        "For arrays, the member names are the indices as strings: [0], [1], [2], ...\n"
        "Matched values and the input collection type are preserved.\n"
        "Usage: |filterGlob <pattern> -> {filtered JSON}\n";

    static bool filterRegexValue(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr filterRegexValueName = "filterRegexValue";
    static auto constexpr filterRegexValueDesc = "Filters the current JSON array by full-string regular-expression match against each element converted to string.\n"
        "Non-convertible elements are omitted.\n"
        "Retained elements are stored as strings. Invalid patterns fail.\n"
        "Usage: |filterRegexValue {!<pattern>} -> {filtered string array}\n"
        "       |filterRegexValue <pattern>    -> {filtered string array}\n";

    static bool filterGlobValue(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr filterGlobValueName = "filterGlobValue";
    static auto constexpr filterGlobValueDesc = "Filters the current JSON array by glob pattern against each element converted to string.\n"
        "Non-convertible elements are omitted.\n"
        "Retained elements are stored as strings.\n"
        "Usage: |filterGlobValue <pattern> -> {filtered string array}\n";

    static bool filterNulls(Data::JsonScope& jsonDoc);
    static auto constexpr filterOutNullsName = "filterNulls";
    static auto constexpr filterOutNullsDesc = "Recursively removes null members and nested objects or arrays that become empty.\n"
        "Usage: |filterNulls -> {filtered json}\n";

    static bool filterCustom(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr filterCustomName = "filterCustom";
    static auto constexpr filterCustomDesc = "Filters values in the current JSON array based on a custom filter expression\n"
        "Evaluates the expression for each element with self, other, and global referring to that element.\n"
        "False results are removed.\n"
        "Provide a filter expression without the evaluation key '$'.\n"
        "For example: ( gt({self:|length}, 3) )\n"
        "Usage: |filterCustom <expression> -> {filtered array}\n";

private:
    /**
     * @brief Custom JSON sort function
     * @param jsonDoc The scope to sort. Must be an array at scope root!
     * @param filter The filter function to use
     */
    static void arrayFilter(Data::JsonScope& jsonDoc, std::function<bool(Data::JsonScope&)> const& filter);

    /**
     * @brief List all member values of a JsonScope that are convertible to strings
     * @param jsonDoc The scope to list values from
     * @param rootKey The key of the scope to list values from. Must be an array
     * @return A vector of optional strings, where each element corresponds to a member value.
     */
    static std::vector<std::string> listMemberValues(Data::JsonScope const& jsonDoc, Data::ScopedKeyView const& rootKey);
};

} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_FILTER_HPP
