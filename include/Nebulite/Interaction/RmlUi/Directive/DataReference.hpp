#ifndef NEBULITE_INTERACTION_RMLUI_DIRECTIVE_DATAREFERENCE_HPP
#define NEBULITE_INTERACTION_RMLUI_DIRECTIVE_DATAREFERENCE_HPP

//------------------------------------------
// Includes

// Standard library
#include <memory>
#include <optional>
#include <string>

// External
#include <RmlUi/Config/Config.h>
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Graphics/RmlUi/ElementIdentifier.hpp"
#include "Nebulite/Interaction/Context.hpp"
#include "Nebulite/Utility/Coordination/TimedRoutine.hpp"

//------------------------------------------
// Forward declarations

namespace Rml {
class Element;
} // namespace Rml

namespace Nebulite::Graphics::RmlUi {
class Interface;
} // namespace Nebulite::Graphics::RmlUi

namespace Nebulite::Utility::Io {
class Capture;
} // namespace Nebulite::Utility::Io

//------------------------------------------
namespace Nebulite::Interaction::RmlUi::Directive {
/**
 * @class DataReference
 * @brief Synchronizes data-value and data-if bindings with Nebulite scopes.
 * @details The directive is immovable because its routine captures its address.
 */
class DataReference {
public:
    /**
     * @brief Creates the directive and its synchronization routine.
     * @param capture Capture used for warnings and errors; must outlive the directive.
     * @param interface RmlUi interface used for bindings and context lookup; must outlive the directive.
     */
    DataReference(Utility::Io::Capture& capture, Graphics::RmlUi::Interface& interface);

    /**
     * @brief Destroys the directive.
     */
    ~DataReference() = default;

    /**
     * @brief Disallows copying the directive.
     */
    DataReference(DataReference const&) = delete;
    /**
     * @brief Disallows copy assignment.
     */
    DataReference& operator=(DataReference const&) = delete;
    /**
     * @brief Disallows moving the directive.
     */
    DataReference(DataReference&&) = delete;
    /**
     * @brief Disallows move assignment.
     */
    DataReference& operator=(DataReference&&) = delete;

    /**
     * @brief Checks whether an element has a supported data reference.
     * @param element Non-null element to inspect.
     * @return True if data-value or data-if is present.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element* element);

    /**
     * @brief Runs the synchronization routine when it is due.
     */
    void update();

    /**
     * @brief Registers and normalizes an element's data references.
     * @param element Non-null element being created.
     */
    void onElementCreate(Rml::Element* element);

    /**
     * @brief Removes the entry associated with a destroyed element.
     * @param element Non-null element being destroyed.
     */
    void onElementDestroy(Rml::Element* element);

private:
    static auto constexpr dataValue = "data-value";
    static auto constexpr dataIf = "data-if";

    Utility::Io::Capture& capture;
    Graphics::RmlUi::Interface& interface;
    absl::flat_hash_map<Rml::Element*, Rml::String> rmlStrings;

    /**
     * @struct RegisteredEntry
     * @brief Stores a data binding and its previous values.
     */
    struct RegisteredEntry {
        ContextDeriver::TargetType targetType = ContextDeriver::TargetType::none;
        Data::ScopedKey key;
        std::string normalizedValue;
        Rml::Element* element = nullptr;
        Rml::String attribute;
        Rml::String previousRmlValue;
        std::string previousDocumentValue;
        bool isNewEntry = true;
        std::optional<std::string> innerRml; // Only set for data-if bindings.
    };

    absl::flat_hash_map<Graphics::RmlUi::ElementIdentifier, std::unique_ptr<RegisteredEntry>> registeredEntries;
    absl::flat_hash_map<std::string, std::unique_ptr<Rml::String>> registeredStrings;
    std::unique_ptr<Utility::Coordination::TimedRoutine> evaluationRoutine;

    /**
     * @brief Updates data references in open documents.
     */
    void updateDataValues();

    /**
     * @brief Registers an element's supported data references.
     * @param element Non-null element to inspect.
     */
    void registerDataValue(Rml::Element* element);

    /**
     * @brief Updates a registered element's values.
     * @param id Identifier of the registered element.
     * @param element Element to update, or nullptr to skip it.
     */
    void updateRegisteredValues(Graphics::RmlUi::ElementIdentifier const& id, Rml::Element* element);

    /**
     * @brief Synchronizes a registered binding with its target scope.
     * @param entry Registered binding.
     * @param element Associated element.
     * @param target Scope containing the bound value.
     */
    void synchronizeEntry(std::unique_ptr<RegisteredEntry> const& entry, Rml::Element* element, Data::JsonScope& target);

    /**
     * @brief Normalizes a scoped key for use as a data model variable name.
     * @param key Scoped key to normalize.
     * @return Normalized variable name.
     */
    static std::string normalize(std::string const& key);
};
} // namespace Nebulite::Interaction::RmlUi::Directive
#endif // NEBULITE_INTERACTION_RMLUI_DIRECTIVE_DATAREFERENCE_HPP
