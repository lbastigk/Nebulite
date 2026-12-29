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
};

} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_EVENTBRIDGE_HPP
