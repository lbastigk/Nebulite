#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_PHYSICS_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_PHYSICS_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Data/Document/KeyGroup.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class GlobalSpace;
} // namespace Nebulite::Core

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace {
/**
 * @class Nebulite::Module::Domain::GlobalSpace::Physics
 * @brief The Physics DomainModule in the GlobalSpace,
 *        containing keys for global physics constants and settings.
 */
class Physics final : public Base::DomainModule<Core::GlobalSpace> {
public:
    [[nodiscard]] Constants::Event updateHook() override;
    void reinit() override {}

    /**
     * @brief Initializes the module, binding functions and variables.
     */
    explicit Physics(ConstructorParams const& params) : DomainModule(params) {
        setupConstants();
    }

    struct Key : Data::KeyGroup<"physics."> {
        // Global physics constants
        struct Global {
            // Ignore any naming conventions:
            // NOLINTBEGIN

            // Fundamental constants
            static auto constexpr G        = makeScoped("G");        // Gravitational constant (m^3 kg^-1 s^-2)
            static auto constexpr c        = makeScoped("c");        // Speed of light in vacuum (m/s)
            static auto constexpr h        = makeScoped("h");        // Planck constant (J·s)
            static auto constexpr hbar     = makeScoped("hbar");     // Reduced Planck constant (J·s)
            static auto constexpr kB       = makeScoped("kB");       // Boltzmann constant (J/K)

            // Electromagnetic constants
            static auto constexpr e        = makeScoped("e");        // Elementary charge (C)
            static auto constexpr epsilon0 = makeScoped("epsilon0"); // Vacuum permittivity (F/m)
            static auto constexpr mu0      = makeScoped("mu0");      // Vacuum permeability (N/A^2)
            static auto constexpr ke       = makeScoped("ke");       // Coulomb constant (N·m^2/C^2)

            // Particle masses
            static auto constexpr me       = makeScoped("me");       // Electron mass (kg)
            static auto constexpr mp       = makeScoped("mp");       // Proton mass (kg)
            static auto constexpr mn       = makeScoped("mn");       // Neutron mass (kg)

            // Thermodynamics / chemistry
            static auto constexpr NA       = makeScoped("NA");       // Avogadro constant (1/mol)
            static auto constexpr R        = makeScoped("R");        // Gas constant (J/mol·K)

            // Earth-related
            static auto constexpr g        = makeScoped("g");        // Standard gravity (m/s^2)

            // NOLINTEND
        };

        // Per-object physics properties
        struct Local {
            static auto constexpr m = makeScoped("mass"); // TODO: rename to physics.m here and in all JSON and nebs files
            static auto constexpr aX = makeScoped("aX"); // acceleration X
            static auto constexpr aY = makeScoped("aY"); // acceleration Y
            static auto constexpr vX = makeScoped("vX"); // velocity X
            static auto constexpr vY = makeScoped("vY"); // velocity Y
            static auto constexpr forceX = makeScoped("FX"); // force X
            static auto constexpr forceY = makeScoped("FY"); // force Y

            // Correction values
            struct Correction : KeyGroup<"physics.correction."> {
                static auto constexpr posX = makeScoped("posX"); // position correction X to resolve overlaps
                static auto constexpr posY = makeScoped("posY"); // position correction Y to resolve overlaps
                static auto constexpr vX = makeScoped("vX"); // velocity correction X to resolve collisions
                static auto constexpr vY = makeScoped("vY"); // velocity correction Y to resolve collisions
            };

            // More specialized, but still useful keys
            static auto constexpr lastCollisionTimeX = makeScoped("collision.time.lastX");
            static auto constexpr lastCollisionTimeY = makeScoped("collision.time.lastY");

            // Last X/Y Pos
            static auto constexpr lastPositionX = makeScoped("last.position.X");
            static auto constexpr lastPositionY = makeScoped("last.position.Y");
        };
    };

private:
    /**
     * @brief Sets physics constants in the GlobalSpace
     */
    void setupConstants() const ;
};
} // namespace Nebulite::Module::Domain::GlobalSpace
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_PHYSICS_HPP
