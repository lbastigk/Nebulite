#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_DEBUG_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_DEBUG_HPP

//------------------------------------------
// Includes

// Standard library
#include <fstream>
#include <memory>
#include <streambuf>
#include <string_view>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Data/Document/KeyGroup.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class GlobalSpace;
} // namespace Nebulite::Core

namespace Nebulite::Interaction {
class Context;
class ContextScope;
} // namespace Nebulite::Interaction

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace {
/**
 * @class Nebulite::Module::Domain::GlobalSpace::Debug
 * @brief DomainModule for debugging capabilities within the GlobalSpace.
 */
class Debug final : public Base::DomainModule<Core::GlobalSpace> {
public:
    [[nodiscard]] Constants::Event updateHook() override;
    void reinit() override {}

    //------------------------------------------
    // Available Functions

    [[nodiscard]] Constants::Event errorLog(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope);
    static auto constexpr errorLogName = "error-log";
    static auto constexpr errorLogDesc = "Activates or deactivates error logging to a file.\n"
        "Usage: error-log <on/off>\n"
        "\n"
        "- on:  Activates error logging to 'error.log' in the working directory.\n"
        "- off: Deactivates error logging, reverting to standard error output.\n"
        "Note: Ensure you have write permissions in the working directory when activating error logging.\n";

    // TODO: offer a per-domain clear option in Nebulite::Module::Domain::Common::Debug. This clears the global capture.
    //       perhaps naming them clear-all and clear respectively?
    [[nodiscard]] static Constants::Event clearConsole(Utility::Args::SegmentedStringView const& args);
    static auto constexpr clearConsoleName = "clear";
    static auto constexpr clearConsoleDesc = "Clears the console screen.\n"
        "Usage: clear\n"
        "\n"
        "Note: This function attempts to clear the console screen using system-specific commands.\n"
        "      It may not work in all environments or IDEs.\n";

    [[nodiscard]] Constants::Event logGlobal(int argc, char const** argv) const ;
    static auto constexpr logGlobalName = "log global";
    static auto constexpr logGlobalDesc = "Logs the global document to a file.\n"
        "Usage: log global [<filenames>...]\n"
        "\n"
        "- <filenames>: Optional. One or more filenames to log the global document to.\n"
        "               If no filenames are provided, defaults to 'global.log.jsonc'.\n";

    [[nodiscard]] Constants::Event logState(int argc, char const** argv) const ;
    static auto constexpr logStateName = "log state";
    static auto constexpr logStateDesc = "Logs the current state of the renderer to a file.\n"
        "Usage: log state [<filenames>...]\n"
        "\n"
        "- <filenames>: Optional. One or more filenames to log the renderer state to.\n"
        "               If no filenames are provided, defaults to 'state.log.jsonc'.\n";

    [[noreturn]] static Constants::Event crash(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope);
    static auto constexpr crashName = "crash";
    static auto constexpr crashDesc = "Crashes the program, useful for checking if the testing suite can catch crashes.\n"
        "Usage: crash [<type>]\n"
        "\n"
        "- <type>: Optional. The type of crash to induce. Options are:\n"
        "    - segfault   : Causes a segmentation fault (default)\n"
        "    - abort      : Calls std::abort()\n"
        "    - terminate  : Calls std::terminate()\n"
        "An unknown type defaults to a segmentation fault. If its signal handler returns, the program aborts.\n";

    [[nodiscard]] static Constants::Event waitForInput(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope);
    static auto constexpr waitForInputName = "input-wait";
    static auto constexpr waitForInputDesc = "Waits for user input before continuing.\n"
        "Usage: input-wait [prompt]\n"
        "\n"
        "Note: This function pauses execution until the user presses Enter\n";

    [[nodiscard]] Constants::Event standardFileRenderObject(Utility::Args::SegmentedStringView const& args) const ;
    static auto constexpr standardFileRenderObjectName = "standard-file render-object";
    static auto constexpr standardFileRenderObjectDesc = "Logs a standard render object to a file: ./Resources/Renderobjects/standard.jsonc.\n"
        "Usage: standard-file render-object\n"
        "\n"
        "Note: This function creates or overwrites the file 'standard.jsonc' in the './Resources/Renderobjects/' directory.\n";

    [[nodiscard]] static Constants::Event listExpressionFunctions(Utility::Args::SegmentedStringView const& args);
    static auto constexpr listExpressionFunctionsName = "expression-help";
    static auto constexpr listExpressionFunctionsDesc = "Lists all available expression functions with their descriptions.\n"
        "Usage: expression-help\n"
        "\n"
        "Note: This function provides a comprehensive list of all functions that can be used within expressions, along with their usage and descriptions.\n";

    //------------------------------------------
    // Categories

    static auto constexpr logName = "log";
    static auto constexpr logDesc = "Functions for logging various states and documents to files.";

    static auto constexpr standardFileName = "standard-file";
    static auto constexpr standardFileDesc = "Functions for generating standard files for common resources.";

    //------------------------------------------
    // Setup

    /**
     * @brief Initializes the module, binding functions and variables. 
     */
    explicit Debug(ConstructorParams const& params) : DomainModule(params) {
        //------------------------------------------
        // Setup key information in the global document
        setupPlatformInfo();
        setupDebugInfo();

        //------------------------------------------
        // Binding functions to the FuncTree
        bindFunction(&Debug::errorLog, errorLogName, errorLogDesc);
        bindFunction(&Debug::clearConsole, clearConsoleName, clearConsoleDesc);
        bindFunction(&Debug::crash, crashName, crashDesc);
        bindFunction(&Debug::waitForInput, waitForInputName, waitForInputDesc);
        bindFunction(&Debug::listExpressionFunctions, listExpressionFunctionsName, listExpressionFunctionsDesc);

        bindCategory(logName, logDesc);
        bindFunction(&Debug::logGlobal, logGlobalName, logGlobalDesc);
        bindFunction(&Debug::logState, logStateName, logStateDesc);

        bindCategory(standardFileName, standardFileDesc);
        bindFunction(&Debug::standardFileRenderObject, standardFileRenderObjectName, standardFileRenderObjectDesc);

        // Add routines
        addRoutines();
    }

    struct Key : Data::KeyGroup<""> { // Needs full access to create imgui debug window with full scope viewer
        // However, the keys we use are all stored in "debug.":

        static auto constexpr platform = makeScoped("debug.platform");
        static auto constexpr buildType = makeScoped("debug.buildType");
        static auto constexpr memoryVirtualMegaBytes = makeScoped("debug.memory.virtualMegaBytes");
        static auto constexpr memoryResidentMegaBytes = makeScoped("debug.memory.residentMegaBytes");

        static auto constexpr workerInvokeUsed = makeScoped("debug.worker.invoke.used");
        static auto constexpr workerInvokeMax = makeScoped("debug.worker.invoke.max");

        static auto constexpr workerRendererUsed = makeScoped("debug.worker.renderer.used");
        static auto constexpr workerRendererMax = makeScoped("debug.worker.renderer.max");

        static auto constexpr workerTotalUsed = makeScoped("debug.worker.total.used");
        static auto constexpr workerTotalMax = makeScoped("debug.worker.total.max");
    };

private:
    std::streambuf* originalCerrBuf = nullptr;
    std::unique_ptr<std::ofstream> errorFile;

    // Current status of error logging
    // false : logging to cerr
    // true  : logging to file
    bool errorLogStatus = false;

    /**
     * @brief Sets up platform information in the global document.
     */
    void setupPlatformInfo() const ;

    /**
     * @brief Sets up debug information in the global document.
     */
    void setupDebugInfo() const ;

    void addRoutines();
};
} // namespace Nebulite::Module::Domain::GlobalSpace
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_DEBUG_HPP
