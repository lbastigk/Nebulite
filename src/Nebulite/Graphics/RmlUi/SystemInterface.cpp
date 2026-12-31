//------------------------------------------
// Includes

// Standard library
#include <utility>

// External
#include <RmlUi/Config/Config.h>
#include <RmlUi/Core/Log.h>
#include <SDL3/SDL_video.h>

// Nebulite
#include "Nebulite/Graphics/RmlUi/SystemInterface.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"

//------------------------------------------
namespace Nebulite::Graphics {

RmlSystemInterface::RmlSystemInterface(SDL_Window* w, Utility::Io::Capture& c) : capture(c) {
    SetWindow(w);
}

void RmlSystemInterface::disableLogging() {
    logEnabled = false;
}

void RmlSystemInterface::enableLogging() {
    logEnabled = true;
}

bool RmlSystemInterface::LogMessage(Rml::Log::Type const type, Rml::String const& message) {
    if (!logEnabled) return true;

    // Redirect RmlUi log messages to our capture system
    switch (type) {
    // Log
    case Rml::Log::LT_ALWAYS:
    case Rml::Log::LT_INFO:
    case Rml::Log::LT_DEBUG:
        capture.log.println(message);
        break;
    // Warning
    case Rml::Log::LT_WARNING:
        capture.warning.println(message);
        break;
    // Error
    case Rml::Log::LT_ERROR:
    case Rml::Log::LT_ASSERT:
        capture.error.println(message);
        break;
    // else
    case Rml::Log::LT_MAX:
    default:
        std::unreachable();
    }
    return true; // Continue execution
}

} // namespace Nebulite::Graphics
