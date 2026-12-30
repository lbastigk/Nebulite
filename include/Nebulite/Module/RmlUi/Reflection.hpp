#ifndef NEBULITE_MODULE_RMLUI_REFLECTION_HPP
#define NEBULITE_MODULE_RMLUI_REFLECTION_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Interaction/RmlUi/Directive/Reflection.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

//------------------------------------------
namespace Nebulite::Module::RmlUi {
/**
 * @class Reflection
 * @brief Forwards RmlUi callbacks to the reflection directive.
 */
class Reflection final : public Base::RmlUiModule {
public:
    explicit Reflection(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i);

    void update() override;

    void beforeContextUpdate() override;

    void afterContextUpdate() override;

    void OnElementCreate(Rml::Element* element) override;

    void OnElementDestroy(Rml::Element* element) override;

    void OnDocumentLoad(Rml::ElementDocument* document) override;

    void OnDocumentUnload(Rml::ElementDocument* document) override;

private:
    Interaction::RmlUi::Directive::Reflection directive;
};
} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_REFLECTION_HPP
