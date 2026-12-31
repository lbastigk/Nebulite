#ifndef NEBULITE_MODULE_DOMAIN_RENDERER_RMLUI_HPP
#define NEBULITE_MODULE_DOMAIN_RENDERER_RMLUI_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Data/Document/KeyGroup.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class Renderer;
} // namespace Nebulite::Core

namespace Nebulite::Interaction {
class Context;
class ContextScope;
} // namespace Nebulite::Interaction

//------------------------------------------
namespace Nebulite::Module::Domain::Renderer {
/**
 * @class Nebulite::Module::Domain::Renderer::RmlUi
 * @brief DomainModule for RmlUi management functions
 */
class RmlUi final : public Base::DomainModule<Core::Renderer> {
public:
    [[nodiscard]] Constants::Event updateHook() override;
    void reinit() override {}

    //------------------------------------------
    // Available Functions

    [[nodiscard]] Constants::Event listDocuments(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) const ;
    static auto constexpr listDocumentsName = "rmlui document list";
    static auto constexpr listDocumentsDesc = "Lists all currently loaded RmlUI documents in the renderer's context.\n"
        "Usage: rmlui document list\n";

    [[nodiscard]] Constants::Event loadDocument(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope const& ctxScope) const ;
    static auto constexpr loadDocumentName = "rmlui document load";
    static auto constexpr loadDocumentDesc = "Loads an RmlUI document from a specified file path and adds it to the renderer's context.\n"
        "Usage: rmlui document load <name> <file_path>\n";

    [[nodiscard]] Constants::Event removeDocument(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope) const ;
    static auto constexpr removeDocumentName = "rmlui document remove";
    static auto constexpr removeDocumentDesc = "Removes a loaded RmlUI document from the renderer's context by its name.\n"
        "Usage: rmlui document remove <name>\n";

    [[nodiscard]] Constants::Event inspectElement(Utility::Args::SegmentedStringView const& args, Interaction::Context const& ctx, Interaction::ContextScope& ctxScope) const ;
    static auto constexpr inspectElementName = "rmlui debug element inspect";
    static auto constexpr inspectElementDesc = "Writes a snapshot of an element in an owned document to a key in self.\n"
        "Fields: exists, tagName, innerRml, visible, selfVisible, display, inlineDisplay (only if set).\n"
        "With --attribute: attributeExists, attributeValue (only if present, as a string).\n"
        "Missing elements only write exists: false. Previous result fields are cleared.\n"
        "Inspection does not update RmlUi. Wait a frame after changing state.\n"
        "Usage: rmlui debug element inspect --document <name> --id <element-id> --result <key> [--attribute <name>]\n";

    //------------------------------------------
    // Categories

    static auto constexpr uiName = "rmlui";
    static auto constexpr uiDesc = "Functions for managing RmlUI elements.";

    static auto constexpr uiDocumentName = "rmlui document";
    static auto constexpr uiDocumentDesc = "Functions for managing RmlUI documents.";

    static auto constexpr uiDebugName = "rmlui debug";
    static auto constexpr uiDebugDesc = "Functions for debugging RmlUI.";

    static auto constexpr uiDebugElementName = "rmlui debug element";
    static auto constexpr uiDebugElementDesc = "Functions for debugging RmlUI elements.";

    //------------------------------------------
    // Setup

    /**
     * @brief Initializes the module, binding functions and variables.
     */
    explicit RmlUi(ConstructorParams const& params);

    struct Key : Data::KeyGroup<"renderer.RmlUi."> {
        static auto constexpr openedDocuments = makeScoped("openedDocuments"); // Amount of opened documents
        static auto constexpr usedElementIds = makeScoped("usedElementIds");
    };
};
} // namespace Nebulite::Module::Domain::Renderer
#endif // NEBULITE_MODULE_DOMAIN_RENDERER_RMLUI_HPP
