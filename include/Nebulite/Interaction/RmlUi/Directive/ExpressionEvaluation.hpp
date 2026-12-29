#ifndef NEBULITE_INTERACTION_RMLUI_DIRECTIVE_EXPRESSIONEVALUATION_HPP
#define NEBULITE_INTERACTION_RMLUI_DIRECTIVE_EXPRESSIONEVALUATION_HPP

//------------------------------------------
// Includes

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
     * @brief Restores original RML after rendering if expressions were evaluated.
     */
    void postRenderUpdate();

private:
    static auto constexpr evalAttribute = "data-eval";
    static auto constexpr conditionalAttribute = "data-if";

    Utility::Io::Capture& capture;
    Graphics::RmlUi::Interface& interface;
    bool volatile expressionsWereEvaluated = false;
    absl::flat_hash_map<Rml::String, Logic::Expression> expressions;
    absl::flat_hash_map<Rml::Element*, Rml::String> rmlStrings;

    /**
     * @brief Evaluates registered expression-bearing elements.
     */
    void updateExpressions();

    /**
     * @brief Restores the original RML of expression-bearing elements.
     */
    void resetExpressions();

    Utility::Coordination::TimedRoutine evaluationRoutine{
        [this] {
            updateExpressions();
            expressionsWereEvaluated = true;
        },
        // Evaluate before each render pass to avoid flicker from restored RML.
        0,
        Utility::Coordination::TimedRoutine::ConstructionMode::startImmediately
    };
};
} // namespace Nebulite::Interaction::RmlUi::Directive
#endif // NEBULITE_INTERACTION_RMLUI_DIRECTIVE_EXPRESSIONEVALUATION_HPP
