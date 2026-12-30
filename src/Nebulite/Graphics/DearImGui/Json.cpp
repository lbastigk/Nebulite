//------------------------------------------
// Includes

// Standard Library
#include <string>
#include <string_view>

// External
#include <imgui.h>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/ScopedKeyView.hpp"
#include "Nebulite/Graphics/DearImGui/Json.hpp"

//------------------------------------------
namespace Nebulite::Graphics::DearImGui::Json {

namespace {
/**
 * @brief Builds a display label from a key path and its container path.
 * @param containerPath The path of the container currently being rendered.
 * @param nodePath The path of the node to display.
 * @return The path with the container prefix removed for descendants and any leading dot omitted.
 */
std::string makeNodeLabel(std::string_view const containerPath, std::string_view const nodePath) {
    auto label = containerPath == nodePath ? nodePath : nodePath.substr(containerPath.size());
    if (label.starts_with(Data::Json::SpecialCharacter::dot)) {
        label.remove_prefix(1);
    }
    return std::string(label);
}
} // namespace

void renderScope(Data::JsonScope const& s, Data::ScopedKeyView const& root) {
    auto const containerPath = root.toString(); // Path of the container currently being rendered.
    for (auto const& key : s.listAvailableKeys(root)) {
        auto const nodePath = key.view().toString(); // Node's lookup path, also used as its ImGui node ID.
        auto const nodeLabel = makeNodeLabel(containerPath, nodePath); // Visible text, relative for child nodes.
        if (auto const type = s.memberType(key); type == Data::JsonMetadata::KeyType::object || type == Data::JsonMetadata::KeyType::array) {
            // Use nodePath as the ID and nodeLabel as the visible text.
            if (ImGui::TreeNode(nodePath.c_str(), "%s", nodeLabel.c_str())) {
                renderScope(s, key.view());
                ImGui::TreePop();
            }
        } else if (type == Data::JsonMetadata::KeyType::value) {
            if (auto const stringValue = s.get<std::string>(key); stringValue.has_value()) {
                ImGui::Text("%s : %s", nodeLabel.c_str(), stringValue.value().c_str());
            } else {
                ImGui::TextDisabled("%s : <err: failed to convert value to string>", nodeLabel.c_str());
            }
        } else {
            ImGui::TextDisabled("%s : null", nodeLabel.c_str());
        }
    }
}

void renderDocument(Data::Json& doc, Data::ScopedKeyView const& root){
    auto const& scope = doc.shareManagedScope(root.toString());
    renderScope(scope, root);
}

} // namespace Nebulite::Graphics::DearImGui::Json
