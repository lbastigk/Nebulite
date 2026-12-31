//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <regex>
#include <stdexcept>
#include <string>
#include <type_traits>

// Nebulite
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Module/Transformation/Assertions.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"

//------------------------------------------
namespace Nebulite::Module::Transformation {

void Assertions::bindTransformations() {
    bindCategory(assertName, assertDesc);
    bindTransformation(&Assertions::assertTrue, assertTrueName, assertTrueDesc);
    bindTransformation(&Assertions::assertFalse, assertFalseName, assertFalseDesc);
    bindTransformation(&Assertions::assertNonEmpty, assertNonEmptyName, assertNonEmptyDesc);
    bindTransformation(&Assertions::assertEmpty, assertEmptyName, assertEmptyDesc);

    bindCategory(assertTypeName, assertTypeDesc);
    bindTransformation(&Assertions::assertTypeObject, assertTypeObjectName, assertTypeObjectDesc);
    bindTransformation(&Assertions::assertTypeArray, assertTypeArrayName, assertTypeArrayDesc);
    bindTransformation(&Assertions::assertTypeBasicValue, assertTypeBasicValueName, assertTypeBasicValueDesc);
    bindTransformation(&Assertions::assertTypeNumeric, assertTypeNumericName, assertTypeNumericDesc);
    bindTransformation(&Assertions::assertTypeNumericOrNumericString, assertTypeNumericOrNumericStringName, assertTypeNumericOrNumericStringDesc);

    bindCategory(assertMatchName, assertMatchDesc);
    bindTransformation(&Assertions::assertMatchRegex, assertMatchesRegexName, assertMatchesRegexDesc);

    bindCategory(assertEqualsName, assertEqualsDesc);
    bindTransformation(&Assertions::assertEqualsString, assertEqualsStringName, assertEqualsStringDesc);
    bindTransformation(&Assertions::assertEqualsInt, assertEqualsIntName, assertEqualsIntDesc);
}

void Assertions::printUserDefinedMessage(Utility::Args::SegmentedStringView const& args){
    if (args.size() < 2) {
        return; // No message provided
    }
    Global::capture().error.println(args.recombineSubspan(1));
}

bool Assertions::assertTrue(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    auto variant = jsonDoc.getVariant(rootKey);
    if (!variant) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertTrueName) + ": JSON value is null";
        throw std::runtime_error(errorMessage);
    }
    variant.value().visit([&]<typename T>(T const& value) {
        if constexpr (std::is_same_v<std::decay_t<decltype(value)>, bool>) {
            if (!value) {
                printUserDefinedMessage(args);
                static std::string const errorMessage = std::string(assertTrueName) + ": JSON value is false";
                throw std::runtime_error(errorMessage);
            }
        } else {
            printUserDefinedMessage(args);
            static std::string const errorMessage = std::string(assertTrueName) + ": JSON value is not a boolean";
            throw std::runtime_error(errorMessage);
        }
    });
    return true;
}

bool Assertions::assertFalse(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    auto variant = jsonDoc.getVariant(rootKey);
    if (!variant) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertFalseName) + ": JSON value is null";
        throw std::runtime_error(errorMessage);
    }
    variant.value().visit([&]<typename T>(T const& value) {
        if constexpr (std::is_same_v<std::decay_t<decltype(value)>, bool>) {
            if (value) {
                printUserDefinedMessage(args);
                static std::string const errorMessage = std::string(assertFalseName) + ": JSON value is true";
                throw std::runtime_error(errorMessage);
            }
        } else {
            printUserDefinedMessage(args);
            static std::string const errorMessage = std::string(assertFalseName) + ": JSON value is not a boolean";
            throw std::runtime_error(errorMessage);
        }
    });
    return true;
}

bool Assertions::assertNonEmpty(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc) {
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertNonEmptyName) + ": JSON value is null";
        throw std::runtime_error(errorMessage);
    }
    return true;
}

bool Assertions::assertEmpty(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::null) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertEmptyName) + ": JSON value is not null";
        throw std::runtime_error(errorMessage);
    }
    return true;
}

bool Assertions::assertTypeObject(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc) {
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::object) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertTypeObjectName) + ": JSON value is not an object";
        throw std::runtime_error(errorMessage);
    }
    return true;
}

bool Assertions::assertTypeArray(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc) {
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::array) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertTypeArrayName) + ": JSON value is not an array";
        throw std::runtime_error(errorMessage);
    }
    return true;
}

bool Assertions::assertTypeBasicValue(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc) {
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::value) {
        printUserDefinedMessage(args);
        static std::string const errorMessage = std::string(assertTypeBasicValueName) + ": JSON value is not a basic value";
        throw std::runtime_error(errorMessage);
    }
    return true;
}

namespace {
template <typename Value>
bool isNumeric(Value const& v){
    return std::visit([]<typename T>(T const&) {
        return std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;
    }, v);
}
template <typename Value>
bool isNumericOrNumericString(Value const& v){
    return std::visit([]<typename T>(T const& t) {
        if constexpr (std::is_same_v<T, std::string>) {
            return t != "true" && t != "false" && Utility::Convert::Cast::String::to<double>(t).has_value();
        }
        else {
            return std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;
        }
    }, v);
}
} // namespace


bool Assertions::assertTypeNumeric(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    if (auto const variant = jsonDoc.getVariant(rootKey); variant.has_value() && isNumeric(variant.value())) {
        return true;
    }
    printUserDefinedMessage(args);
    throw std::runtime_error(std::string(assertTypeNumericName) + ": JSON value is not a number");
}

bool Assertions::assertTypeNumericOrNumericString(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    if (auto const variant = jsonDoc.getVariant(rootKey); variant.has_value() && isNumericOrNumericString(variant.value())) {
        return true;
    }
    printUserDefinedMessage(args);
    throw std::runtime_error(std::string(assertTypeNumericOrNumericStringName) + ": JSON value is not a number");
}

// NOLINTNEXTLINE
bool Assertions::assertMatchRegex(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    std::string const pattern = args.size() < 2 ? "" : args.recombineSubspan(1);
    std::regex const regex(pattern);
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::value) {
        throw std::runtime_error(std::string(assertMatchesRegexName) + ": Current JSON value is not a basic value, expected string to match regex: '" + pattern + "'");
    }
    if (auto const actual = jsonDoc.get<std::string>(rootKey).value_or("null"); !std::regex_match(actual, regex)) {
        throw std::runtime_error(std::string(assertMatchesRegexName) + ": JSON value '" + actual + "' does not match expected regex '" + pattern + "'");
    }
    return true;
}

// NOLINTNEXTLINE
bool Assertions::assertEqualsString(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc) {
    auto const expected = args.size() < 2 ? "" : args.recombineSubspan(1);
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::value) {
        throw std::runtime_error(std::string(assertEqualsStringName) + ": Current JSON value is not a basic value, expected string: " + expected);
    }
    if (auto const actual = jsonDoc.get<std::string>(rootKey).value_or("null"); actual != expected) {
        throw std::runtime_error(std::string(assertEqualsStringName) + ": JSON value '" + actual + "' does not equal expected string '" + expected + "'");
    }
    return true;
}

bool Assertions::assertEqualsInt(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc){
    if (args.size() < 2) {
        throw std::runtime_error(std::string(assertEqualsIntName) + ": No expected integer provided");
    }
    auto const expected = args.recombineSubspan(1);
    std::size_t parsed = 0;
    int expectedInt{};
    try {
        expectedInt = std::stoi(expected, &parsed);
    }
    catch (std::logic_error const& e) {
        throw std::runtime_error(std::string(assertEqualsIntName) + ": Invalid expected integer argument: " + expected + ". Error: " + e.what());
    }
    if (parsed != expected.size()) {
        throw std::runtime_error(std::string(assertEqualsIntName) + ": Invalid expected integer argument: " + expected);
    }
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::value) {
        throw std::runtime_error(
            std::string(assertEqualsIntName) + ": Current JSON value is not a basic value, expected integer: " + expected +
            ". Value is: " + jsonDoc.serialize(rootKey));
    }
    auto const actual = jsonDoc.get<int>(rootKey);
    if (!actual) {
        throw std::runtime_error(std::string(assertEqualsIntName) + ": JSON value cannot be converted to an integer. Value is: " + jsonDoc.serialize(rootKey));
    }
    if (*actual != expectedInt) {
        throw std::runtime_error(
            std::string(assertEqualsIntName) + ": JSON value '" + std::to_string(*actual) +
            "' does not equal expected integer '" + std::to_string(expectedInt) +
            "' (Converted from: '" + expected + "')");
    }
    return true;
}

} // namespace Nebulite::Module::Transformation
