#ifndef NEBULITE_MODULE_TRANSFORMATION_RML_HPP
#define NEBULITE_MODULE_TRANSFORMATION_RML_HPP

//------------------------------------------
// Includes

// Standard library
#include <memory>

// Nebulite
#include "Nebulite/Module/Base/TransformationModule.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Transformation {
/**
 * @class Nebulite::Module::Transformation::Rml
 * @brief Converts RML strings and owning JSON node trees without creating UI elements.
 */
class Rml final : public Base::TransformationModule {
public:
    explicit Rml(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    static bool toJson(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr toJsonName = "rml toJson";
    static auto constexpr toJsonDesc = "Parses an RML string into an array of owning JSON nodes.\n"
        "Elements contain type, tagName, attributes, and children; text nodes contain type and text.\n"
        "Does not load documents or evaluate directives. Comments and XML declarations are omitted.\n"
        "Usage: |rml toJson -> {array of nodes}\n";

    static bool toRml(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc);
    static auto constexpr toRmlName = "rml toRml";
    static auto constexpr toRmlDesc = "Serializes a JSON node or node array into an RML string.\n"
        "Escapes text and attributes, preserves node order, and sorts attribute names.\n"
        "Returns markup without writing a file.\n"
        "Usage: |rml toRml -> {RML string}\n";
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_RML_HPP
