//------------------------------------------
// Includes

// Standard library
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Interaction/Execution/Domain.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/RmlUi.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

namespace {
enum class ContextReference : std::uint8_t {
    other,
    global,
    both,
};

/**
 * @struct ContextCleanupCase
 * @brief Identifies the target domain's ownership and context references.
 */
struct ContextCleanupCase {
    std::string_view name;
    bool ownsDocument;
    ContextReference references;
};

using Graphics::RmlUi::Interface;

/**
 * @brief Describes the context slots referencing the target domain.
 * @param reference Context slots to describe.
 * @return Human-readable context slot names.
 * @throws std::logic_error If the reference is invalid.
 */
std::string_view contextReferenceToString(ContextReference const reference) {
    switch (reference) {
    case ContextReference::other: return "other";
    case ContextReference::global: return "global";
    case ContextReference::both: return "other and global";
    default: std::unreachable();
    }
}

/**
 * @brief Loads the context cleanup fixture for a domain.
 * @param interface RmlUi interface used to load the document.
 * @param name Name assigned to the document.
 * @param context Domain context associated with the document.
 * @param scopes Scope context associated with the document.
 * @param error Error message used if loading fails.
 * @param testCase Case included in the error message.
 * @throws std::logic_error If the document cannot be loaded.
 */
void loadFixture(
    Interface& interface,
    std::string_view const name,
    Interaction::Context const& context,
    Interaction::ContextScope const& scopes,
    std::string_view const error,
    ContextCleanupCase const& testCase
) {
    if (!interface.loadDocument(name, "Resources/Rml/Tests/contextCleanup.rml", context, scopes)) {
        throw std::logic_error(std::string(error) + ": " + std::string(testCase.name));
    }
}

/**
 * @brief Checks that a stored context and its scopes match the expected references.
 * @param actual Context retrieved from the interface, if present.
 * @param expected Expected domain and scope references.
 * @param testCase Case included in the error message.
 * @throws std::logic_error If the context is missing or any reference differs.
 */
void verifyContext(
    std::optional<Interface::ContextAndScope> const& actual,
    Interface::ContextAndScope const& expected,
    ContextCleanupCase const& testCase
) {
    if (!actual
        || &actual->ctx.self != &expected.ctx.self
        || &actual->ctx.other != &expected.ctx.other
        || &actual->ctx.global != &expected.ctx.global
        || &actual->ctxScope.self != &expected.ctxScope.self
        || &actual->ctxScope.other != &expected.ctxScope.other
        || &actual->ctxScope.global != &expected.ctxScope.global
    ) {
        throw std::logic_error("RmlUi context cleanup did not replace the target domain and scope: " + std::string(testCase.name));
    }
}

/**
 * @brief Exercises and verifies cleanup for one ownership and context combination.
 * @param interface RmlUi interface under test.
 * @param testCase Ownership and context configuration to exercise.
 * @throws std::logic_error If fixture loading or cleanup verification fails.
 */
void runContextCleanupCase(Interface& interface, ContextCleanupCase const& testCase) {
    // 1. Create the document owner, the domain to remove, and an unaffected survivor.
    bool const otherAffected = testCase.references != ContextReference::global;
    bool const globalAffected = testCase.references != ContextReference::other;
    Data::JsonScope ownerScope;
    Data::JsonScope targetScope;
    Data::JsonScope survivorScope;
    Interaction::Execution::Domain owner("rml-owner", ownerScope);
    Interaction::Execution::Domain survivor("rml-survivor", survivorScope);
    Interaction::Execution::Domain target("rml-target", targetScope);

    // 2. Register document and element contexts that reference the target in the selected slots.
    Interaction::Context const ctx{owner, otherAffected ? target : survivor, globalAffected ? target : survivor};
    Interaction::ContextScope const scopes{
        ownerScope,
        otherAffected ? targetScope : survivorScope,
        globalAffected ? targetScope : survivorScope,
    };
    loadFixture(interface, "owner", ctx, scopes, "Failed to load the RmlUi context cleanup fixture", testCase);
    auto* const document = interface.getDocument(owner.getId(), "owner");
    auto const elementId = Graphics::RmlUi::ElementIdentifier::newIdentifier();
    interface.setRmlElementContextAndScope(elementId, {.ctx = ctx, .ctxScope = scopes});
    auto const targetId = target.getId();

    // 3. Optionally give the target its own document to exercise ownership cleanup.
    if (testCase.ownsDocument) {
        Interaction::Context const targetCtx{target, target, survivor};
        Interaction::ContextScope const targetScopes{targetScope, targetScope, survivorScope};
        loadFixture(interface, "target", targetCtx, targetScopes, "Failed to load the target domain's document", testCase);
    }

    // 4. Simulate the cleanup triggered by domain destruction while the target is still alive.
    interface.removeReferencesToId(targetId);

    // 5. Verify target references fall back to self and unaffected references remain unchanged.
    Interface::ContextAndScope const expected{
        .ctx = {owner, otherAffected ? owner : survivor, globalAffected ? owner : survivor},
        .ctxScope = {ownerScope, otherAffected ? ownerScope : survivorScope, globalAffected ? ownerScope : survivorScope},
    };
    verifyContext(interface.getRmlDocumentContextAndScope(document), expected, testCase);
    verifyContext(interface.getRmlElementContextAndScope(elementId), expected, testCase);

    // 6. Check document ownership before the target domain is destroyed at function exit.
    if (interface.getDocument(owner.getId(), "owner") != document
        || interface.getDocument(targetId, "target") != nullptr) {
        throw std::logic_error("RmlUi context cleanup removed the wrong documents: " + std::string(testCase.name));
    }
}
} // namespace

Constants::Event RmlUi::contextCleanup() const {
    std::array constexpr cases{
        ContextCleanupCase{.name = "no document, other", .ownsDocument = false, .references = ContextReference::other},
        ContextCleanupCase{.name = "no document, global", .ownsDocument = false, .references = ContextReference::global},
        ContextCleanupCase{.name = "no document, other and global", .ownsDocument = false, .references = ContextReference::both},
        ContextCleanupCase{.name = "owns document, other", .ownsDocument = true, .references = ContextReference::other},
        ContextCleanupCase{.name = "owns document, global", .ownsDocument = true, .references = ContextReference::global},
        ContextCleanupCase{.name = "owns document, other and global", .ownsDocument = true, .references = ContextReference::both},
    };
    auto& interface = Interface::instance();
    for (auto const& testCase : cases) {
        domain.capture.log.println("RmlUi context cleanup: ", testCase.name);
        domain.capture.log.println(
            "Simulates deletion by calling Interface::removeReferencesToId(targetId) before destroying the target domain."
        );
        domain.capture.log.println(
            "Expects references to the target in the ", contextReferenceToString(testCase.references),
            " slots of the document and element contexts and scopes to fall back to their self references; ",
            "unaffected references remain unchanged."
        );
        domain.capture.log.println(
            testCase.ownsDocument
                ? "The target owns a document, which should be removed; the owner document should remain."
                : "The target owns no document; the owner document should remain."
        );
        runContextCleanupCase(interface, testCase);
        domain.capture.log.println("Passed.");
    }
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
