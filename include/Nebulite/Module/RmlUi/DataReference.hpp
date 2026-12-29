#ifndef NEBULITE_MODULE_RMLUI_DATAREFERENCE_HPP
#define NEBULITE_MODULE_RMLUI_DATAREFERENCE_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Interaction/RmlUi/Directive/DataReference.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {
/**
 * @class DataReference
 * @brief Forwards RmlUi callbacks to the data reference directive.
 */
class DataReference final : public Base::RmlUiModule {
public:
    explicit DataReference(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i);

    void update() override;

    void OnElementCreate(Rml::Element* element) override;

    void OnElementDestroy(Rml::Element* element) override;

private:
    Interaction::RmlUi::Directive::DataReference directive;
};
} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_DATAREFERENCE_HPP
