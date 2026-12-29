#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_GENERAL_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_GENERAL_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class GlobalSpace;
} // namespace Nebulite::Core

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {
class General final : public Base::DomainModule<Core::GlobalSpace> {
public:
    [[nodiscard]] Constants::Event testFuncTree() const;
    static auto constexpr testFuncTreeName = "feature-test general functree";
    static auto constexpr testFuncTreeDesc = "Builds a funcTree with extra arguments and tests it\n"
        "Usage: feature-test general functree\n";

    [[nodiscard]] Constants::Event selfOtherGlobalEvaluation() const;
    static auto constexpr selfOtherGlobalEvaluationName = "feature-test general context-evaluation";
    static auto constexpr selfOtherGlobalEvaluationDesc = "Tests evaluation of self and other global variable access in one expression\n"
        "Usage: feature-test general context-evaluation\n";

    [[nodiscard]] static Constants::Event stringTransformationArguments();
    static auto constexpr stringTransformationArgumentsName = "feature-test general string-transformation-arguments";
    static auto constexpr stringTransformationArgumentsDesc = "Tests string transformations with explicitly empty argument segments.\n"
        "Usage: feature-test general string-transformation-arguments\n";

    [[nodiscard]] static Constants::Event expressionNestedErrors();
    static auto constexpr expressionNestedErrorsName = "feature-test general expression-nested-errors";
    static auto constexpr expressionNestedErrorsDesc = "Tests nested numeric expression error propagation.\n"
        "Usage: feature-test general expression-nested-errors\n";

    explicit General(ConstructorParams const& params) : DomainModule(params) {
        bindCategory("feature-test general", "General feature-test functions.\n");
        bindFunction(&General::testFuncTree, testFuncTreeName, testFuncTreeDesc);
        bindFunction(&General::selfOtherGlobalEvaluation, selfOtherGlobalEvaluationName, selfOtherGlobalEvaluationDesc);
        bindFunction(&General::stringTransformationArguments, stringTransformationArgumentsName, stringTransformationArgumentsDesc);
        bindFunction(&General::expressionNestedErrors, expressionNestedErrorsName, expressionNestedErrorsDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_GENERAL_HPP
