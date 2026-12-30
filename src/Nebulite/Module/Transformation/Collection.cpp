//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cstddef>
#include <cstdint> // NOLINT
#include <ranges>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Module/Transformation/Collection.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Ranges.hpp"

//------------------------------------------
namespace Nebulite::Module::Transformation {

void Collection::bindTransformations() {
    bindTransformation(&Collection::map, mapName, mapDesc);
    bindTransformation(&Collection::get, getName, getDesc);
    bindTransformation(&Collection::listMembers, listMembersName, listMembersDesc);
    bindTransformation(&Collection::listMembersAndValues, listMembersAndValuesName, listMembersAndValuesDesc);
    bindTransformation(&Collection::flattenTree, flattenTreeName, flattenTreeDesc);
    bindTransformation(&Collection::enumerate, enumerateName, enumerateDesc);
    bindTransformation(&Collection::enumerateInline, enumerateInlineName, enumerateInlineDesc);
    bindTransformation(&Collection::bundle, bundleName, bundleDesc);
    bindTransformation(&Collection::bind, bindName, bindDesc);
}

bool Collection::map(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc) {
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::array) {
        auto const key = rootKey.addIndex(0);
        jsonDoc.moveMember(rootKey, key);
    }

    // Now we expect an array
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::array) {
        return false; // still not an array, something went wrong
    }

    auto const arraySize = jsonDoc.memberSize(rootKey);
    for (std::uint32_t idx = 0; idx < arraySize; ++idx) {
        if (!jsonDoc.onNarrowScope(idx, [&](Data::JsonScope& narrowed) { return narrowed.transform(args); })) {
            return false;
        }
    }
    return true;
}

bool Collection::get(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc) {
    if (args.size() != 2) {
        return false;
    }
    auto const& key = rootKey.addMember(args[1]);
    Data::Json const subDoc = jsonDoc.getSubDoc(key);
    jsonDoc.setSubDoc(rootKey, subDoc);
    return true;
}

bool Collection::listMembers(Data::JsonScope& jsonDoc){
    jsonDoc.insertArray(
        rootKey,
        jsonDoc.listAvailableMembers(rootKey)
    );
    return true;
}

bool Collection::listMembersAndValues(Data::JsonScope& jsonDoc){
    auto const membersAndKeys = jsonDoc.listAvailableMembersAndKeys(rootKey);
    auto const members = membersAndKeys
        | std::views::transform([]([[clang::lifetimebound]] auto const& memberAndKey) -> auto const& {
              return memberAndKey.member;
          });

    auto const keys = membersAndKeys
        | std::views::transform([]([[clang::lifetimebound]] auto const& memberAndKey) -> auto const& {
              return memberAndKey.key;
          });

    // Copy values
    auto const values = keys
        | std::views::transform([&](auto const& key) {
              return jsonDoc.getSubDoc(key);
          })
        | std::ranges::to<std::vector>();

    // Reinsert, enumerated
    jsonDoc.removeMember(rootKey);
    jsonDoc.setEmptyArray(rootKey);
    std::ranges::for_each(
        members | Utility::Ranges::enumerate,
        [&](auto const& enumeratedMember) {
            auto const& [index, member] = enumeratedMember;
            auto const key1 = rootKey.addIndex(index).addMember("key");
            auto const key2 = rootKey.addIndex(index).addMember("value");
            jsonDoc.set<std::string>(key1,member);
            jsonDoc.setSubDoc(key2, values[index]);
        }
    );
    return true;
}

bool Collection::flattenTree(Data::JsonScope& jsonDoc) {
    auto const nodes = jsonDoc.flattenTree(rootKey);
    using Node = Data::JsonMetadata::FlatTreeNode;
    /**
     * @struct MappedNodeFields
     * @brief Expected layout of the metadata fields mapped below.
     */
    struct MappedNodeFields {
        decltype(Node::path) path;
        decltype(Node::key) key;
        decltype(Node::depth) depth;
        decltype(Node::type) type;
        decltype(Node::value) value;
        decltype(Node::childCount) childCount;
    };
    // Best-effort guard: new fields that fit into existing padding are not detected.
    static_assert(
        sizeof(Node) == sizeof(MappedNodeFields),
        "FlatTreeNode layout changed; update the flattenTree member mappings and size guard."
    );
    jsonDoc.insertArray(
        rootKey,
        nodes,
        std::pair{"path", &Node::path},
        std::pair{"key", &Node::key},
        std::pair{"depth", &Node::depth},
        std::tuple{"type", &Node::type, Data::JsonMetadata::toString},
        std::pair{"value", &Node::value},
        std::pair{"childCount", &Node::childCount}
    );
    return true;
}

bool Collection::enumerateInline(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc){
    if (args.size() != 2) return false;
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::array) return false;
    auto const& indexKey = args.at(1);
    std::ranges::for_each(
        std::views::iota(std::size_t{0}, jsonDoc.memberSize(rootKey)),
        [&](std::size_t const i) {
            auto const key = rootKey.addIndex(i).addMember(indexKey);
            jsonDoc.set(key, i);
        }
    );
    return true;
}

bool Collection::enumerate(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc){
    if (args.size() != 1) return false;
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::array) return false;
    Data::Json tmp;
    std::ranges::for_each(
        std::views::iota(std::size_t{0}, jsonDoc.memberSize(rootKey)),
        [&](std::size_t const i) {
            auto const key = rootKey.addIndex(i);
            tmp.set<std::size_t>(key.addIndex(0).toString(), i);
            tmp.setSubDoc(key.addIndex(1).toString(), jsonDoc.getSubDoc(key));
        }
    );
    jsonDoc.setSubDoc(rootKey, tmp);
    return true;
}

// Obj->Array: bundle
bool Collection::bundle(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc) {
    if (args.size() < 2) {
        return false;
    }
    Data::Json tmp;
    for (auto [idx, key] : args.subspan(1) | Utility::Ranges::enumerate) {
        auto element = jsonDoc.getSubDoc(rootKey.addMember(key));
        if (element.memberType("") == Data::JsonMetadata::KeyType::null) { // Default to empty object instead of null
            element.setEmptyObject("");
        }
        tmp.setSubDoc(rootKey.addIndex(idx).toString(), element);
    }
    jsonDoc.setSubDoc(rootKey, tmp);
    return true;
}

// Array->Obj: bind
bool Collection::bind(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc){
    if (args.size() < 2) {
        return false;
    }
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::array) {
        return false;
    }
    Data::Json tmp;
    for (auto [idx, key] : args.subspan(1) | Utility::Ranges::enumerate) {
        auto element = jsonDoc.getSubDoc(rootKey.addIndex(idx));
        if (element.memberType("") == Data::JsonMetadata::KeyType::null) { // Default to empty object instead of null
            element.setEmptyObject("");
        }
        tmp.setSubDoc(key, element);
    }
    jsonDoc.setSubDoc(rootKey, tmp);
    return true;
}

} // namespace Nebulite::Module::Transformation
