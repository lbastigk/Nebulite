#ifndef NEBULITE_MODULE_RMLUI_EVENTBRIDGE_HPP
#define NEBULITE_MODULE_RMLUI_EVENTBRIDGE_HPP

//------------------------------------------
// Includes

// External
#include <SDL3/SDL_events.h>

// Nebulite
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
class EventBridge final : public Base::RmlUiModule {
public:
    explicit EventBridge(Utility::Io::Capture& c, Graphics::RmlUi::Interface& i);

    void update() override ;

    void processRmlUiEvent(SDL_Event const& event, int keyModifiers, Rml::Element* focusElement) override ;

    void OnElementDestroy(Rml::Element* element) override ;

    /**
     * @brief Checks whether an element has an action attribute for a registered trigger.
     * @param element Non-null element to inspect.
     * @return True if any registered trigger has a supported attribute on the element.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element* element);
};

} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_EVENTBRIDGE_HPP
