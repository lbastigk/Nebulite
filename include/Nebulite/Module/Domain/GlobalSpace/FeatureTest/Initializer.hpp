#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_INITIALIZER_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_INITIALIZER_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Module/Base/DomainModule.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class GlobalSpace;
} // namespace Nebulite::Core

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {
/**
 * @brief Registers the feature-test modules with the global domain.
 */
class Initializer final : public Base::DomainModule<Core::GlobalSpace> {
public:
    explicit Initializer(ConstructorParams const& params);
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_INITIALIZER_HPP
