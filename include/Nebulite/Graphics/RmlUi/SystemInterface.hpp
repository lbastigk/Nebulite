#ifndef NEBULITE_GRAPHICS_RMLUI_SYSTEMINTERFACE_HPP
#define NEBULITE_GRAPHICS_RMLUI_SYSTEMINTERFACE_HPP

//------------------------------------------
// Includes

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Log.h>
#include <RmlUi_Platform_SDL.h>
#include <SDL3/SDL_video.h>

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Graphics {
/**
 * @brief Custom interface to integrate RmlUis SDL SystemInterface with Nebulites capture system
 */
class RmlSystemInterface final : public SystemInterface_SDL {
public:
    RmlSystemInterface(SDL_Window* w, Utility::Io::Capture& c);

    void disableLogging();

    void enableLogging();

    /**
     * @brief Forward Rml Log messages to the provided capture
     * @param type The type of message
     * @param message The message to print
     * @return True to continue execution, false to break into the debugger.
     */
    bool LogMessage(Rml::Log::Type type, Rml::String const& message) override ;

private:
    Utility::Io::Capture& capture;
    bool logEnabled = true;
};
} // namespace Nebulite::Graphics
#endif // NEBULITE_GRAPHICS_RMLUI_SYSTEMINTERFACE_HPP
