//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <set>
#include <string>
#include <utility>

// Nebulite
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Interaction/Logic/Expression.hpp"
#include "Nebulite/Interaction/Logic/Formatter.hpp"
#include "Nebulite/Module/Transformation/Casting.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace Nebulite::Module::Transformation {

void Casting::bindTransformations() {
    bindTransformation(&Casting::toInt, toIntName, toIntDesc);
    bindTransformation(&Casting::toString, toStringName, toStringDesc);
    bindTransformation(&Casting::toBool, toBoolName, toBoolDesc);
    bindTransformation(&Casting::toDouble, toDoubleName, toDoubleDesc);
    bindTransformation(&Casting::toBoolString, toBoolStringName, toBoolStringDesc);
    bindTransformation(&Casting::formatNumber, formatNumberName, formatNumberDesc);

    // Two names for roundUp/roundDown
    bindTransformation(&Casting::roundUp, roundUpName, roundUpDesc); // roundUp
    bindTransformation(&Casting::roundUp, roundUpName2, roundUpDesc); // ceiling
    bindTransformation(&Casting::roundDown, roundDownName, roundDownDesc); // roundDown
    bindTransformation(&Casting::roundDown, roundDownName2, roundDownDesc); // floor
    bindTransformation(&Casting::round, roundName, roundDesc);
}

bool Casting::toInt(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Get current value as double and cast to int
    auto const currentValue = jsonDoc.get<double>(rootKey).value_or(0.0);
    auto const valueAsInt = static_cast<int>(currentValue);
    jsonDoc.set<int>(rootKey, valueAsInt);
    return true;
}

bool Casting::toString(Data::JsonScope& jsonDoc) {
    switch (jsonDoc.memberType(rootKey)) {
    case Data::JsonMetadata::KeyType::null:
        jsonDoc.set(rootKey, "null");
        break;
    case Data::JsonMetadata::KeyType::value: {
            auto const valAsString = jsonDoc.get<std::string>(rootKey).value_or("");
            jsonDoc.set<std::string>(rootKey, valAsString);
        }
        break;
    case Data::JsonMetadata::KeyType::array:
        jsonDoc.set(rootKey, "[array]");
        break;
    case Data::JsonMetadata::KeyType::object:
        jsonDoc.set(rootKey, "{object}");
        break;
    default:
        std::unreachable();
    }
    return true;
}

bool Casting::toBool(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Try to interpret the current value as string first
    static auto const supportedTrueValues = std::set<std::string>{"true", "1", "yes", "on"};
    static auto const supportedFalseValues = std::set<std::string>{"false", "0", "no", "off"};

    auto const currentValueStr = jsonDoc.get<std::string>(rootKey).value_or("");
    std::string valueLower;
    std::ranges::transform(currentValueStr, std::back_inserter(valueLower), [](unsigned char const c) {
            return std::tolower(c);
    });
    if (supportedTrueValues.contains(valueLower)) {
        jsonDoc.set<bool>(rootKey, true);
        return true;
    }
    if (supportedFalseValues.contains(valueLower)) {
        jsonDoc.set<bool>(rootKey, false);
        return true;
    }

    // Fallback: get as bool directly
    bool const boolValue = jsonDoc.get<bool>(rootKey).value_or(false);
    jsonDoc.set<bool>(rootKey, boolValue);
    return true;
}

bool Casting::toDouble(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Get current value as double
    auto const currentValue = jsonDoc.get<double>(rootKey).value_or(0.0);
    jsonDoc.set<double>(rootKey, currentValue);
    return true;
}

bool Casting::toBoolString(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Get current value as bool
    bool const boolValue = jsonDoc.get<bool>(rootKey).value_or(false);
    jsonDoc.set<std::string>(rootKey, boolValue ? "true" : "false");
    return true;
}

bool Casting::formatNumber(Utility::Args::SegmentedStringView const& args, Data::JsonScope& jsonDoc){
    if (jsonDoc.memberType(rootKey) != Data::JsonMetadata::KeyType::value) return false;
    if (args.size() != 2) return false;
    auto const value = jsonDoc.get<std::string>(rootKey);
    if (!value.has_value()) return false;

    if (Utility::StringHandler::isNumber(value.value())) {
        auto const fmt = Interaction::Logic::Formatter::readFormatter(args[1]);
        jsonDoc.set(rootKey, fmt.format(std::stod(value.value())));
    }
    return true;
}

//------------------------------------------

bool Casting::roundUp(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Get current value as double and round up
    auto const currentValue = jsonDoc.get<double>(rootKey).value_or(0.0);
    auto const roundedValue = static_cast<int>(std::ceil(currentValue));
    jsonDoc.set<int>(rootKey, roundedValue);
    return true;
}

bool Casting::roundDown(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Get current value as double and round down
    auto const currentValue = jsonDoc.get<double>(rootKey).value_or(0.0);
    auto const roundedValue = static_cast<int>(std::floor(currentValue));
    jsonDoc.set<int>(rootKey, roundedValue);
    return true;
}

bool Casting::round(Data::JsonScope& jsonDoc) {
    // Check if it has any value
    if (jsonDoc.memberType(rootKey) == Data::JsonMetadata::KeyType::null) {
        return false;
    }

    // Get current value as double and round
    auto const currentValue = jsonDoc.get<double>(rootKey).value_or(0.0);
    auto const roundedValue = static_cast<int>(std::round(currentValue));
    jsonDoc.set<int>(rootKey, roundedValue);
    return true;
}

} // namespace Nebulite::Module::Transformation
