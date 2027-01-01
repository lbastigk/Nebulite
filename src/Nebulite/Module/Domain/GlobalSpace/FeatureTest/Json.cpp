//------------------------------------------
// Includes

// Standard library
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint> // NOLINT
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

// External
#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonCache.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/PathHasher.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Data/Document/ScopedKeyView.hpp"
#include "Nebulite/Math/Equality.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/Json.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

namespace {
struct Row {
    int x;
    std::string name;
    std::string_view label;
    bool active;
    double weight;
    std::uint64_t count;
};
struct Unsupported {
    std::vector<int> values;
};
using Data::RjDirectAccess::ArrayMemberMapping;
using Data::RjDirectAccess::ArrayMemberValue;
static_assert(ArrayMemberMapping<Row, decltype(std::pair{"x", &Row::x})>);
static_assert(!ArrayMemberMapping<Row, decltype(std::pair{"x", 1})>);
static_assert(!ArrayMemberMapping<Row, decltype(std::pair{"values", &Unsupported::values})>);
static_assert(!ArrayMemberMapping<Unsupported, decltype(std::pair{"values", &Unsupported::values})>);
static_assert(ArrayMemberMapping<Unsupported, decltype(std::tuple{
    "count", &Unsupported::values, [](std::vector<int> const& values) { return values.size(); }
})>);
static_assert(!ArrayMemberMapping<Row, decltype(std::tuple{"x"})>);
static_assert(!ArrayMemberMapping<Row, int>);
static_assert(!ArrayMemberMapping<Row, decltype(std::tuple{
    "x", &Row::x, [](std::string const& value) { return value; }
})>);
static_assert(!ArrayMemberMapping<Row, decltype(std::tuple{
    "x", &Row::x, [](int const value) { return std::vector{value}; }
})>);
static_assert(!ArrayMemberValue<Data::JsonMetadata::KeyType>);
static_assert(!ArrayMemberValue<std::optional<Data::JsonMetadata::KeyType>>);
static_assert(!ArrayMemberMapping<Row, decltype(std::tuple{
    "x", &Row::x, [](int) { return Data::JsonMetadata::KeyType::value; }
})>);

void testDirectMappedArray(std::array<Row, 2>& rows) {
    rapidjson::Document raw(rapidjson::kNumberType);
    {
        std::string const memberName = "position.x";
        std::string const prefix = "x=";
        Data::RjDirectAccess::insertArray(
            &raw, rows, raw.GetAllocator(),
            std::pair{memberName, &Row::x},
            std::pair{"name", &Row::name},
            std::pair{"label", &Row::label},
            std::pair{"active", &Row::active},
            std::pair{"weight", &Row::weight},
            std::pair{"count", &Row::count},
            std::tuple{"xText", &Row::x, [&prefix](int const x) { return prefix + std::to_string(x); }}
        );
    }
    rows[0].name.assign("changed");
    if (!raw.IsArray() || raw.Size() != 2 || raw[0].MemberCount() != 7
        || !raw[0].HasMember("position.x") || raw[0]["position.x"].GetInt64() != -4
        || std::string_view(raw[0]["name"].GetString(), raw[0]["name"].GetStringLength()) != std::string_view("a\0b", 3)
        || std::string_view(raw[0]["label"].GetString()) != "first"
        || std::string_view(raw[0]["xText"].GetString()) != "x=-4"
        || std::string_view(raw[1]["xText"].GetString()) != "x=9"
        || !raw[0]["active"].GetBool() || raw[1]["active"].GetBool()
        || !Math::isEqual(raw[0]["weight"].GetDouble(), 1.5)
        || raw[0]["count"].GetUint64() != std::numeric_limits<std::uint64_t>::max()) {
        throw std::logic_error("Mapped array insertion did not preserve fields, types, or string ownership");
    }
}

void testScopedMappedArray(std::array<Row, 2>& rows) {
    Data::Json json;
    json.set("nested.items[0].x", 100);
    json.set("nested.items[1].x", 200);
    json.set("nested.sibling", 300);
    auto const* first = json.getStableDoublePointer("nested.items[0].x");
    auto const* second = json.getStableDoublePointer("nested.items[1].x");
    auto& scope = json.shareManagedScope("nested.");
    scope.insertArray(Data::ScopedKeyView("items"), rows, std::pair{"x", &Row::x});
    if (json.memberSize("nested.items") != 2 || !Math::isEqual(*first, -4.0) || !Math::isEqual(*second, 9.0)
        || json.get<int>("nested.sibling") != 300) {
        throw std::logic_error("Scoped mapped array insertion did not synchronize cached fields");
    }

    rows[0].x = -19;
    json.insertArray("nested.items", std::span(rows).first(1), std::pair{"x", &Row::x});
    if (json.memberSize("nested.items") != 1 || !Math::isEqual(*first, -19.0) || !Math::isZero(*second)) {
        throw std::logic_error("Mapped array replacement did not truncate and synchronize cached children");
    }

    scope.insertArray(Data::ScopedKey("items"), std::span<Row const>{}, std::pair{"x", &Row::x});
    if (json.memberType("nested.items") != Data::JsonMetadata::KeyType::array || json.memberSize("nested.items") != 0 || !Math::isZero(*first)) {
        throw std::logic_error("Empty mapped array insertion did not clear the array and cached children");
    }
}

void testSignatureCollisions() {
    Data::Json json;
    json.deserialize(R"({"apple":{"leaf":1},"items":[{"leaf":2}]})");
    // These paths have colliding signatures but would fail if incorrectly flushed into the document.
    *json.getStableDoublePointer("angle[18446744073709551616].leaf") = 10;
    *json.getStableDoublePointer("items[3844][18446744073709551616].leaf") = 20;
    if (json.getSubDoc("apple.leaf").get<int>("") != 1 || json.getSubDoc("items[0].leaf").get<int>("") != 2) {
        throw std::logic_error("Signature collisions changed partial flush selection");
    }

    Data::Json synchronized;
    synchronized.deserialize(R"({"container":{"apple":{"leaf":1},"items":[{"leaf":2}]}})");
    auto constexpr memberSibling = "container.angle[18446744073709551616].leaf";
    auto constexpr arraySibling = "container.items[3844][18446744073709551616].leaf";
    (void)synchronized.getStableDoublePointer(memberSibling);
    (void)synchronized.getStableDoublePointer(arraySibling);
    Data::Json replacement;
    replacement.deserialize(R"({"leaf":3})");
    synchronized.setSubDoc("container.apple", replacement);
    synchronized.setSubDoc("container.items[0]", replacement);
    if (synchronized.get<double>(memberSibling) != 0 || synchronized.get<double>(arraySibling) != 0) {
        throw std::logic_error("Signature collisions invalidated unrelated derived cache entries");
    }
}

void testSignatureFallback() {
    Data::Json aliases;
    aliases.deserialize(R"({"items":[{"leaf":1},{"leaf":2}]})");
    auto* const value = aliases.getStableDoublePointer("items[true].leaf");
    *value = 3;
    if (aliases.getSubDoc("items[true].leaf").get<int>("") != 3) {
        throw std::logic_error("Signature filtering rejected an existing non-decimal array index alias");
    }
    Data::Json replacement;
    replacement.deserialize(R"({"leaf":4})");
    aliases.setSubDoc("items[true]", replacement);
    if (!Math::isEqual(*value, 4.0)) {
        throw std::logic_error("Signature filtering prevented synchronization of a non-decimal array index alias");
    }

    Data::Json const invalid;
    auto* const missing = invalid.getStableDoublePointer("other[bad].leaf");
    if (invalid.memberType("other[bad].leaf") != Data::JsonMetadata::KeyType::null) {
        throw std::logic_error("Signature construction changed malformed-path read behavior");
    }
    *missing = 1;
    for (std::string_view const key : {"items[0]", "other[bad].leaf"}) {
        try {
            (void)invalid.getSubDoc(key);
        } catch (std::runtime_error const& error) {
            if (std::string_view(error.what()).starts_with("Failed to flush key to document: ")) {
                continue;
            }
            throw;
        }
        throw std::logic_error("Signature filtering hid a flush failure or narrowed an array-terminal parent scope");
    }
}

void testRelatedViewPhaseShift() {
    Data::JsonCache cache;
    for (std::size_t i = 0; i < 128; ++i) {
        cache.insert("scope" + std::to_string(i) + ".value", [](Data::CacheEntry& entry) { entry.setValueClean(1.0); });
    }
    for (std::size_t i = 0; i < 64; ++i) {
        for (std::size_t request = 0; request < 3; ++request) {
            (void)cache.relatedIndices("scope" + std::to_string(i));
        }
    }
    for (std::size_t pass = 0; pass < 8; ++pass) {
        for (std::size_t i = 64; i < 128; ++i) {
            (void)cache.relatedIndices("scope" + std::to_string(i));
        }
    }
    for (std::size_t i = 64; i < 128; ++i) {
        auto const indices = cache.existingRelatedIndices("scope" + std::to_string(i));
        if (!indices || indices->size() != 1 || cache.entryAt(indices->front()).first != "scope" + std::to_string(i) + ".value") {
            throw std::logic_error("Stale admitted scopes starved the replacement working set");
        }
    }
}

void testRelatedViewBudget() {
    Data::Json json;
    for (std::size_t i = 0; i < 4097; ++i) {
        json.set("large.value" + std::to_string(i), 0.0);
    }
    auto* const last = json.getStableDoublePointer("large.value4096");
    *last = 7.0;
    if (json.getSubDoc("large.value4096").get<double>("") != 7.0) {
        throw std::logic_error("Oversized membership fallback lost a tail pointer write");
    }
    Data::JsonCache cache;
    for (std::size_t i = 0; i < 4097; ++i) {
        cache.insert("large.value" + std::to_string(i), [](Data::CacheEntry& entry) { entry.setValueClean(0.0); });
    }
    for (std::size_t i = 0; i < 4; ++i) {
        if (cache.relatedIndices("large")) {
            throw std::logic_error("An oversized scope retained an indexed membership view");
        }
    }
}

void testRelatedViewReturningScopes() {
    Data::JsonCache cache;
    for (std::size_t i = 0; i < 64; ++i) {
        auto const parent = "scope" + std::to_string(i);
        cache.insert(parent + ".value", [](Data::CacheEntry& entry) { entry.setValueClean(1.0); });
        for (std::size_t request = 0; request < 3; ++request) {
            (void)cache.relatedIndices(parent);
        }
    }
    for (std::size_t request = 0; request < 256; ++request) {
        (void)cache.relatedIndices("scope0");
    }
    (void)cache.relatedIndices("new");
    (void)cache.relatedIndices("scope1");
    if (!cache.existingRelatedIndices("scope2")) {
        throw std::logic_error("Returning scopes caused cascading stale-view evictions");
    }
}

void testCachedRawPrefix() {
    Data::Json json;
    for (std::size_t i = 0; i < 256; ++i) {
        json.set("other.value" + std::to_string(i), 0.0);
    }
    json.set("scope.nodeExtra", 1.0);
    (void)json.getStableDoublePointer("scope.node");
    for (std::size_t i = 0; i < 3; ++i) {
        (void)json.memberType("scope.nodeExtra");
    }
    if (json.get<double>("scope.node")) {
        throw std::logic_error("Indexed descendant checks narrowed raw member-prefix semantics");
    }
    *json.getStableDoublePointer("scope.nodeExtra") = 2.0;
    if (json.get<double>("scope.node") != 0.0) {
        throw std::logic_error("Indexed descendant checks included externally modified descendants");
    }
}

void testEmptyRelatedView() {
    Data::JsonCache const cache;
    (void)cache.relatedIndices("empty");
    (void)cache.relatedIndices("empty");
    auto const indices = cache.relatedIndices("empty");
    if (!indices || !indices->empty() || !cache.existingRelatedIndices("empty")) {
        throw std::logic_error("An empty related view was not retained for existing-only lookup");
    }
}

void testRelatedViews() {
    testRelatedViewPhaseShift();
    testRelatedViewBudget();
    testRelatedViewReturningScopes();
    testCachedRawPrefix();
    testEmptyRelatedView();
    Data::JsonCache cache;
    auto const insert = [&](std::string_view const key) {
        cache.insert(key, [](Data::CacheEntry& entry) { entry.setValueClean(1.0); });
    };
    auto const related = [](Data::JsonCache const& target, std::string_view const parent) {
        (void)target.relatedIndices(parent);
        (void)target.relatedIndices(parent);
        auto const indices = target.relatedIndices(parent);
        if (!indices) {
            throw std::logic_error("Repeated subtree requests did not admit a related view");
        }
        return indices.value();
    };
    insert("branch");
    insert("branch.value");
    insert("branchExtra.value");
    insert("branch[0]");
    for (std::size_t i = 0; i < 3; ++i) {
        if (cache.existingRelatedIndices("branch")) {
            throw std::logic_error("Existing-only lookup admitted a cold scope");
        }
    }
    if (cache.relatedIndices("branch")) {
        throw std::logic_error("A cold subtree request eagerly built a related view");
    }
    if (cache.relatedIndices("branch")) {
        throw std::logic_error("The second subtree request eagerly built a related view");
    }
    auto const admitted = cache.relatedIndices("branch");
    if (!admitted) {
        throw std::logic_error("The third subtree request did not admit a related view");
    }
    auto const initial = admitted.value();
    if (initial.size() != 2 || cache.entryAt(initial[0]).first != "branch.value" || cache.entryAt(initial[1]).first != "branch[0]") {
        throw std::logic_error("Related views confused exact parents, member boundaries, or arrays");
    }
    for (std::size_t i = 0; i < 512; ++i) {
        insert("other.value" + std::to_string(i));
    }
    insert("branch.appended");
    cache.deleteEntry("branch.value");
    if (related(cache, "branch").size() != 3) {
        throw std::logic_error("Related view lost appended or deleted entries after vector growth");
    }
    for (std::size_t i = 0; i < 80; ++i) {
        std::string const parent = "unused" + std::to_string(i);
        (void)cache.relatedIndices(parent);
        (void)cache.relatedIndices(parent);
    }
    if (!cache.relatedIndices("branch")) {
        throw std::logic_error("Cold subtree requests evicted a hot related view");
    }
    for (std::size_t i = 0; i < 80; ++i) {
        (void)related(cache, "warmUnused" + std::to_string(i));
    }
    if (related(cache, "branch").size() != 3) {
        throw std::logic_error("Related view eviction lost subtree membership");
    }
    Data::JsonCache moved(std::move(cache));
    if (related(moved, "branch").size() != 3) {
        throw std::logic_error("Moving a cache invalidated related indices");
    }
    moved.clear();
    moved.insert("branch.rebuilt", [](Data::CacheEntry& entry) { entry.setValueClean(2.0); });
    if (related(moved, "branch").size() != 1 || moved.entryAt(0).first != "branch.rebuilt") {
        throw std::logic_error("Clearing a cache retained stale related indices");
    }

    Data::Json json;
    for (std::size_t i = 0; i < 256; ++i) {
        json.set("other.value" + std::to_string(i), 0.0);
    }
    json.set("branch.value", 1.0);
    for (std::size_t i = 0; i < 3; ++i) {
        (void)json.memberType("branch.value");
    }
    json.set("branch.appended", 2.0);
    auto* const appended = json.getStableDoublePointer("branch.appended");
    *appended = 3.0;
    if (json.getSubDoc("branch.appended").get<double>("") != 3.0) {
        throw std::logic_error("A warmed flush view missed a newly appended pointer write");
    }
    Data::Json replacement;
    replacement.deserialize(R"({"value":4})");
    json.setSubDoc("branch", replacement);
    *appended = 5.0;
    Data::Json const movedJson(std::move(json));
    if (movedJson.getSubDoc("branch.appended").get<double>("") != 5.0) {
        throw std::logic_error("A warmed flush view lost a resurrected deleted entry after moving");
    }

    Data::Json copy;
    copy.setSubDoc("copiedValue", movedJson, "branch.appended");
    if (copy.get<double>("copiedValue") != 5.0) {
        throw std::logic_error("Copying a warmed source subtree lost its value");
    }
    copy.setSubDoc("duplicate", copy, "copiedValue");
    if (copy.get<double>("duplicate") != 5.0) {
        throw std::logic_error("Self-copying a subtree lost its value");
    }
}
} // namespace

Constants::Event Json::pathHashing() {
    namespace PathHasher = Data::PathHasher;
    std::array<std::pair<std::string_view, std::string_view>, 8> constexpr cases{
        {
            {"", ""},
            {"obj.array[0].element.sub", "oj3ay500~et7sb3"},
            {"a", "aa1"},
            {"[61][62][3843][3844]", "0Z~10~ZZ~00~"},
            {"[00062]", "10~"},
            {"[18446744073709551616]", "yg~"},
            {"~", "~~1"},
            {".a..b.", "aa1bb1"},
        },
    };
    for (auto const& [path, expected] : cases) {
        if (PathHasher::hash(path) != expected || PathHasher::tryHash(path) != expected) {
            throw std::logic_error("Incorrect path signature for: " + std::string(path));
        }
    }
    if (PathHasher::hash(std::string(62, 'a')) != "aa0" || PathHasher::hash(std::string(63, 'a')) != "aa1" || PathHasher::hash(std::string_view("a\0b", 3)) != "ab3" || PathHasher::hash("apple") != PathHasher::hash("angle")) {
        throw std::logic_error("Path signatures did not preserve byte lengths, modulo encoding, or expected collisions");
    }

    auto const child = PathHasher::hash("obj.array[0].element.sub");
    for (std::string_view const parent : {"obj", "obj.array", "obj.array[0]", "obj.array[0].element"}) {
        if (!child.starts_with(PathHasher::hash(parent))) {
            throw std::logic_error("Path signature rejected a related parent");
        }
    }
    if (child.starts_with(PathHasher::hash("obj.array[1]")) || PathHasher::hash("00") == PathHasher::hash("[0]")) {
        throw std::logic_error("Path signature failed to distinguish array indices or node kinds");
    }

    for (std::string_view const path : {"a[", "a[]", "a[-1]", "a[1x]", "a]", "[0", "a[1.2]"}) {
        if (PathHasher::tryHash(path)) {
            throw std::logic_error("PathHasher provided a signature for an unsupported array path");
        }
        try {
            (void)PathHasher::hash(path);
        } catch (std::invalid_argument const&) {
            continue;
        }
        throw std::logic_error("PathHasher accepted an invalid array path: " + std::string(path));
    }
    return Constants::Event::success;
}

Constants::Event Json::cacheFlushing() {
    testRelatedViews();
    testSignatureCollisions();
    testSignatureFallback();
    Data::Json json;
    json.deserialize(R"({"branch":{"value":1,"items":[2,3]},"branchExtra":{"value":4},"other":{"value":5}})");
    auto* const value = json.getStableDoublePointer("branch.value");
    auto* const item = json.getStableDoublePointer("branch.items[0]");
    auto* const sibling = json.getStableDoublePointer("branchExtra.value");
    auto* const other = json.getStableDoublePointer("other.value");
    auto* const missing = json.getStableDoublePointer("branch.missing");
    if (!json.getVariant("branch.items[1]")) {
        throw std::logic_error("Cache flushing fixture could not retrieve its array element");
    }
    for (std::size_t i = 0; i < 1024; ++i) {
        (void)json.getStableDoublePointer("unused.value" + std::to_string(i));
    }

    *value = 11;
    *item = 12;
    *sibling = 14;
    *other = 15;
    json.set("branch.items[1]", std::string("updated"));
    auto const branch = json.getSubDoc("branch.value").get<double>("");
    auto const items = json.getSubDoc("branch.items");
    if (branch != 11 || items.get<double>("[0]") != 12 || items.get<std::string>("[1]") != "updated" || json.memberType("branch.missing") != Data::JsonMetadata::KeyType::null) {
        throw std::logic_error("Partial flush lost pointer writes, dirty strings, or materialized an unchanged derived entry");
    }
    *missing = 16;
    auto const snapshot = json.getSubDoc("");
    if (snapshot.get<double>("branchExtra.value") != 14 || snapshot.get<double>("other.value") != 15 || snapshot.get<double>("branch.missing") != 16 || value != json.getStableDoublePointer("branch.value")) {
        throw std::logic_error("Root flush lost sibling writes, derived pointer writes, or stable pointer identity");
    }

    *value = 0.0;
    (void)json.getSubDoc("branch.value");
    *value = -0.0;
    auto const zero = json.getSubDoc("branch.value").get<double>("");
    if (!zero || !std::signbit(*zero)) {
        throw std::logic_error("Flush did not preserve signed zero");
    }
    auto constexpr nanBits = std::uint64_t{0x7ff8000000000042};
    *value = std::bit_cast<double>(nanBits);
    auto const nan = json.getSubDoc("branch.value").get<double>("");
    auto const repeatedNan = json.getSubDoc("branch.value").get<double>("");
    if (!nan || !repeatedNan || std::bit_cast<std::uint64_t>(*nan) != nanBits || std::bit_cast<std::uint64_t>(*repeatedNan) != nanBits) {
        throw std::logic_error("Repeated flushing did not preserve NaN payload bits");
    }

    Data::Json replacement;
    replacement.deserialize(R"({"value":21})");
    json.setSubDoc("branch", replacement);
    if (!Math::isEqual(*value, 21.0) || !Math::isZero(*item) || !Math::isZero(*missing)) {
        throw std::logic_error("Subtree replacement did not synchronize stable pointers");
    }
    *item = 22;
    if (json.getSubDoc("branch.items").get<double>("[0]") != 22) {
        throw std::logic_error("Flush did not resurrect a modified deleted entry");
    }
    Data::Json const moved(std::move(json));
    *value = 23;
    if (moved.getSubDoc("branch.value|add 1").get<double>("") != 24) {
        throw std::logic_error("Transformation did not flush a stable pointer write after moving the document");
    }
    return Constants::Event::success;
}

Constants::Event Json::jsonStructArray() {
    std::array rows{
        Row{.x = -4, .name = std::string("a\0b", 3), .label = "first", .active = true, .weight = 1.5, .count = std::numeric_limits<std::uint64_t>::max()},
        Row{.x = 9, .name = "second", .label = "last", .active = false, .weight = -2.5, .count = 0},
    };
    testDirectMappedArray(rows);
    testScopedMappedArray(rows);
    return Constants::Event::success;
}

Constants::Event Json::stringConversion() const {
    using namespace Data::RjDirectAccess;
    rapidjson::Document raw(rapidjson::kObjectType);
    std::string const expected("a\0b", 3);
    std::string source = expected;
    auto value = makeOwningString(source, raw.GetAllocator());
    source.assign("changed");
    std::string converted;
    convertFromJsonValue(value, converted, std::string{});
    auto const simple = getSimpleValue(&value);
    if (stringView(value) != expected || converted != expected
        || !simple || std::get<std::string>(*simple) != expected
    ) {
        domain.capture.error.println("JSON string helpers did not preserve ownership or embedded NUL bytes");
        return Constants::Event::error;
    }
    raw.AddMember(makeOwningString(expected, raw.GetAllocator()), value, raw.GetAllocator());
    auto const keys = listAvailableMembers(raw);
    auto const sorted = sortRecursive(raw, raw.GetAllocator());
    if (keys != std::vector{expected}
        || stringView(sorted.MemberBegin()->name) != expected
        || stringView(sorted.MemberBegin()->value) != expected
    ) {
        domain.capture.error.println("JSON member listing or sorting truncated embedded NUL bytes");
        return Constants::Event::error;
    }
    return Constants::Event::success;
}

Constants::Event Json::keyCombination(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() < 3) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (args.size() > 3) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }
    auto const key1 = args[1] == "<empty>" ? "" : args[1];
    auto const key2 = args[2] == "<empty>" ? "" : args[2];
    auto const key = Data::ScopedKey(key1).addMember(key2);
    domain.capture.log.println(key.view().toString());
    return Constants::Event::success;
}

Constants::Event Json::findParentKey(Utility::Args::SegmentedStringView const& args) const {
    auto const key = args.recombineSubspan(1);
    domain.capture.log.println(Data::Json::findParentKey(key));
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
