#ifndef NEBULITE_DATA_DOCUMENT_JSONMETADATA_HPP
#define NEBULITE_DATA_DOCUMENT_JSONMETADATA_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <cstdint> // NOLINT
#include <optional>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Data/Document/SimpleValue.hpp"

//------------------------------------------
namespace Nebulite::Data::JsonMetadata {
/**
 * @enum Nebulite::Data::JsonMetadata::KeyType
 * @brief Enum representing the type stored at a key in the JSON document.
 */
enum class KeyType : std::uint8_t {
    null = 0,
    value,
    array,
    object,
};

/**
 * @brief Returns the simple name of a JSON key type.
 * @param type The key type to name.
 * @return "null", "value", "array", or "object".
 */
[[nodiscard]] std::string_view constexpr toString(KeyType const type) noexcept {
    switch (type) {
        case KeyType::null: return "null";
        case KeyType::value: return "value";
        case KeyType::array: return "array";
        case KeyType::object: return "object";
        default: std::unreachable();
    }
}

/**
 * @struct Nebulite::Data::JsonMetadata::FlatTreeNode
 * @brief Owning metadata and scalar value for one node in a flattened JSON tree.
 * @details Nodes are ordered depth-first, with parents before their children.
 * Paths are JSON Pointers relative to the flattened root, whose path and key
 * are empty and whose depth is zero. Object keys are member names; array keys
 * are decimal indices. Null and container nodes have no scalar value.
 * No data refers back to the source document.
 */
struct FlatTreeNode {
    std::string path;
    std::string key;
    std::size_t depth = 0;
    KeyType type = KeyType::null;
    std::optional<SimpleValue> value;
    std::size_t childCount = 0;
};
} // namespace Nebulite::Data::JsonMetadata
#endif // NEBULITE_DATA_DOCUMENT_JSONMETADATA_HPP
