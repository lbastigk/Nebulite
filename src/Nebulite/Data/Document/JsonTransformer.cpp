//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <memory>
#include <string_view>
#include <vector>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/JsonTransformer.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

// Nebulite: Transformation modules
#include "Nebulite/Module/Transformation/Arithmetic.hpp"
#include "Nebulite/Module/Transformation/Array.hpp"
#include "Nebulite/Module/Transformation/Assertions.hpp"
#include "Nebulite/Module/Transformation/Boolean.hpp"
#include "Nebulite/Module/Transformation/Casting.hpp"
#include "Nebulite/Module/Transformation/Collection.hpp"
#include "Nebulite/Module/Transformation/Compare.hpp"
#include "Nebulite/Module/Transformation/Complex.hpp"
#include "Nebulite/Module/Transformation/Debug.hpp"
#include "Nebulite/Module/Transformation/Domain.hpp"
#include "Nebulite/Module/Transformation/FFT.hpp"
#include "Nebulite/Module/Transformation/Filter.hpp"
#include "Nebulite/Module/Transformation/General.hpp"
#include "Nebulite/Module/Transformation/Generate.hpp"
#include "Nebulite/Module/Transformation/Requirements.hpp"
#include "Nebulite/Module/Transformation/Rml.hpp"
#include "Nebulite/Module/Transformation/Sort.hpp"
#include "Nebulite/Module/Transformation/Statistics.hpp"
#include "Nebulite/Module/Transformation/String.hpp"
#include "Nebulite/Module/Transformation/Types.hpp"

//------------------------------------------
namespace Nebulite::Data {

JsonTransformer::JsonTransformer() {
    transformationFuncTree = std::make_shared<Utility::Args::FuncTree<bool, JsonScope&>>(
        "JSON rvalue transformation FuncTree",
        true,
        false,
        Global::capture()
    );

    //------------------------------------------
    // Initialize modules
    initModule<Module::Transformation::Arithmetic>();
    initModule<Module::Transformation::Array>();
    initModule<Module::Transformation::Assertions>();
    initModule<Module::Transformation::Boolean>();
    initModule<Module::Transformation::Casting>();
    initModule<Module::Transformation::Collection>();
    initModule<Module::Transformation::Compare>();
    initModule<Module::Transformation::Complex>();
    initModule<Module::Transformation::Debug>();
    initModule<Module::Transformation::Domain>();
    initModule<Module::Transformation::Fft>();
    initModule<Module::Transformation::Filter>();
    initModule<Module::Transformation::General>();
    initModule<Module::Transformation::Generate>();
    initModule<Module::Transformation::Requirements>();
    initModule<Module::Transformation::Rml>();
    initModule<Module::Transformation::Sort>();
    initModule<Module::Transformation::Statistics>();
    initModule<Module::Transformation::String>();
    initModule<Module::Transformation::Types>();

    //------------------------------------------
    // Bind all transformations
    for (auto const& module : modules) {
        module->bindTransformations();
    }
}

JsonTransformer& JsonTransformer::instance() {
    static JsonTransformer instance;
    return instance;
}

// SPAN

bool JsonTransformer::parse(Utility::Args::SegmentedStringView const& transformationList, JsonScope& jsonDoc) const {
    if (transformationList.empty()) [[unlikely]] {
        return false;
    }
    std::vector<std::string_view> argsView = {__FUNCTION__};
    argsView.reserve(4);
    return std::ranges::all_of(transformationList, [&](std::string_view const transformation) {
        argsView.resize(1); // Remove any existing args from last parse loop
        return transformationFuncTree->parseWithPrefix(argsView, transformation, jsonDoc);
    });
}

bool JsonTransformer::parse(Utility::Args::SegmentedStringView const& transformationList, Json& jsonDoc) const {
    auto& scope = jsonDoc.fullScope();
    return parse(transformationList, scope);
}

// Single

bool JsonTransformer::parseSingleTransformation(Utility::Args::SegmentedStringView const& args, JsonScope& jsonDoc) const {
    return transformationFuncTree->parse(args, jsonDoc);
}

} // namespace Nebulite::Data
