//------------------------------------------
// Includes

// Standard library
#include <array>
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
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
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
} // namespace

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
