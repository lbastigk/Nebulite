//------------------------------------------
// Includes

// Standard library
#include <stdexcept>
#include <string>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Execution/Domain.hpp"
#include "Nebulite/Module/Domain/Common/Debug.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::Common {

//------------------------------------------
// Update
Constants::Event Debug::updateHook() {
    // Add Domain-specific updates here!
    // General rule:
    // This is used to update all variables/states that are INTERNAL ONLY
    return Constants::Event::success;
}

//------------------------------------------
// Domain-Bound Functions

// Fetch

Constants::Event Debug::fetchId(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(ctx.self.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(ctx.self.capture);
    }
    auto const key = Data::ScopedKey(args[1]);
    ctxScope.self.set(key, ctx.self.getId());
    return Constants::Event::success;
}

Constants::Event Debug::fetchName(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(ctx.self.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(ctx.self.capture);
    }
    auto const key = Data::ScopedKey(args[1]);
    ctxScope.self.set(key, ctx.self.getName());
    return Constants::Event::success;
}

Constants::Event Debug::print(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) {
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(ctx.self.capture);
    }
    if (args.size() == 2) {
        auto const scopedKey = Data::ScopedKey(args[1]);
        auto const memberType = ctxScope.self.memberType(scopedKey);
        if (memberType == Data::JsonMetadata::KeyType::null) {
            ctx.self.capture.log.println("{}");
            return Constants::Event::success;
        }
        if (memberType == Data::JsonMetadata::KeyType::object || memberType == Data::JsonMetadata::KeyType::array) {
            ctx.self.capture.log.println(ctxScope.self.serialize(scopedKey));
            return Constants::Event::success;
        }
        if (memberType == Data::JsonMetadata::KeyType::value) {
            ctx.self.capture.log.println(ctxScope.self.get<std::string>(scopedKey).value_or(""));
            return Constants::Event::success;
        }
    }
    ctx.self.capture.log.println(ctxScope.self.serialize());
    return Constants::Event::success;
}

Constants::Event Debug::printId(Utility::Args::SegmentedStringView const& /*args*/, Interaction::Context const& ctx, Interaction::ContextScope& /*ctxScope*/) {
    ctx.self.capture.log.println(ctx.self.getId());
    return Constants::Event::success;
}

// Flow

// Ignore lint: Function warn always returns Constants::Event::warning
// NOLINTNEXTLINE
Constants::Event Debug::warn(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    auto const argStr = args.recombineSubspan(1);
    domain.capture.warning.println(argStr);
    return Constants::Event::warning;
}

Constants::Event Debug::error(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& /*ctxScope*/) {
    auto const& argStr = args.recombineSubspan(1);
    ctx.self.capture.error.println(argStr);
    return Constants::Event::error;
}

Constants::Event Debug::throwFunc(Utility::Args::SegmentedStringView const& args) {
    std::string const message = [&] {
        if (args.size() < 2) return std::string("");
        return args.recombineSubspan(1);
    }();
    throw std::runtime_error(message);
}

Constants::Event Debug::mustThrow(Utility::Args::SegmentedStringView const& args, Interaction::Context& ctx, Interaction::ContextScope& ctxScope) {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(ctx.self.capture);
    }
    auto const funcCallStr = args.recombine();
    try {
        (void) ctx.self.parseStr(funcCallStr, ctx, ctxScope);
    } catch (...) {
        // An exception was thrown as expected
        return Constants::Event::success;
    }
    // No exception was thrown, but one was expected
    throw std::runtime_error("Expected an exception to be thrown, but no exception was thrown.");
}

} // namespace Nebulite::Module::Domain::Common
