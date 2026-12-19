#ifndef NEBULITE_MODULE_TRANSFORMATION_ASSERTIONS_HPP
#define NEBULITE_MODULE_TRANSFORMATION_ASSERTIONS_HPP

//------------------------------------------
// Includes

// Standard library
#include <memory>

// Nebulite
#include "Nebulite/Module/Base/TransformationModule.hpp"
#include "Nebulite/Utility/Args/FuncTree.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Data {
class JsonScope;
} // namespace Nebulite::Data

//------------------------------------------
namespace Nebulite::Module::Transformation {
/**
 * @class Nebulite::Module::Transformation::Assertions
 * @brief Various assertion transformations that validate JSON values and throw exceptions on failure.
 */
class Assertions final : public Base::TransformationModule {
public:
    explicit Assertions(std::shared_ptr<Utility::Args::FuncTree<bool, Data::JsonScope&>> const& funcTree)
        : TransformationModule(funcTree) {}

    void bindTransformations() override;

    //------------------------------------------
    // Categories

    static auto constexpr assertName = "assert";
    static auto constexpr assertDesc = "Assertion transformations that validate JSON values and throw exceptions on failure.";

    static auto constexpr assertTypeName = "assert type";
    static auto constexpr assertTypeDesc = "Assertion transformations that validate JSON value types and throw exceptions on failure.";

    static auto constexpr assertMatchName = "assert match";
    static auto constexpr assertMatchDesc = "Assertion transformations that validate JSON string values with patterns and throw exceptions on failure.";

    static auto constexpr assertEqualsName = "assert equals";
    static auto constexpr assertEqualsDesc = "Assertion transformations that validate JSON value equality and throw exceptions on failure.";

    //------------------------------------------
    // Available Transformations

    // [True/False]

    static bool assertTrue(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertTrueName = "assert true";
    static auto constexpr assertTrueDesc = "Asserts that the current JSON value is true.\n"
        "If the value is not true, the transformation throws an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert true -> {value,<Exception thrown if not true>}\n";

    static bool assertFalse(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertFalseName = "assert false";
    static auto constexpr assertFalseDesc = "Asserts that the current JSON value is false.\n"
        "If the value is not false, the transformation throws an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert false -> {value,<Exception thrown if not false>}\n";

    // [Existence]

    static bool assertNonEmpty(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertNonEmptyName = "assert nonEmpty";
    static auto constexpr assertNonEmptyDesc = "Asserts that the current JSON value is not null or missing.\n"
        "Empty strings, arrays, and objects satisfy this assertion.\n"
        "Null or missing values throw an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert nonEmpty -> {value,<Exception thrown if null or missing>}\n";

    static bool assertEmpty(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertEmptyName = "assert empty";
    static auto constexpr assertEmptyDesc = "Asserts that the current JSON value is null or missing.\n"
        "Empty strings, arrays, and objects do not satisfy this assertion.\n"
        "Other values throw an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert empty -> {value,<Exception thrown if not null or missing>}\n";

    // [TYPE]

    static bool assertTypeObject(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertTypeObjectName = "assert type object";
    static auto constexpr assertTypeObjectDesc = "Asserts that the current JSON value is of type object.\n"
        "If the value is not an object, the transformation throws an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert type object -> {value,<Exception thrown if not object>}\n";

    static bool assertTypeArray(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertTypeArrayName = "assert type array";
    static auto constexpr assertTypeArrayDesc = "Asserts that the current JSON value is of type array.\n"
        "If the value is not an array, the transformation throws an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert type array -> {value,<Exception thrown if not array>}\n";

    static bool assertTypeBasicValue(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertTypeBasicValueName = "assert type basicValue";
    static auto constexpr assertTypeBasicValueDesc = "Asserts that the current JSON value is a basic value (not object or array or null).\n"
        "If the value is not a basic value, the transformation throws an exception.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert type basicValue -> {value,<Exception thrown if not basicValue>}\n";

    static bool assertTypeNumeric(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertTypeNumericName = "assert type numeric";
    static auto constexpr assertTypeNumericDesc = "Asserts that the current JSON value is a number, excluding booleans.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert type numeric -> {value,<Exception thrown if not numeric>}\n";

    static bool assertTypeNumericOrNumericString(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertTypeNumericOrNumericStringName = "assert type numericOrNumericString";
    static auto constexpr assertTypeNumericOrNumericStringDesc = "Asserts that the current JSON value is a number or numeric string, excluding booleans and boolean strings.\n"
        "Accepts an optional user-defined error message as additional arguments.\n"
        "Usage: |assert type numericOrNumericString -> {value,<Exception thrown if not numeric or numeric string>}\n";

    // [MATCH]

    static bool assertMatchRegex(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertMatchesRegexName = "assert match regex";
    static auto constexpr assertMatchesRegexDesc = "Converts the current basic JSON value to a string and checks it against a regular expression using a full-string match.\n"
        "The pattern is optional.\n"
        "Omitting it uses an empty pattern.\n"
        "Invalid patterns and mismatches throw an exception.\n"
        "Usage: |assert match regex [regex] -> {value,<Exception thrown if no match>}\n";

    // [EQUALS]

    static bool assertEqualsString(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertEqualsStringName = "assert equals string";
    static auto constexpr assertEqualsStringDesc = "Converts the current basic JSON value to a string and compares it with the expected string.\n"
        "If omitted, the expected string is empty. A mismatch or non-basic value throws an exception.\n"
        "Usage: |assert equals string [expected] -> {value,<Exception thrown if not equal>}\n";

    static bool assertEqualsInt(Utility::Args::SegmentedStringView const& args, Data::JsonScope const& jsonDoc);
    static auto constexpr assertEqualsIntName = "assert equals int";
    static auto constexpr assertEqualsIntDesc = "Asserts that the current JSON value converts to the specified integer.\n"
        "One expected integer is required; leading whitespace and a leading plus or minus are accepted, but boolean strings are not.\n"
        "Invalid, partially parsed, or out-of-range arguments and failed value conversions throw an exception.\n"
        "Usage: |assert equals int <expected> -> {value,<Exception thrown if not equal>}\n";

private:
    /**
     * @brief Prints the message inside its arguments.
     * @details Assumes the first arg is the caller function name.
     * @param args Arguments containing the message parts.
     */
    static void printUserDefinedMessage(Utility::Args::SegmentedStringView const& args);
};
} // namespace Nebulite::Module::Transformation
#endif // NEBULITE_MODULE_TRANSFORMATION_ASSERTIONS_HPP
