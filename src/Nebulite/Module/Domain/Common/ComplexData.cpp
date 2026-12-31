//------------------------------------------
// Includes

// Standard library
#include <functional>
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Execution/Domain.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Module/Domain/Common/ComplexData.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::Common {

//------------------------------------------
// Update
Constants::Event ComplexData::updateHook() {
    // Add Domain-specific updates here!
    // General rule:
    // This is used to update all variables/states that are INTERNAL ONLY
    return Constants::Event::success;
}

//------------------------------------------
// Domain-Bound Functions

// NOLINTNEXTLINE
Constants::Event ComplexData::querySet() {
    return Constants::StandardCapture::Error::Functional::functionNotImplemented(domain.capture);
}

Constants::Event ComplexData::jsonSet(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) {
    auto const lock = ctxScope.self.lock(); // Lock the domain for thread-safe access
    if (args.size() < 3) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(ctx.self.capture);
    }

    // Argument parsing
    auto const& myKey = args[1];
    auto const expression = args.recombineSubspan(2);

    // Evaluate
    auto const result = Interaction::Logic::Expression::evalAsJson(expression, ctxScope);
    ctxScope.self.setSubDoc(ctxScope.self.getRootScope().addMember(myKey), result);
    return Constants::Event::success;
}

Constants::Event ComplexData::evaluateMember(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) {
    auto const lock = ctxScope.self.lock(); // Lock the domain for thread-safe access
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(ctx.self.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(ctx.self.capture);
    }

    // Get the member value
    auto const fullKey = ctxScope.self.getRootScope().addMember(args[1]);
    if (ctxScope.self.memberType(fullKey) != Data::JsonMetadata::KeyType::value) {
        // If it's not a value, we can't evaluate it as an expression, so we do nothing
        return Constants::Event::success;
    }

    // Evaluate the string as an expression and set the member to the result
    auto const expressionStr = ctxScope.self.get<std::string>(fullKey).value_or("");
    auto const result = Interaction::Logic::Expression::evalAsJson(expressionStr, ctxScope);
    ctxScope.self.setSubDoc(fullKey, result);
    return Constants::Event::success;
}

Constants::Event ComplexData::evaluateRecursive(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope){
    std::function<void(Data::ScopedKey const&)> recursiveEvaluate = [&](auto const& key) -> void {
        switch (ctxScope.self.memberType(key)) {
            case Data::JsonMetadata::KeyType::value:
                {
                    // If it's a value, we try to evaluate it as an expression
                    auto const expressionStr = ctxScope.self.get<std::string>(key).value_or("");
                    auto const result = Interaction::Logic::Expression::evalAsJson(expressionStr, ctxScope);
                    ctxScope.self.setSubDoc(key, result);
                    break;
                }
            case Data::JsonMetadata::KeyType::object:
            case Data::JsonMetadata::KeyType::array:
                {
                    for (auto const& member : ctxScope.self.listAvailableKeys(key)) {
                        recursiveEvaluate(member);
                    }
                    break;
                }

            case Data::JsonMetadata::KeyType::null:
            default:
                // If it's not a value, object, or array, we do nothing
                break;
        }
    };

    auto const lock = ctxScope.self.lock(); // Lock the domain for thread-safe access
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(ctx.self.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(ctx.self.capture);
    }

    auto const fullKey = ctxScope.self.getRootScope().addMember(args[1]);
    recursiveEvaluate(fullKey);
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::Common
