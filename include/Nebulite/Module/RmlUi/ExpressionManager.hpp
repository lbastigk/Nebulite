#ifndef NEBULITE_MODULE_RMLUI_EXPRESSIONMANAGER_HPP
#define NEBULITE_MODULE_RMLUI_EXPRESSIONMANAGER_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Interaction/RmlUi/Directive/ExpressionEvaluation.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"

//------------------------------------------
namespace Nebulite::Module::RmlUi {
/**
 * @class ExpressionManager
 * @brief Forwards RmlUi updates and element destruction to the expression evaluation directive.
 */
class ExpressionManager final : public Base::RmlUiModule {
public:
    explicit ExpressionManager(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i);

    void update() override;

    void OnElementDestroy(Rml::Element* element) override;

private:
    Interaction::RmlUi::Directive::ExpressionEvaluation directive;
};
} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_EXPRESSIONMANAGER_HPP
