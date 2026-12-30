#ifndef NEBULITE_INTERACTION_RMLUI_DIRECTIVE_REFLECTION_HPP
#define NEBULITE_INTERACTION_RMLUI_DIRECTIVE_REFLECTION_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// External
#include <RmlUi/Core/Element.h>
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Graphics/RmlUi/Interface.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Utility/Coordination/TimedRoutine.hpp"

//------------------------------------------
// Forward declarations

namespace Rml {
class ElementDocument;
} // namespace Rml

namespace Nebulite::Interaction {
class ContextScope;
} // namespace Nebulite::Interaction

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Directive {
/**
 * @class Reflection
 * @brief Reflects array-valued expressions into RmlUi elements.
 * @details The directive is immovable because its routine captures its address.
 */
class Reflection {
public:
    /**
     * @brief Creates the directive and its reflection routine.
     * @param capture Capture used for warnings; must outlive the directive.
     * @param interface RmlUi interface used to resolve and assign contexts; must outlive the directive.
     */
    Reflection(Utility::Io::Capture& capture, Graphics::RmlUi::Interface& interface);

    /**
     * @brief Destroys the directive.
     */
    ~Reflection() = default;

    /**
     * @brief Disallows copying the directive.
     */
    Reflection(Reflection const&) = delete;
    /**
     * @brief Disallows copy assignment.
     */
    Reflection& operator=(Reflection const&) = delete;
    /**
     * @brief Disallows moving the directive.
     */
    Reflection(Reflection&&) = delete;
    /**
     * @brief Disallows move assignment.
     */
    Reflection& operator=(Reflection&&) = delete;

    /**
     * @brief Checks whether an element has a reflection attribute.
     * @param element Non-null element to inspect.
     * @return True if data-reflect or data-reflect-once is present.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element* element);

    /**
     * @brief Runs the reflection routine when it is due.
     */
    void update();

    /**
     * @brief Registers an element's reflection attributes.
     * @param element Element being created, or nullptr to skip registration.
     */
    void onElementCreate(Rml::Element* element);

    /**
     * @brief Marks an element's continuous reflection for removal.
     * @param element Element being destroyed, or nullptr to skip removal.
     */
    void onElementDestroy(Rml::Element* element);

    /**
     * @brief Initializes reflection result storage for a document.
     * @param document Document being loaded.
     */
    void onDocumentLoad(Rml::ElementDocument* document);

    /**
     * @brief Retires reflection result storage for a document.
     * @details The data is not freed yet: the document's elements are destroyed later,
     *          and their onDestroy commands may still access it.
     * @param document Document being unloaded.
     */
    void onDocumentUnload(Rml::ElementDocument* document);

    /**
     * @brief Marks all retired data whose elements the upcoming context update destroys.
     */
    void beforeContextUpdate();

    /**
     * @brief Frees the retired data marked before the context update.
     */
    void afterContextUpdate();

private:
    static auto constexpr reflectAttribute = "data-reflect";
    static auto constexpr reflectOnceAttribute = "data-reflect-once";

    Utility::Io::Capture& capture;
    Graphics::RmlUi::Interface& interface;

    /**
     * @struct ReflectionEntry
     * @brief Stores the expression and reusable identifiers for a reflection.
     */
    struct ReflectionEntry {
        /**
         * @brief Captures a reflection expression and the element's original RML.
         * @param expression Array-valued expression to evaluate.
         * @param element Non-null element being reflected.
         */
        ReflectionEntry(std::string const& expression, Rml::Element const* element) : reflectionListExpression(expression) {
            rmlValue = element->GetInnerRML();
        }

        Logic::Expression reflectionListExpression;
        Rml::String rmlValue;
        bool markedForDeletion = false;
        std::vector<Graphics::RmlUi::ElementIdentifier> allocatedIds; // Reused across reflection updates.
        std::optional<std::size_t> renderedSize; // Amount of entries the element's RML was last built for.
    };

    /**
     * @struct ToAdd
     * @brief Holds reflections awaiting registration.
     */
    struct ToAdd {
        std::vector<std::pair<Rml::Element*, std::unique_ptr<ReflectionEntry>>> reflections;
        std::vector<std::pair<Rml::Element*, std::unique_ptr<ReflectionEntry>>> reflectOnce;
    } toAdd;

    // Reflection results must remain alive while their document is alive.
    // Keeping them separate from ReflectionEntry was intended to support nested
    // reflections, but that requires a larger overhaul of the reflection system.
    absl::flat_hash_map<
        Rml::ElementDocument*,
        absl::flat_hash_map<Rml::Element*, std::unique_ptr<Data::Json>>
    > reflectionResults;

    // Results of unloaded documents, kept until their elements are destroyed.
    std::vector<std::unique_ptr<Data::Json>> retiredResults;
    std::vector<std::unique_ptr<Data::Json>> releasableResults;

    absl::flat_hash_map<Rml::Element*, std::unique_ptr<ReflectionEntry>> reflections;
    std::vector<std::pair<Rml::Element*, std::unique_ptr<ReflectionEntry>>> reflectOnce;
    std::unique_ptr<Utility::Coordination::TimedRoutine> evaluationRoutine;

    /**
     * @brief Removes continuous reflections marked for deletion.
     */
    void removeDeletedElements();

    /**
     * @brief Processes registered continuous and one-time reflections.
     */
    void reflect();

    /**
     * @brief Evaluates a reflection entry's array expression.
     * @param entry Reflection entry to evaluate.
     * @param element Associated element.
     * @param scope Scope in which to evaluate the expression.
     * @return The stored reflection result.
     */
    Data::Json& evaluateReflectionList(std::unique_ptr<ReflectionEntry> const& entry, Rml::Element* element, ContextScope const& scope);

    /**
     * @brief Sets the scopes for a reflection entry's generated elements.
     * @param reflectionList Array of reflected values.
     * @param entry Reflection entry.
     * @param element Element containing the generated children.
     * @param contextAndScope Context and scope of the reflection.
     */
    void setReflectionScopes(Data::Json& reflectionList, std::unique_ptr<ReflectionEntry> const& entry, Rml::Element const* element, Graphics::RmlUi::Interface::ContextAndScope const& contextAndScope) const;

    /**
     * @brief Updates the generated contents of a reflected element.
     * @param element Element to modify.
     * @param entry Reflection entry.
     */
    void reflectElement(Rml::Element* element, std::unique_ptr<ReflectionEntry> const& entry);

    /**
     * @brief Assigns the same identifier to an element and its descendants.
     * @param element Element to modify.
     * @param id Identifier to assign.
     */
    static void setIdentifiers(Rml::Element* element, Graphics::RmlUi::ElementIdentifier const& id);
};
} // namespace Nebulite::Interaction::RmlUi::Directive
#endif // NEBULITE_INTERACTION_RMLUI_DIRECTIVE_REFLECTION_HPP
