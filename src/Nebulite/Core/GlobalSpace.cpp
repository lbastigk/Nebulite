//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint> // NOLINT
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// External
#include <SDL3/SDL_render.h>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Core/Renderer.hpp"
#include "Nebulite/Data/Document/DocumentCache.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Interaction/Rules/Listener.hpp"
#include "Nebulite/Interaction/Rules/Ruleset.hpp"
#include "Nebulite/Module/Domain/Common/Debug.hpp"
#include "Nebulite/Module/Domain/Common/General.hpp"
#include "Nebulite/Module/Domain/Common/Tasks.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/Floating/Random.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/Settings.hpp"
#include "Nebulite/Module/Domain/Initializer.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/ScopeAccessor.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Core {

GlobalSpace::GlobalSpace(std::string const& name) :
    Domain(
        "GlobalSpace",
        Global::shareScope(ScopeAccessor::Full(), "")
    ),
    renderer(
        Global::shareScope(ScopeAccessor::Full(), "renderer"),
        &commandLineVariables.headless,
        capture
    ),
    globalValues(Global::shareScope(ScopeAccessor::Full(), "")),
    globalValuesCopy(globalValues.copy())
{
    //------------------------------------------
    // Ensure GlobalSpace id is zero
    if (getId() != 0) {
        throw std::runtime_error("GlobalSpace must have an id of zero! Current id: " + std::to_string(getId()) + ". This means another Domain is initialized before GlobalSpace. Please fix.");
    }

    //------------------------------------------
    // Initialize floating DomainModules
    floatingDomainModule.rng = createModule<GlobalSpace, Module::Domain::GlobalSpace::Random>(
        "RNG",
        Global::settings(),
        *this,
        getFuncTree()
    );

    //------------------------------------------
    // There should only be one GlobalSpace
    static bool globalSpaceExists = false;
    if (globalSpaceExists) {
        throw std::runtime_error("GlobalSpace instance already exists! Only one instance is allowed.");
    }
    globalSpaceExists = true;

    //------------------------------------------
    // General Variables
    names.binary = name;
    names.state = "";
}

void GlobalSpace::initialize() {
    //------------------------------------------
    // Domain-Related

    // Inherit functions from child objects
    inherit(&renderer);

    // Initialize DomainModules
    Module::Domain::Initializer::initGlobalSpace(this);

    //------------------------------------------
    // Update

    // Cannot be done here directly, as GlobalSpace::update() requires command line arguments to be parsed first!

    // Note: DO NOT call updateModules or updateInnerDomains here!
    // Even updating modules here causes a disparity between release and debug builds, possibly due to order of initialization
    // So we skip it all
    // If we ever need a full update beforehand, we should manually call update after full initialization
}

GlobalSpace::~GlobalSpace() = default;

Constants::Event GlobalSpace::updateInnerDomains() {
    // Update renderer if nothing is stopping us
    if (!renderer.isSkippingUpdate()) { // e.g. Console mode might flag renderer to skip update
        tasks.decrementWaitCounter();
        invoke.update();        // Invoke broadcasted-listen-updates
        auto const event = renderer.update();      // Renderer updates its inner domains (e.g. RenderObjects)

        // Increment frame count and return event
        static std::size_t frameCount = 0;
        static auto const frameCountKey = Data::ScopedKeyView("time").addMember("frameCount");
        domainScope.set<uint64_t>(frameCountKey, frameCount); // Starts at 0
        frameCount++;
        return event;
    }
    return Constants::Event::success;
}

Constants::Event GlobalSpace::update() {
    //------------------------------------------
    // TaskQueue parsing

    if (!queueParsed) {
        parseTaskQueues(commandLineVariables.recover);
        queueParsed = true;
    }

    //------------------------------------------
    // Update & render

    // Compared to all other domains,
    // we cannot simply update inner domains all the time.
    // This is because the GlobalSpace is the uppermost Domain
    // And is responsible for the proper update timing.
    // We do this by checking if enough time has passed since the last renderer to reach the target FPS.
    if (continueLoop && renderer.isSdlInitialized() && renderer.timeToRender()) {
        // Update modules first, keeping the globalValuesCopy in sync with the current globalValues
        updateModules([&] {
            globalValuesCopy = globalValues.copy();
        });

        // Then, update inner domains
        notifyEvent(updateInnerDomains());

        // Render frame
        renderer.render();

        // Frame was rendered, meaning we potentially have new tasks to process next frame
        queueParsed = false;
    }

    //------------------------------------------
    // Check if we need to continue the loop

    continueLoop &= renderer.isSdlInitialized() && !renderer.shouldQuit();
    if (tasks.scriptIsWaiting() && !renderer.isSdlInitialized()) {
        // Overwrite: If there is a wait operation and no renderer exists,
        // we need to continue the loop and decrease scriptWaitCounter
        // It might be tempting to add the condition that all tasks are done,
        // but this could cause issues if the user wishes to quit while a task is still running.
        continueLoop = true;
        tasks.decrementScriptWaitCounter();
        queueParsed = false;
    }

    return Constants::Event::success;
}

void GlobalSpace::parseCommandLineArguments(int const argc, char const** argv) {
    //------------------------------------------
    // Add main args to taskList, split by ';'
    if (argc > 1) {
        std::ostringstream oss;
        for (int i = 1; i < argc; ++i) {
            if (i > 1) {
                oss << ' ';
            }
            oss << argv[i];
        }

        // Split oss.str() on ';' and push each trimmed command
        std::string const argStr = oss.str();
        std::stringstream ss(argStr);
        std::string command;

        while (std::getline(ss, command, ';')) {
            // Trim whitespace from each command
            command.erase(0, command.find_first_not_of(" \t"));
            command.erase(command.find_last_not_of(" \t") + 1);
            if (!command.empty()) {
                tasks.addTask(command, Interaction::Execution::Tasks::StandardTasks::script);
            }
        }
    } else {
        // Load standard commands from settings, type 'parseIfNoArgs', if no args provided
        auto const cmdCount = Global::settings().memberSize(Module::Domain::GlobalSpace::Settings::Key::parseIfNoArgs);
        for (std::size_t i = 0; i < cmdCount; ++i) {
            if (std::string const cmd = Global::settings().get<std::string>(Module::Domain::GlobalSpace::Settings::Key::parseIfNoArgs.addIndex(i)).value_or(""); !cmd.empty()) {
                tasks.addTask(cmd, Interaction::Execution::Tasks::StandardTasks::script);
            }
        }
    }
}

Constants::Event GlobalSpace::parseQueue() {
    return tasks.parse(*this, domainScope, commandLineVariables.recover);
}

void GlobalSpace::quitRenderer() {
    renderer.setQuit();
}

//------------------------------------------
// Broadcast/Listen

void GlobalSpace::broadcast(std::shared_ptr<Interaction::Rules::Ruleset> entry) {
    assert(!entry->getTopic().empty());
    invoke.broadcast(std::move(entry));
}

void GlobalSpace::listen(std::shared_ptr<Interaction::Rules::Listener> const& listener) {
    invoke.listen(listener);
}

void GlobalSpace::applyRuleset(Interaction::Rules::Ruleset& ruleset){
    ruleset.applyDomain(*this, globalValuesCopy);
}

void GlobalSpace::applyRulesetToListener(Interaction::Rules::Ruleset& ruleset, Interaction::Rules::Listener& listener){
    ruleset.applyListener(listener, *this, globalValuesCopy);
}

//------------------------------------------
// Getters

Renderer& GlobalSpace::getRenderer() {
    return renderer;
}

SDL_Renderer* GlobalSpace::getSdlRenderer() const {
    return renderer.getSdlRenderer();
}

Data::DocumentCache& GlobalSpace::getDocCache() {
    return docCache;
}

//------------------------------------------
// Id-index mapping

std::optional<size_t> GlobalSpace::getIdFromIndex(std::size_t const index) const {
    return renderer.getIdFromIndex(index);
}

std::optional<size_t> GlobalSpace::getIndexFromId(std::size_t const searchId) const {
    return renderer.getIndexFromId(searchId);
}

//------------------------------------------
// Status

/**
 * @brief Checks if the main loop should continue running.
 * @return True if the main loop should continue, false otherwise.
 */
[[nodiscard]] bool GlobalSpace::shouldContinueLoop() const {
    return continueLoop;
}

[[nodiscard]] bool GlobalSpace::criticalErrorOccurred() const {
    return errorOccurred;
}

//------------------------------------------
// Event Management

void GlobalSpace::notifyEvent(Constants::Event const event) {
    switch (event) {
    case Constants::Event::success:
    case Constants::Event::warning:
        // No action needed
        break;
    case Constants::Event::error:
        if (!commandLineVariables.recover) {
            continueLoop = false; // Stop the main loop on critical error if not in recover mode
        }
        errorOccurred = true;
        break;
    default:
        std::unreachable();
    }
}

//------------------------------------------
// Pre-parse

Constants::Event GlobalSpace::preParse(std::string_view const functionName, Utility::Args::SegmentedStringView const& /*args*/) {
    // NOTE: This function is only called once there is a parse-command
    // Meaning its timing is consistent and not dependent on framerate, frame time variations, etc.
    // Meaning everything we do here is, timing wise, deterministic!

    // Adding the blacklist of commands at domainmodule-level would be best, but this is difficult as we need to escalate this info to the highest tree.
    // And even then, the function is blacklisted for every tree. Do we want that? So instead, we do the blacklist check inside the pre-parse.
    // This is a bit annoying as we need to include the modules and always update this function if new functions need to skip the rng update, but it is what it is...
    static auto constexpr blacklist = {
        // Loading a task file should not change the RNG state
        Module::Domain::Common::Tasks::taskName,
        Module::Domain::Common::Tasks::taskExecName,
        // To make debugging easier, we also blacklist calls like echo, print, etc
        // This allows us to use some powerful functions in validation scripts without updating rng
        Module::Domain::Common::General::echoName,
        Module::Domain::Common::General::captureName,
        Module::Domain::Common::Debug::printName,
        Module::Domain::Common::Debug::warnName,
        Module::Domain::Common::Debug::errorName,
    };
    if (std::ranges::any_of(blacklist, [functionName](std::string_view const& blacklisted) {
        return functionName == blacklisted;
    })) {
        return Constants::Event::success; // Skip rng update for blacklisted functions
    }
    return floatingDomainModule.rng->update();
}

} // namespace Nebulite::Core
