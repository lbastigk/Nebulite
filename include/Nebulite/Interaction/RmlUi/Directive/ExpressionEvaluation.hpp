#ifndef NEBULITE_INTERACTION_RMLUI_DIRECTIVE_EXPRESSIONEVALUATION_HPP
#define NEBULITE_INTERACTION_RMLUI_DIRECTIVE_EXPRESSIONEVALUATION_HPP

//------------------------------------------
// Includes

// Standard library
#include <string_view>

// External
#include <RmlUi/Config/Config.h>
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Interaction/Logic/Expression.hpp"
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
 * @class ExpressionEvaluation
 * @brief Evaluates expressions in elements with data-eval or data-if attributes.
 * @details The directive is immovable because its routine captures its address.
 */
class ExpressionEvaluation {
public:
    /**
     * @brief Creates the directive and its evaluation routine.
     * @param capture Capture used for warnings; must outlive the directive.
     * @param interface RmlUi interface used to access documents and contexts; must outlive the directive.
     */
    ExpressionEvaluation(Utility::Io::Capture& capture, Graphics::RmlUi::Interface& interface);

    /**
     * @brief Destroys the directive.
     */
    ~ExpressionEvaluation() = default;

    /**
     * @brief Disallows copying the directive.
     */
    ExpressionEvaluation(ExpressionEvaluation const&) = delete;
    /**
     * @brief Disallows copy assignment.
     */
    ExpressionEvaluation& operator=(ExpressionEvaluation const&) = delete;
    /**
     * @brief Disallows moving the directive.
     */
    ExpressionEvaluation(ExpressionEvaluation&&) = delete;
    /**
     * @brief Disallows move assignment.
     */
    ExpressionEvaluation& operator=(ExpressionEvaluation&&) = delete;

    /**
     * @brief Checks whether an element has a supported expression attribute.
     * @param element Non-null element to inspect.
     * @return True if data-eval or data-if is present.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element* element);

    /**
     * @brief Runs the evaluation routine when it is due.
     */
    void update();

    /**
     * @brief Removes the cached template and result of a destroyed element.
     * @param element The element being destroyed.
     */
    void onElementDestroy(Rml::Element* element);

private:
    static auto constexpr evalAttribute = "data-eval";
    static auto constexpr conditionalAttribute = "data-if";

    Utility::Io::Capture& capture;
    Graphics::RmlUi::Interface& interface;
    /**
     * @struct ExpressionEntry
     * @brief Owns an element's original expression template and last rendered result.
     */
    struct ExpressionEntry {
        explicit ExpressionEntry(std::string_view const source) : expression(source), lastResult(source) {}

        Logic::Expression expression;
        Rml::String lastResult;
    };

    absl::flat_hash_map<Rml::Element*, ExpressionEntry> expressions;

    /**
     * @brief Evaluates registered expression-bearing elements.
     */
    void updateExpressions();

    Utility::Coordination::TimedRoutine evaluationRoutine{
        [this] {
            updateExpressions();
        },
        // Evaluate before each render pass so layout sees the current content.
        0,
        Utility::Coordination::TimedRoutine::ConstructionMode::startImmediately
    };
};
} // namespace Nebulite::Interaction::RmlUi::Directive
#endif // NEBULITE_INTERACTION_RMLUI_DIRECTIVE_EXPRESSIONEVALUATION_HPP
