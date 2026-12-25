//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// External
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <SDL3_image/SDL_image.h>
#include <stb_image_write.h>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/RenderObject.hpp"
#include "Nebulite/Core/Renderer.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"
#include "Nebulite/Module/Domain/Renderer/General.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Io/FileManagement.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::Renderer {

//------------------------------------------
// Update

Constants::Event General::updateHook() {
    // Add Domain-specific updates here!
    // General rule:
    // This is used to update all variables/states that are INTERNAL ONLY
    return Constants::Event::success;
}

//------------------------------------------
// Domain-Bound Functions

Constants::Event General::envLoad(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() < 2) {
        // no name provided, load empty env
        domain.deserialize("{}");
        return Constants::Event::success;
    }
    auto const fileName = args.recombineSubspan(1);
    if (!Utility::Io::FileManagement::fileExists(fileName)) {
        domain.capture.error.println("File ", fileName, " does not exist! Loading an empty environment.");
        domain.deserialize("{}");
        return Constants::Event::warning;
    }
    domain.deserialize(fileName);
    return Constants::Event::success;
}

Constants::Event General::envDeload() const {
    domain.purgeObjects();
    domain.purgeTextures();
    return Constants::Event::success;
}

Constants::Event General::spawn(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() > 1) {
        // Using all args, allowing for whitespaces in the link and in the following functioncalls:
        // e.g.: spawn Planets/sun.jsonc|set text.str This is a sun
        std::string const linkOrObject = args.recombineSubspan(1);

        // Create object with link to globalspace
        auto ro = std::make_unique<Core::RenderObject>(domain.capture);
        ro->deserialize(linkOrObject);

        // Append to renderer.
        // Renderer manages the RenderObjects lifetime
        domain.append(std::move(ro));
    } else {
        domain.capture.error.println("No RenderObject name provided!");
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    return Constants::Event::success;
}

Constants::Event General::setResolution(int const argc, char const** argv) const {
    int w = 1000;
    int h = 1000;
    std::uint8_t scalar = 1;
    if (argc > 1) {
        w = std::stoi(argv[1]);
    }
    if (argc > 2) {
        h = std::stoi(argv[2]);
    }
    if (argc > 3) {
        if (int const signedScalar = std::stoi(argv[3]); signedScalar > 0) {
            scalar = static_cast<uint8_t>(signedScalar);
        } else {
            scalar = 1;
        }
    }
    domain.changeWindowSize(w, h, scalar);
    return Constants::Event::success;
}

Constants::Event General::setFps(int const argc, char const** argv) const {
    // Standard value for no argument
    std::uint16_t fps = 60;
    if (argc == 2) {
        int const fpsSigned = std::stoi(argv[1]);
        fps = static_cast<uint16_t>(fpsSigned);

        // Constrain fps to reasonable values
        if (fpsSigned < 1) {
            fps = 1;
        }
        if (fpsSigned > 10000) {
            fps = 10000;
        }
    }
    domain.setTargetFps(fps);
    return Constants::Event::success;
}

Constants::Event General::showFps(int const argc, char const** argv) const {
    if (argc < 2) {
        domain.toggleFps(true);
    } else {
        if (!strcmp(argv[1], "on")) {
            domain.toggleFps(true);
        } else if (!strcmp(argv[1], "off")) {
            domain.toggleFps(false);
        } else {
            // unknown arg
            return Constants::StandardCapture::Warning::Functional::unknownArg(domain.capture);
        }
    }
    return Constants::Event::success;
}

Constants::Event General::camMove(int const argc, char const** argv) const {
    if (argc < 3) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (argc > 3) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    int const dx = std::stoi(argv[1]);
    int const dy = std::stoi(argv[2]);
    domain.moveCam(dx, dy);
    return Constants::Event::success;
}

Constants::Event General::camSet(int const argc, char const** argv) const {
    if (argc == 3) {
        int const x = std::stoi(argv[1]);
        int const y = std::stoi(argv[2]);
        domain.setCam(x, y);
        return Constants::Event::success;
    }
    if (argc == 4) {
        if (!strcmp(argv[3], "c")) {
            int const x = std::stoi(argv[1]);
            int const y = std::stoi(argv[2]);
            domain.setCam(x, y, true);
            return Constants::Event::success;
        }
        // unknown arg
        return Constants::StandardCapture::Warning::Functional::unknownArg(domain.capture);
    }
    if (argc > 4) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }
    return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
}

Constants::Event General::snapshot(int const argc, char const** argv) const {
    if (argc > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    static std::string fileName;
    fileName = argc == 2 ? argv[1] : "./Resources/Snapshots/snapshot.png";
    auto const snapshotFunction = [&] {
        // Get current window/render target size
        auto* const window = domain.getSdlWindow();
        auto* const renderer = domain.getSdlRenderer();
        int width = 0;
        int height = 0;
        if (window) {
            // Normal windowed mode
            SDL_GetWindowSize(window, &width, &height);
        } else {
            // Headless mode - get renderer output size
            SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
        }

        // Create surface to capture pixels
        SDL_Rect const fullScreenRect = {.x=0, .y=0, .w=width, .h=height};
        auto* const surface = SDL_RenderReadPixels(renderer, &fullScreenRect);
        if (!surface) {
            domain.capture.error.println("Failed to read pixels for snapshot: ", SDL_GetError());
            SDL_DestroySurface(surface);
            return;
        }

        // Create directory if it doesn't exist
        std::string directory = fileName.substr(0, fileName.find_last_of("/\\"));

        // Edge case: check if link contains no directory:
        if (fileName.find_last_of("/\\") == std::string::npos) {
            directory = "./Resources/Snapshots";
            fileName = directory + "/" + fileName;
        }

        if (!directory.empty()) {
            // Create directory using C++17 filesystem
            try {
                std::filesystem::create_directories(directory);
            } catch (std::exception const& e) {
                domain.capture.error.println("Warning: Could not create directory ", directory, ": ", e.what());
                // Continue anyway - maybe directory already exists
            }
        }

        // Save surface as PNG
        if (int const result = IMG_SavePNG(surface, fileName.c_str()); result != 0 && SDL_GetError()[0] != '\0') {
            domain.capture.error.println("Failed to save snapshot!");
            return;
        }

        // Cleanup
        SDL_DestroySurface(surface);
    };
    domain.addPostRenderCallback(snapshotFunction);
    return Constants::Event::success;
}

namespace {

auto constexpr base64Chars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

std::string base64Encode(std::uint8_t const* data, std::size_t const len) {
    std::string out;
    // NOLINTNEXTLINE
    out.reserve(((len + 2) / 3) * 4);

    std::uint64_t val = 0;
    int valB = -6;
    for (std::size_t i = 0; i < len; i++) {
        val = (val << 8U) + data[i];
        valB += 8;
        while (valB >= 0) {
            // NOLINTNEXTLINE
            out.push_back(base64Chars[(val >> valB) & 0x3F]);
            valB -= 6;
        }
    }

    // NOLINTNEXTLINE
    if (valB > -6) out.push_back(base64Chars[((val << 8) >> (valB + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');

    return out;
}
} // namespace

namespace {
// Memory buffer struct for stb callback
struct JpegMemory {
    std::vector<uint8_t> data;
};

// stb callback: append to vector

void writeJpegCallback(void* context, void* data, int const size) {
    auto* buf = static_cast<JpegMemory*>(context);
    auto* bytes = static_cast<uint8_t*>(data);
    buf->data.insert(buf->data.end(), bytes, bytes + size);
}
} // namespace

// TODO: black bars on the top and right in headless mode!
Constants::Event General::dumpView() const {
    domain.addPostRenderCallback([&] -> void {
        Data::Json view;

        // Get current window/render target size
        auto* const window = domain.getSdlWindow();
        auto* const renderer = domain.getSdlRenderer();
        int width = 0;
        int height = 0;
        if (window) {
            // Normal windowed mode
            SDL_GetWindowSize(window, &width, &height);
        } else {
            // Headless mode - get renderer output size
            SDL_GetCurrentRenderOutputSize(renderer, &width, &height);
        }

        // Create surface to capture pixels
        SDL_Rect const fullScreenRect = {.x=0, .y=0, .w=width, .h=height};

        // Read pixels into an SDL_Surface
        SDL_Surface* surface = SDL_RenderReadPixels(renderer, &fullScreenRect);
        if (!surface) {
            view.set("type", "error");
            view.set("message", SDL_GetError());
            domain.capture.log.println(view.serialize());
            return;
        }
        auto const pitch = static_cast<size_t>(surface->pitch);
        std::uint8_t const* pixels = static_cast<uint8_t*>(surface->pixels);

        // Using stb_image to convert to jpeg
        JpegMemory jpegBuffer;
        int constexpr jpegQuality = 80; // 0-100
        stbi_write_jpg_to_func(writeJpegCallback, &jpegBuffer,
           width,
           height,
           4,       // channels (RGBA)
           pixels,  // pixel data from SDL_Surface
           jpegQuality
        );

        // Convert data to Base64
        std::string const encoded = base64Encode(jpegBuffer.data.data(), jpegBuffer.data.size());
        SDL_DestroySurface(surface);

        // Set values
        view.set("type","frame");
        view.set("width", width);
        view.set("height", height);
        view.set("format", "jpeg");
        view.set("pitch", pitch);
        view.set("encoding", "base64");
        view.set("data", encoded);

        // Instead of logging this info to the usual capture, we send it directly to cout.
        // Otherwise, this will clog up the domain viewer and make rendering super slow
        //domain.capture.log.println(view.serialize("", Data::RjDirectAccess::SerializationType::compact));
        std::cout << view.serialize("", Data::RjDirectAccess::SerializationType::compact) << '\n';
    });
    return Constants::Event::success;
}

General::General(ConstructorParams const& params) : DomainModule(params) {
    bindFunction(&General::spawn, spawnName, spawnDesc);
    bindFunction(&General::setResolution, setResolutionName, setResolutionDesc);
    bindFunction(&General::setFps, setFpsName, setFpsDesc);
    bindFunction(&General::showFps, showFpsName, showFpsDesc);
    bindFunction(&General::snapshot, snapshotName, snapshotDesc);
    bindFunction(&General::dumpView, dumpViewName, dumpViewDesc);

    bindCategory(camName, camDesc);
    bindFunction(&General::camMove, camMoveName, camMoveDesc);
    bindFunction(&General::camSet, camSetName, camSetDesc);

    // TODO: move to env domainModule
    bindCategory(envName, envDesc);
    bindFunction(&General::envLoad, envLoadName, envLoadDesc);
    bindFunction(&General::envDeload, envDeloadName, envDeloadDesc);
}

} // namespace Nebulite::Module::Domain::Renderer
