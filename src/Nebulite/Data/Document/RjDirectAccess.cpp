//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <complex>
#include <cstddef>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// External
#include <rapidjson/document.h>
#include <rapidjson/error/error.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/rapidjson.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

// Nebulite
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Data/Document/SimpleValue.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"
#include "Nebulite/Utility/Io/Capture.hpp"
#include "Nebulite/Utility/Sort.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Data::RjDirectAccess {

//------------------------------------------
// Converter

std::optional<SimpleValue> getSimpleValue(rapidjson::Value const* val) {
    // Integers
    if (val->IsInt())    return val->GetInt();
    if (val->IsInt64())  return val->GetInt64();
    if (val->IsUint())   return val->GetUint();
    if (val->IsUint64()) return val->GetUint64();
    if (val->IsDouble()) return val->GetDouble();
    if (val->IsString()) return std::string(val->GetString(), val->GetStringLength());
    if (val->IsBool())   return val->GetBool();
    // Convert directly unsupported types to double or float if possible
    if (val->IsLosslessDouble()) return val->GetDouble();
    if (val->IsLosslessFloat())  return val->GetDouble();
    if (val->IsFloat())  return val->GetDouble();
    return  std::nullopt;
}

std::string_view stringView(rapidjson::Value const& value) {
    return {value.GetString(), value.GetStringLength()};
}

rapidjson::Value makeOwningString(std::string_view const text, rapidjson::Document::AllocatorType& allocator) {
    return {text.data(), static_cast<rapidjson::SizeType>(text.size()), allocator};
}

//------------------------------------------
// Getter, Setter

void setComplex(rapidjson::Value* val, std::complex<double> const& value, rapidjson::Document::AllocatorType& allocator) {
    val->SetObject();
    val->AddMember(rapidjson::StringRef(complexRealMember), value.real(), allocator);
    val->AddMember(rapidjson::StringRef(complexImaginaryMember), value.imag(), allocator);
}

//------------------------------------------
// Array

void ensureArray(rapidjson::Value* val, rapidjson::Document::AllocatorType& allocator) {
    if (val->IsArray()) {
        return;
    }

    if (!val->IsNull()) {
        rapidjson::Value existingValue(std::move(*val));
        val->SetArray();
        val->PushBack(existingValue, allocator);
        return;
    }

    val->SetArray();
}

void setEmptyArray(rapidjson::Value* val) {
    val->SetArray();
}

void appendArray(rapidjson::Value* destination, rapidjson::Value* source, rapidjson::Document::AllocatorType& allocator, ArrayInsertion const insertion){
    ensureArray(destination, allocator);
    assert(destination->IsArray());
    if (source->IsArray() && insertion == ArrayInsertion::extend) {
        for (auto const& member : source->GetArray()) {
            rapidjson::Value copy;
            copy.CopyFrom(member, allocator);
            destination->PushBack(copy, allocator);
        }
    }
    else {
        rapidjson::Value copy;
        copy.CopyFrom(*source, allocator);
        destination->PushBack(copy, allocator);
    }
}

//------------------------------------------
// Document traversal

JsonMetadata::KeyType getKeyType(rapidjson::Value const& val) noexcept {
    if (val.IsNull()) return JsonMetadata::KeyType::null;
    if (val.IsArray()) return JsonMetadata::KeyType::array;
    if (val.IsObject()) return JsonMetadata::KeyType::object;
    return JsonMetadata::KeyType::value;
}

namespace {

/*
 * Flattening terminology:
 * - Node: one JSON value, represented by an owning FlatTreeNode in the output.
 * - Container: an object or array whose children are members or elements.
 * - Frame: traversal state for a non-empty container, tracking its output node
 *   index and next child. The stack's top frame is the active container.
 * - Key: an original member name or decimal array index.
 * - Path: a JSON Pointer relative to the root; tokens are its escaped keys.
 * - Depth: number of parent-child edges from the root, whose depth is zero.
 */

/**
 * @struct TreeTraversalFrame
 * @brief Tracks the next child of a container without recursive traversal.
 */
struct TreeTraversalFrame {
    rapidjson::Value const* value;
    std::size_t nodeIndex;
    std::size_t nextChild = 0;
    std::vector<rapidjson::Value::Member const*> members;
};

/**
 * @brief Creates traversal state with sorted references to object members.
 * @param value The source container, which must remain alive and unchanged during traversal.
 * @param nodeIndex The index of the container's node in the flattened output.
 * @return A frame starting at the first child; arrays are traversed directly by index.
 * @throws std::bad_alloc if allocating member references fails.
 * @throws std::length_error if the member list exceeds its maximum size.
 */
TreeTraversalFrame makeTreeFrame(rapidjson::Value const& value, std::size_t const nodeIndex) {
    TreeTraversalFrame frame{.value = &value, .nodeIndex = nodeIndex, .members = {}};
    if (value.IsObject()) {
        frame.members = value.GetObject()
            | std::views::transform([]([[clang::lifetimebound]] auto const& member) { return &member; })
            | std::ranges::to<std::vector>();
        std::ranges::sort(frame.members, Utility::Sort::caseSensitiveLess, [](auto const* member) {
            return std::string_view(member->name.GetString(), member->name.GetStringLength());
        });
    }
    return frame;
}

/**
 * @brief Retrieves the next child in traversal order and advances the frame.
 * @pre The frame has an unvisited child and its source remains alive and unchanged.
 * @param frame The container traversal state to advance.
 * @param[out] key The original member name or decimal array index.
 * @return A borrowed pointer to the child in the source container.
 * @throws std::bad_alloc if allocating the key fails.
 * @throws std::length_error if the key exceeds its maximum size.
 */
rapidjson::Value const* nextTreeChild(TreeTraversalFrame& frame, std::string& key) {
    if (frame.value->IsArray()) {
        auto const index = static_cast<rapidjson::SizeType>(frame.nextChild);
        ++frame.nextChild;
        key = std::to_string(index);
        return &(*frame.value)[index];
    }
    auto const* member = frame.members[frame.nextChild];
    ++frame.nextChild;
    key.assign(member->name.GetString(), member->name.GetStringLength());
    return &member->value;
}

/**
 * @brief Escapes a single JSON Pointer token according to RFC 6901.
 * @param token The unescaped member name or array index.
 * @return An owning string with '~' replaced by "~0" and '/' by "~1".
 * @throws std::bad_alloc if allocating the escaped string fails.
 * @throws std::length_error if the escaped string exceeds its maximum size.
 */
std::string escapePointerToken(std::string_view const token) {
    std::string escaped;
    escaped.reserve(token.size());
    for (char const character : token) {
        if (character == '~') {
            escaped += "~0";
        }
        else if (character == '/') {
            escaped += "~1";
        }
        else {
            escaped += character;
        }
    }
    return escaped;
}

/**
 * @brief Creates an owning flattened node from a JSON value and its tree position.
 * @param value The source value to classify and copy scalar data from.
 * @param path The escaped JSON Pointer relative to the flattened root.
 * @param key The original object member name or decimal array index.
 * @param depth The node's depth, with zero identifying the root.
 * @return A node with its type, direct child count, and optional scalar payload.
 *         Null and container nodes have no scalar payload.
 * @throws std::bad_alloc if copying a scalar string fails.
 * @throws std::length_error if a copied string exceeds its maximum size.
 */
JsonMetadata::FlatTreeNode makeTreeNode(rapidjson::Value const& value, std::string path, std::string key, std::size_t const depth) {
    std::size_t childCount = 0;
    if (value.IsObject()) {
        childCount = value.MemberCount();
    }
    else if (value.IsArray()) {
        childCount = value.Size();
    }
    return {
        .path = std::move(path),
        .key = std::move(key),
        .depth = depth,
        .type = getKeyType(value),
        .value = getSimpleValue(&value),
        .childCount = childCount,
    };
}

} // namespace

std::vector<JsonMetadata::FlatTreeNode> flattenTree(rapidjson::Value const& root) {
    // Include the root even when it is scalar, null, or an empty container.
    std::vector<JsonMetadata::FlatTreeNode> nodes;
    nodes.emplace_back(makeTreeNode(root, "", "", 0));

    // Frames track unfinished containers, replacing recursive calls with an explicit stack.
    std::vector<TreeTraversalFrame> frames;
    if (nodes.back().childCount != 0) {
        frames.emplace_back(makeTreeFrame(root, 0));
    }

    while (!frames.empty()) {
        auto& frame = frames.back();

        // Once all children are visited, resume the parent container.
        if (frame.nextChild == nodes[frame.nodeIndex].childCount) {
            frames.pop_back();
            continue;
        }

        // Visit arrays by index and objects through the frame's sorted member references.
        // Derive the child's position from its parent; depth does not depend on path characters.
        std::string key;
        auto const* child = nextTreeChild(frame, key);
        auto const path = nodes[frame.nodeIndex].path + "/" + escapePointerToken(key);
        auto const depth = nodes[frame.nodeIndex].depth + 1;
        nodes.emplace_back(makeTreeNode(*child, path, std::move(key), depth));

        // Descend before visiting siblings, producing parent-first, depth-first output.
        if (nodes.back().childCount != 0) {
            frames.emplace_back(makeTreeFrame(*child, nodes.size() - 1));
        }
    }
    return nodes;
}

namespace {

rapidjson::Value* traverseIntoObject(std::string_view const member, [[clang::lifetimebound]] rapidjson::Value* current) {
    if (member.empty()) return current;
    if (!current->IsObject()) {
        return nullptr;
    }
    auto const memberValue = rapidjson::Value{
        rapidjson::StringRef(member.data(), member.size())
    };
    auto const it = current->FindMember(memberValue);
    if (it == current->MemberEnd()) {
        return nullptr;
    }
    return &it->value;
}

rapidjson::Value* traverseIntoArray(std::string_view& keyView, rapidjson::Value* current) {
    // Find closing character
    auto const closeBracket = keyView.find(SpecialCharacter::arrayClose);
    if (closeBracket == std::string_view::npos) {
        // Malformed key - missing closing character
        return nullptr;
    }

    // Extract index string between open and close array character
    auto const index = Utility::Convert::Cast::String::to<unsigned int>(keyView.substr(1, closeBracket - 1));
    if (!index.has_value()) {
        return nullptr; // invalid number
    }

    // Make sure current is an array
    if (!current->IsArray()) {
        return nullptr;
    }

    // Check if array size is high enough
    if (current->Size() <= index.value()) {
        return nullptr;
    }

    // Remove processed '[index]'
    keyView.remove_prefix(closeBracket + 1);
    return &(*current)[index.value()];
}

/**
 * @brief Extracts the next member of a key from a dot/bracket notation key string.
 *        Moves keyView forward past the extracted part.
 * @param keyView View to extract from and modify.
 * @return The extracted member as a std::string.
 *         If the next part is an array index (e.g. "[11]"), the extracted member will be empty.
 *         If the next part is a named array (e.g. "array[11]"), the extracted member will be "array".
 */
std::string_view popMember(std::string_view& keyView) {
    auto const nextSep = keyView.find_first_of(SpecialCharacter::dotAndArrayOpen);
    auto const extracted = keyView.substr(0, nextSep);

    if (nextSep == std::string_view::npos) {
        keyView.remove_prefix(keyView.size());
    } else {
        keyView.remove_prefix(nextSep);

        if (keyView.starts_with(SpecialCharacter::dot)) {
            keyView.remove_prefix(1);
        }
    }

    return extracted; // NOLINT
}

} // namespace

rapidjson::Value* traversePath(std::string_view const key, rapidjson::Value& val) {
    rapidjson::Value* current = &val;
    std::string_view keyView(key);

    while (!keyView.empty()) {
        // Extract next member, if available
        auto const member = popMember(keyView);

        // Handle object key part if non-empty
        current = traverseIntoObject(member, current);
        if (!current) return nullptr;

        // Check if next part is an array index and handle it
        while (!keyView.empty() && keyView[0] == SpecialCharacter::arrayOpen) {
            current = traverseIntoArray(keyView, current);
            if (!current) return nullptr;
        }

        // Skip any dot separators before the next iteration
        while (!keyView.empty() && keyView[0] == SpecialCharacter::dot) {
            keyView.remove_prefix(1);
        }
    }
    return current;
}

TraverseResult traverseToParent(std::string_view const keyStr, rapidjson::Value& root) {
    auto const lastDot = keyStr.find_last_of(SpecialCharacter::dot);
    if (auto const lastBracket = keyStr.find_last_of(SpecialCharacter::arrayOpen); lastBracket != std::string::npos && (lastDot == std::string::npos || lastBracket > lastDot)) {
        // Last access is array index: var.subVar[2] or var[2]
        auto const openBracket = keyStr.find_last_of(SpecialCharacter::arrayOpen);
        if (auto const closeBracket = keyStr.find_last_of(SpecialCharacter::arrayClose); openBracket != std::string::npos && closeBracket != std::string::npos && closeBracket > openBracket) {
            auto const parentPath = keyStr.substr(0, openBracket);
            auto const indexStr = keyStr.substr(openBracket + 1, closeBracket - openBracket - 1);

            auto const idx = Utility::Convert::Cast::String::to<int>(indexStr);
            if (!idx.has_value()){ // Invalid index
                return {
                    .parent=nullptr,
                    .poppedMember="",
                    .poppedIndex=-1,
                };
            }
            if (parentPath.empty()) { // Parent is root
                return {
                    .parent=&root,
                    .poppedMember="",
                    .poppedIndex=idx.value(),
                };
            }
            return {
                .parent=traversePath(parentPath, root),
                .poppedMember="",
                .poppedIndex=idx.value(),
            };
        }
    }
    if (lastDot != std::string::npos) {
        // Last access is object member: var.subVar.finalKey
        return {
            .parent=traversePath(keyStr.substr(0, lastDot), root),
            .poppedMember=keyStr.substr(lastDot + 1),
            .poppedIndex=-1,
        };
    }
    return {
        .parent=nullptr,
        .poppedMember="",
        .poppedIndex=-1,
    };
}

namespace {

rapidjson::Value* ensurePathIntoObject(std::string_view const member, [[clang::lifetimebound]] rapidjson::Value* current, rapidjson::Document::AllocatorType& allocator) {
    if (member.empty()) return current;
    if (!current->IsObject()) current->SetObject();

    rapidjson::Value const lookup(rapidjson::StringRef(member.data(), member.size()));
    auto const it = current->FindMember(lookup);
    if (it != current->MemberEnd()) {
        return &it->value;
    }

    rapidjson::Value key;
    key.SetString(member.data(), static_cast<unsigned int>(member.size()), allocator);
    current->AddMember(
        key,
        rapidjson::Value(rapidjson::kObjectType),
        allocator
    );
    return &current->MemberEnd()[-1].value;
}

rapidjson::Value* ensurePathIntoArray(std::string_view& keyView, rapidjson::Value* current, rapidjson::Document::AllocatorType& allocator) {
    // Find closing character
    auto const closeBracket = keyView.find(SpecialCharacter::arrayClose);
    if (closeBracket == std::string_view::npos) {
        // Malformed key - missing closing character
        return nullptr;
    }

    // Extract index string between open and close array character
    auto const index = Utility::Convert::Cast::String::to<unsigned int>(keyView.substr(1, closeBracket - 1));
    if (!index.has_value()) {
        return nullptr; // invalid number
    }

    // Make sure current is an array
    if (!current->IsArray()) {
        current->SetArray();
    }

    // Expand array if needed
    while (current->Size() <= index.value()) {
        rapidjson::Value emptyObj(rapidjson::kObjectType);
        current->PushBack(emptyObj, allocator);
    }

    // Remove processed '[index]'
    keyView.remove_prefix(closeBracket + 1);
    return &(*current)[index.value()];
}

} // namespace

rapidjson::Value* ensurePath(std::string_view const key, [[clang::lifetimebound]] rapidjson::Value& val, rapidjson::Document::AllocatorType& allocator) {
    rapidjson::Value* current = &val;
    std::string_view keyView(key);

    while (!keyView.empty()) {
        // Extract next member, if available
        auto const member = popMember(keyView);

        // Walk into the next member, creating objects as needed
        current = ensurePathIntoObject(member, current, allocator);
        if (!current) return nullptr;

        // Now handle zero or more array indices if they appear next
        while (!keyView.empty() && keyView[0] == SpecialCharacter::arrayOpen) {
            current = ensurePathIntoArray(keyView, current, allocator);
            if (!current) return nullptr;
        }

        // If next character is dot, skip it and continue
        if (!keyView.empty() && keyView[0] == SpecialCharacter::dot) {
            keyView.remove_prefix(1);
        }
    }

    return current;
}

//------------------------------------------
// Serialization/Deserialization

std::string serialize(rapidjson::Document const& doc, SerializationType type) {
    // Determine writer type
    rapidjson::StringBuffer buffer;

    switch (type) {
    case SerializationType::pretty: {
        rapidjson::PrettyWriter writer(buffer);

        // If root is not object or array, wrap root as object/array
        if (!doc.IsObject() && !doc.IsArray()) {
            rapidjson::Document tmp;
            tmp.SetObject();
            rapidjson::Value sortedRoot = sortRecursive(doc, tmp.GetAllocator());
            tmp.Swap(sortedRoot);
            tmp.Accept(writer);
        } else {
            rapidjson::Document sortedDoc;
            sortedDoc.SetObject();
            rapidjson::Value sortedRoot = sortRecursive(doc, sortedDoc.GetAllocator());
            sortedDoc.Swap(sortedRoot);
            sortedDoc.Accept(writer);
        }
        break;
    }
    case SerializationType::compact: {
        rapidjson::Writer writer(buffer);

        if (!doc.IsObject() && !doc.IsArray()) {
            rapidjson::Document tmp;
            tmp.SetObject();
            rapidjson::Value sortedRoot = sortRecursive(doc, tmp.GetAllocator());
            tmp.Swap(sortedRoot);
            tmp.Accept(writer);
        } else {
            rapidjson::Document sortedDoc;
            sortedDoc.SetObject();
            rapidjson::Value sortedRoot = sortRecursive(doc, sortedDoc.GetAllocator());
            sortedDoc.Swap(sortedRoot);
            sortedDoc.Accept(writer);
        }
        break;
    }
    default:
        std::unreachable();
    }

    return buffer.GetString();
}

std::string serialize(rapidjson::Value const& val, SerializationType const type) {
    rapidjson::Document tempDoc;
    tempDoc.SetObject(); // Required before Swap or adding values
    rapidjson::Value sortedVal = sortRecursive(val, tempDoc.GetAllocator());
    tempDoc.Swap(sortedVal); // Efficiently replace contents
    return serialize(tempDoc, type);
}

void deserialize(rapidjson::Document& doc, std::string_view const serialOrLink) {
    // Check if the input is already a serialized JSON string
    if (isJsonOrJsonc(serialOrLink)) {
        deserializeFromJson(doc, serialOrLink);
    }
    // If not, treat it as a file path
    else {
        // Better than a manual getDocString, as this would create a temporary string.
        Global::instance().getDocCache().copy(doc, serialOrLink);
    }
}

void deserializeFromJson(rapidjson::Document& doc, std::string_view json){
    assert(isJsonOrJsonc(json) && "Input string is not valid JSON or JSONC format.");
    auto const serial = rapidjson::StringRef(json.data(), json.size());
    doc.SetObject(); // Empty the document before parsing
    if (rapidjson::ParseResult const res = doc.Parse<rapidjsonParseFlags>(serial); !res) {
        Global::capture().error.println("JSON Parse Error at offset ", res.Offset(), ". String is:");
        Global::capture().error.println(json);
    }
}

//------------------------------------------
// Helper functions

rapidjson::Value sortRecursive(rapidjson::Value const& value, rapidjson::Document::AllocatorType& allocator) {
    if (value.IsObject()) {
        // Sort object keys
        std::vector<std::pair<std::string, rapidjson::Value const*>> members;
        for (auto itr = value.MemberBegin(); itr != value.MemberEnd(); ++itr) {
            members.emplace_back(std::string(itr->name.GetString(), itr->name.GetStringLength()), &itr->value);
        }
        std::ranges::sort(
            members,
            Utility::Sort::caseSensitiveLess,
            []([[clang::lifetimebound]] auto const& member) -> std::string const& {
                return member.first;
            }
        );
        rapidjson::Value sortedObj(rapidjson::kObjectType);
        for (auto const& [key, unsortedValue] : members) {
            rapidjson::Value name(key.data(), static_cast<rapidjson::SizeType>(key.size()), allocator);
            rapidjson::Value sortedVal = sortRecursive(*unsortedValue, allocator);
            sortedObj.AddMember(name, sortedVal, allocator);
        }
        return sortedObj;
    }
    if (value.IsArray()) {
        // Preserve array order; sort internal objects if any
        rapidjson::Value newArr(rapidjson::kArrayType);
        for (auto const& v : value.GetArray()) {
            newArr.PushBack(sortRecursive(v, allocator), allocator);
        }
        return newArr;
    }
    // Primitive value: return a deep copy
    return {value, allocator};
}

bool isJsonOrJsonc(std::string_view const str) {
    rapidjson::Document doc;
    auto const serial = rapidjson::StringRef(str.data(), str.size());
    return !doc.Parse<rapidjsonParseFlags>(serial).HasParseError();
}

//------------------------------------------
// Member management

void empty(rapidjson::Document& doc) {
    doc.SetNull();
}

void removeMember(std::string_view const key, rapidjson::Value& val) {
    // Edge case: empty key
    if (key.empty()) {
        // Remove entire document content
        val.SetNull();
        return;
    }

    // Handle simple case: direct member of root document
    if (key.find_first_of(SpecialCharacter::dotAndArrayOpen) == std::string_view::npos) {
        if (rapidjson::Value const member(rapidjson::StringRef(key.data(), key.size())); val.HasMember(member)) {
            val.RemoveMember(member);
        }
        return;
    }

    // For complex paths, find the parent and final key/index

    // Now we find the parent value to delete the child from:
    // - parent.child
    // - parent[index]
    // - parent.child[index]
    // Remove the final key/index from parent
    if (auto [parent, poppedMember, poppedIndex] = traverseToParent(key, val); parent != nullptr) {
        if (poppedIndex >= 0) {
            // Remove an array element
            if (!poppedMember.empty()) {
                rapidjson::Value const finalKey(rapidjson::StringRef(poppedMember.data(), poppedMember.size()));
                parent[poppedIndex].RemoveMember(finalKey);
            // NOLINTNEXTLINE
            } else if (parent->IsArray() && poppedIndex < static_cast<int>(parent->Size())) {
                parent->Erase(parent->Begin() + poppedIndex);
            }
        } else if (!poppedMember.empty()) {
            // Remove object member
            if (rapidjson::Value const finalKey(rapidjson::StringRef(poppedMember.data(), poppedMember.size())); parent->IsObject() && parent->HasMember(finalKey)) {
                parent->RemoveMember(finalKey);
            }
        }
    }
}

bool isValidKey(std::string_view key) {
    while (!key.empty()) {
        // Extract current key part (object key)
        // Validate object key part if non-empty
        if (auto const member = popMember(key); !member.empty() && member.find_first_of(SpecialCharacter::arrayOpenAndClose) != std::string_view::npos) {
            return false; // Invalid character found
        }

        // Now handle zero or more array indices if they appear next
        while (!key.empty() && key[0] == SpecialCharacter::arrayOpen) {
            // Find closing character
            auto const closeBracket = key.find(SpecialCharacter::arrayClose);
            if (closeBracket == std::string_view::npos) {
                return false; // Malformed key - missing closing character
            }

            // Extract index string between open and close character
            if (std::string_view const idxStr = key.substr(1, closeBracket - 1); !Utility::StringHandler::isNumber(idxStr)) {
                return false; // invalid number
            }

            // Remove processed '[index]'
            key.remove_prefix(closeBracket + 1);
        }

        // If next character is dot, skip it and continue
        if (!key.empty() && key[0] == SpecialCharacter::dot) {
            key.remove_prefix(1);
        }
    }
    return true;
}

std::vector<std::string> listAvailableMembers(rapidjson::Value const& val){
    std::vector<std::string> keys;
    if (val.IsArray()) {
        // Generate a list of array keys: [0], [1], ...
        auto const arrSize = val.Size();
        keys.reserve(arrSize);
        for (std::size_t i = 0; i < arrSize; ++i) {
            keys.emplace_back(SpecialCharacter::arrayOpen + std::to_string(i) + SpecialCharacter::arrayClose);
        }
        // Note: array keys are inherently ordered by index, no need to sort
        //       If we were to sort, this would cause issues as "[10]" would come before "[2]"
    }
    else if (val.IsObject()) {
        // Generate a list of object member keys
        for (auto itr = val.MemberBegin(); itr != val.MemberEnd(); ++itr) {
            keys.emplace_back(itr->name.GetString());
        }

        // Sort keys alphabetically
        std::ranges::sort(keys, Utility::Sort::caseSensitiveLess);
    }

    // For any other type, we return an empty list
    return keys;
}

} // namespace Nebulite::Data::RjDirectAccess
