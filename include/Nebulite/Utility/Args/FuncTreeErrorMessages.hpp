#ifndef NEBULITE_UTILITY_ARGS_FUNCTREEERRORMESSAGES_HPP
#define NEBULITE_UTILITY_ARGS_FUNCTREEERRORMESSAGES_HPP

//------------------------------------------
// Includes

// Standard library
#include <string_view>

//------------------------------------------
// Forward declarations

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
// Collection of error messages for FuncTree binding issues

namespace Nebulite::Utility::Args::BindErrorMessage {

[[noreturn]] void invalidFunctionName(Io::Capture& c, std::string_view name);

[[noreturn]] void missingCategory(Io::Capture& c, std::string_view tree, std::string_view category, std::string_view function);

[[noreturn]] void functionShadowsCategory(Io::Capture& c, std::string_view function);

[[noreturn]] void functionShadowsVariable(Io::Capture& c, std::string_view function);

[[noreturn]] void functionExistsInInheritedTree(Io::Capture& c, std::string_view tree, std::string_view inheritedTree, std::string_view function);

[[noreturn]] void parentCategoryDoesNotExist(Io::Capture& c, std::string_view name, std::string_view currentCategoryName);

[[noreturn]] void categoryExists(Io::Capture& c, std::string_view name);

[[noreturn]] void functionExists(Io::Capture& c, std::string_view tree, std::string_view function);

[[noreturn]] void variableHasWhitespace(Io::Capture& c, std::string_view tree, std::string_view variable);

[[noreturn]] void variableExists(Io::Capture& c, std::string_view tree, std::string_view variable);

[[noreturn]] void commonFunctionHasWhitespace(Io::Capture& c, std::string_view function);

[[noreturn]] void categoryShadowsFunction(Io::Capture& c, std::string_view category);

[[noreturn]] void categoryShadowsVariable(Io::Capture& c, std::string_view category);

} // namespace Nebulite::Utility::Args::BindErrorMessage

namespace Nebulite::Utility::Args::ExecutionErrorMessage {

void unknownVariable(Io::Capture& c, std::string_view tree, std::string_view variable);

void functionNotFound(Io::Capture& c, std::string_view tree, std::string_view function, std::string_view arguments);

} // namespace Nebulite::Utility::Args::ExecutionErrorMessage
#endif // NEBULITE_UTILITY_ARGS_FUNCTREEERRORMESSAGES_HPP
