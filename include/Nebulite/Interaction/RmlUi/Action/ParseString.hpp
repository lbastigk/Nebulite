#ifndef NEBULITE_INTERACTION_RMLUI_ACTION_PARSESTRING_HPP
#define NEBULITE_INTERACTION_RMLUI_ACTION_PARSESTRING_HPP

//------------------------------------------
// Includes

// Standard library
#include <string>
#include <utility>

// Nebulite
#include "Nebulite/Graphics/RmlUi/Interface.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Action {

/**
 * @class ParseString
 * @brief Stores commands to parse and execute for an RmlUi action.
 */
class ParseString {
public:
    /**
     * @brief Stores the commands to execute.
     * @param value Semicolon-separated command string.
     */
    explicit ParseString(std::string value) : stringToParse(std::move(value)) {}

    /**
     * @brief Parses and executes each stored command, reporting warnings and errors.
     * @param cap Capture used for warnings and errors.
     * @param ctxAndScope Context and scope in which to execute the commands.
     */
    void apply(Utility::Io::Capture& cap, Graphics::RmlUi::Interface::ContextAndScope& ctxAndScope) const;

private:
    std::string stringToParse;
};

} // namespace Nebulite::Interaction::RmlUi::Action
#endif // NEBULITE_INTERACTION_RMLUI_ACTION_PARSESTRING_HPP
