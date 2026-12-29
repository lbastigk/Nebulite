#ifndef NEBULITE_MODULE_RMLUI_CONDITIONAL_HPP
#define NEBULITE_MODULE_RMLUI_CONDITIONAL_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Interaction/RmlUi/Directive/Conditional.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
} // namespace Rml

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Module::RmlUi {
/**
 * @class Conditional
 * @brief Adds the conditional "if"-attribute to elements
 * @details Compared to data-if, this offers a more lightweight and direct integration into nebulites data system.
 */
class Conditional final : public Base::RmlUiModule {
public:
    explicit Conditional(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i);

    void update() override ;

    void OnElementCreate(Rml::Element* element) override ;

    void OnElementDestroy(Rml::Element* element) override ;

private:
    Interaction::RmlUi::Directive::Conditional directive;
};
} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_CONDITIONAL_HPP
