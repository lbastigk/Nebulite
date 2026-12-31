#ifndef NEBULITE_MODULE_RMLUI_EXPRESSIONMANAGER_HPP
#define NEBULITE_MODULE_RMLUI_EXPRESSIONMANAGER_HPP

//------------------------------------------
// Includes

// Standard library
#include <string_view>

// External
#include <RmlUi/Config/Config.h>
#include <absl/container/flat_hash_map.h>

// Nebulite
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Module/Base/RmlUiModule.hpp"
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
namespace Nebulite::Module::RmlUi {
/**
 * @class ExpressionManager
 * @brief Evaluates expressions in elements with data-eval or data-if attributes.
 * @details The module is immovable because its routine captures its address.
 */
class ExpressionManager final : public Base::RmlUiModule {
public:
    /**
     * @brief Creates the module and its evaluation routine.
     * @param capture Capture used for warnings; must outlive the module.
     * @param interface RmlUi interface used to access documents and contexts; must outlive the module.
     */
    ExpressionManager(Utility::Io::Capture& capture, Graphics::RmlUi::Interface& interface);

    /**
     * @brief Destroys the module.
     */
    ~ExpressionManager() override = default;

    /**
     * @brief Disallows copying the module.
     */
    ExpressionManager(ExpressionManager const&) = delete;
    /**
     * @brief Disallows copy assignment.
     */
    ExpressionManager& operator=(ExpressionManager const&) = delete;
    /**
     * @brief Disallows moving the module.
     */
    ExpressionManager(ExpressionManager&&) = delete;
    /**
     * @brief Disallows move assignment.
     */
    ExpressionManager& operator=(ExpressionManager&&) = delete;

    /**
     * @brief Checks whether an element has a supported expression attribute.
     * @param element Non-null element to inspect.
     * @return True if data-eval or data-if is present.
     */
    [[nodiscard]] static bool hasSupportedAttribute(Rml::Element* element);

    /**
     * @brief Runs the evaluation routine when it is due.
     */
    void update() override;

    /**
     * @brief Removes the cached template and result of a destroyed element.
     * @param element The element being destroyed.
     */
    void OnElementDestroy(Rml::Element* element) override;

private:
    static auto constexpr evalAttribute = "data-eval";
    static auto constexpr conditionalAttribute = "data-if";

    /**
     * @struct ExpressionEntry
     * @brief Owns an element's original expression template and last rendered result.
     */
    struct ExpressionEntry {
        explicit ExpressionEntry(std::string_view const source) : expression(source), lastResult(source) {}

        Interaction::Logic::Expression expression;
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
} // namespace Nebulite::Module::RmlUi
#endif // NEBULITE_MODULE_RMLUI_EXPRESSIONMANAGER_HPP
