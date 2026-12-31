#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_RMLUI_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_RMLUI_HPP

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
/**
 * @class RmlUi
 * @brief Provides feature tests for RmlUi.
 */
class RmlUi final : public Base::DomainModule<Core::GlobalSpace> {
public:
    [[nodiscard]] Constants::Event contextCleanup() const;
    static auto constexpr contextCleanupName = "feature-test rmlui context-cleanup";
    static auto constexpr contextCleanupDesc = "Tests RmlUi context fallback when a domain is removed.\n"
        "Usage: feature-test rmlui context-cleanup\n";

    explicit RmlUi(ConstructorParams const& params) : DomainModule(params) {
        bindCategory("feature-test rmlui", "Functions for testing RmlUi.\n");
        bindFunction(&RmlUi::contextCleanup, contextCleanupName, contextCleanupDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_RMLUI_HPP
