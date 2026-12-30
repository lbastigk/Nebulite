//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/Benchmark.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/General.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/Initializer.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/Json.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/RmlUi.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

Initializer::Initializer(ConstructorParams const& params) : DomainModule(params) {
    bindCategory("feature-test", "Functions for testing features in the GlobalSpace\n"
        "Usage: feature-test <category>\n");
    domain.initModule<Core::GlobalSpace, General>("Global Feature Test General Functions", settingsScope, domain);
    domain.initModule<Core::GlobalSpace, Json>("Global Feature Test JSON Functions", settingsScope, domain);
    domain.initModule<Core::GlobalSpace, RmlUi>("Global Feature Test RmlUi Functions", settingsScope, domain);
    domain.initModule<Core::GlobalSpace, SegmentedStringView>("Global Feature Test Segmented String View Functions", settingsScope, domain);
    domain.initModule<Core::GlobalSpace, Benchmark>("Global Feature Test Benchmark Functions", settingsScope, domain);
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
