#ifndef NEBULITE_DATA_DOCUMENT_RJDIRECTACCESS_HPP
#define NEBULITE_DATA_DOCUMENT_RJDIRECTACCESS_HPP

//------------------------------------------
// Includes

// Standard library
#include <complex>
#include <concepts>
#include <cstdint> // NOLINT
#include <functional>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <vector>

// External
#include <rapidjson/document.h>
#include <rapidjson/reader.h>

// Nebulite
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/SimpleValue.hpp"
#include "Nebulite/Utility/TypeCheck.hpp"

//------------------------------------------
// Concepts

namespace Nebulite::Data::RjDirectAccess {

/**
 * @brief Checks whether a field can be converted by mapped array insertion.
 * @tparam T The field type, optionally wrapped in std::optional.
 * @return True for supported values and optionals containing supported values.
 */
template<typename T>
bool consteval isArrayMemberValue() {
    using ValueT = std::remove_cvref_t<T>;
    if constexpr (Utility::TypeCheck::isOptional<ValueT>) {
        return isArrayMemberValue<typename ValueT::value_type>();
    }
    else {
        return std::is_arithmetic_v<ValueT>
            || std::same_as<ValueT, std::string>
            || std::same_as<ValueT, std::string_view>
            || std::same_as<ValueT, std::complex<double>>
            || std::same_as<ValueT, rapidjson::Value>
            || std::same_as<ValueT, SimpleValue>;
    }
}

/**
 * @brief Identifies field types supported by mapped array insertion.
 */
template<typename T>
concept ArrayMemberValue = isArrayMemberValue<T>();

/**
 * @brief Checks for a member mapping with an optional field converter.
 * @details Two-part mappings require a directly supported field type.
 * Three-part mappings invoke the converter on the field and require a supported
 * result type. Enum fields require a converter; enum results are rejected.
 */
template<typename Element, typename Mapping>
concept ArrayMemberMapping = requires(Element const& element, Mapping const& mapping) {
    typename std::tuple_size<std::remove_cvref_t<Mapping>>::type;
    requires (std::tuple_size_v<std::remove_cvref_t<Mapping>> == 2
        || std::tuple_size_v<std::remove_cvref_t<Mapping>> == 3);
    std::string_view(std::get<0>(mapping));
    requires std::is_member_object_pointer_v<std::remove_cvref_t<decltype(std::get<1>(mapping))>>;
    element.*std::get<1>(mapping);
    requires (requires {
        requires std::tuple_size_v<std::remove_cvref_t<Mapping>> == 2;
        requires ArrayMemberValue<decltype(element.*std::get<1>(mapping))>;
    } || requires {
        requires std::tuple_size_v<std::remove_cvref_t<Mapping>> == 3;
        requires ArrayMemberValue<decltype(std::invoke(std::get<2>(mapping), element.*std::get<1>(mapping)))>;
    });
};

} // namespace Nebulite::Data::RjDirectAccess

//------------------------------------------
/**
 * @namespace RjDirectAccess
 * @brief Provides direct access and manipulation of RapidJSON values.
 */
namespace Nebulite::Data::RjDirectAccess {
static auto constexpr complexRealMember = "re";
static auto constexpr complexImaginaryMember = "im";

/**
 * @brief Used flags for rapidjson parsing, allowing comments and trailing commas in JSON.
 */
static auto constexpr rapidjsonParseFlags = rapidjson::kParseCommentsFlag | rapidjson::kParseTrailingCommasFlag;

//------------------------------------------
// Converter

/**
 * @brief Getting a simple value from a rapidjson value, using the right type stored in the document.
 * @param val Pointer to the rapidjson value to get the value from.
 * @return An optional SimpleValue containing the value if successful, or std::nullopt if the type is unsupported.
 * @throws std::bad_alloc if copying a string fails.
 * @throws std::length_error if the string exceeds its maximum size.
 */
std::optional<SimpleValue> getSimpleValue(rapidjson::Value const* val);

/**
 * @brief Getting a simple value from a rapidjson value, using the right type stored in the document.
 * @tparam RjValType The type of the rapidjson value, should be a rapidjson::Document to ensure correct key traversal.
 * @param key The key to traverse in the document to find the value.
 * @param doc The rapidjson document to search within.
 * @return An optional SimpleValue containing the value if successful, or std::nullopt if the type is unsupported.
 * @throws std::bad_alloc if copying a string fails.
 * @throws std::length_error if the string exceeds its maximum size.
 */
template<typename RjValType>
std::optional<SimpleValue> getSimpleValue(std::string_view key, RjValType& doc);

/**
 * @brief Creates a non-owning view of a JSON string, preserving its explicit length.
 * @param value The JSON string whose storage must outlive the returned view.
 * @pre value is a string.
 * @return A view of the string's bytes.
 */
[[nodiscard]] std::string_view stringView(rapidjson::Value const& value);

/**
 * @brief Copies text into an owning JSON string using the supplied allocator.
 * @param text The text to copy.
 * @param allocator The allocator whose storage must outlive the returned value.
 * @return A JSON string owning a copy of the text, preserving its explicit length.
 */
[[nodiscard]] rapidjson::Value makeOwningString(std::string_view text, rapidjson::Document::AllocatorType& allocator);

//------------------------------------------
// Getter, Setter

/**
 * @brief Fallback to direct rapidjson access for getting values.
 * @param key The key of the value to retrieve.
 * @param defaultValue The default value to return if the key is not found.
 * @param val The rapidjson value to search within.
 * @return The retrieved value or the default value.
 * @throws Any exception propagated by conversion to T, including allocation or stream-construction failures.
 */
template <typename T> requires (std::is_trivially_copyable_v<T>)
T get(std::string_view key, T defaultValue, rapidjson::Value& val);

/**
 * @brief Fallback to direct rapidjson access for getting values.
 * @param key The key of the value to retrieve.
 * @param defaultValue The default value to return if the key is not found.
 * @param val The rapidjson value to search within.
 * @return The retrieved value or the default value.
 * @throws Any exception propagated by conversion to T or copying the default value.
 */
template <typename T> requires (!std::is_trivially_copyable_v<T>)
T get(std::string_view key, T const& defaultValue, rapidjson::Value& val);

/**
 * @brief Fallback to direct rapidjson access for setting values.
 *        This function sets a value in the rapidjson document, ensuring that the key exists.
 *        If the key does not exist, it is created.
 * @param key The key of the value to set.
 * @param value The value to set.
 * @param val The rapidjson value to modify.
 * @param allocator The allocator to use for creating new rapidjson values.
 * @return true if the value was set successfully, false otherwise.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by conversion of the value.
 */
template <typename T> requires (std::is_trivially_copyable_v<T>)
bool set(std::string_view key, T value, rapidjson::Value& val, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Fallback to direct rapidjson access for setting values.
 *        This function sets a value in the rapidjson document, ensuring that the key exists.
 *        If the key does not exist, it is created.
 * @param key The key of the value to set.
 * @param value The value to set.
 * @param val The rapidjson value to modify.
 * @param allocator The allocator to use for creating new rapidjson values.
 * @return true if the value was set successfully, false otherwise.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by conversion of the value, including
 *         std::bad_variant_access if a SimpleValue is valueless.
 */
template <typename T> requires (!std::is_trivially_copyable_v<T>)
bool set(std::string_view key, T const& value, rapidjson::Value& val, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Sets a rapidjson value to the object representation of a complex number.
 * @param val The rapidjson value to modify.
 * @param value The complex number to store.
 * @param allocator The allocator to use for creating object members.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 */
void setComplex(rapidjson::Value* val, std::complex<double> const& value, rapidjson::Document::AllocatorType& allocator);

//------------------------------------------
// Array

/**
 * @brief Ensures that a rapidjson value is an array.
 * @param val The rapidjson value to modify.
 * @param allocator The allocator to use when moving the value into the array.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 */
void ensureArray(rapidjson::Value* val, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Replaces a rapidjson value with an empty array.
 * @param val The rapidjson value to modify.
 */
void setEmptyArray(rapidjson::Value* val);

/**
 * @brief Converts a value for insertion into a rapidjson array.
 * @tparam T The type of the value to convert.
 * @param value The value to convert.
 * @param allocator The allocator to use for the resulting value.
 * @return The converted rapidjson value.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by a user-defined conversion of the value.
 */
template <typename T>
rapidjson::Value makeArrayValue(T const& value, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Appends a given value to a rapidjson array.
 * @tparam T The type of the value to append.
 * @param val The rapidjson value to modify (must be an array!).
 * @param value The value to append.
 * @param allocator The allocator to use when adding the value to the array.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by a user-defined conversion of the value.
 */
template <typename T>
void appendArrayValue(rapidjson::Value* val, T const& value, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Replaces a value with an array containing the supplied range.
 * @details Any existing value is discarded, including an existing array.
 *          The input range must not refer to values within the destination.
 *          Optional mappings such as std::pair{"x", &T::x} insert objects with
 *          literal member names and the corresponding data-member values.
 *          A std::tuple{"x", &T::x, converter} mapping converts the field before
 *          insertion. Enum fields require a converter returning a supported
 *          non-enum value. SimpleValue fields preserve their
 *          scalar types, and empty optional fields store null.
 * @note Member mappings are the manual approach until C++26 static reflection
 *       is used in this codebase.
 * @tparam R The type of the range to insert.
 * @param val The rapidjson value to replace.
 * @param values The values to insert into the new array.
 * @param allocator The allocator to use when adding values to the array.
 * @param members Name/member-pointer pairs or name/member-pointer/converter tuples.
 * @throws std::length_error if the range exceeds RapidJSON's maximum array size.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by range operations or value conversion.
 * @note If an exception occurs during iteration, the destination may be partially modified.
 */
template<std::ranges::viewable_range R, typename... Members>
requires std::ranges::input_range<R const> && (ArrayMemberMapping<std::ranges::range_reference_t<R const>, Members> && ...)
void insertArray(rapidjson::Value* val, R const& values, rapidjson::Document::AllocatorType& allocator, Members const&... members);

/**
 * @brief Appends a range of values to a rapidjson array.
 * @details A non-array value is first converted to an array with ensureArray,
 * preserving it as the first element. A null value becomes an empty array.
 * @tparam R The type of the range to append.
 * @param val The rapidjson value to append to.
 * @param values The values to append to the array.
 * @param allocator The allocator to use when adding values to the array.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by range operations or value conversion.
 * @note If an exception occurs during iteration, the destination may be partially modified.
 */
template<std::ranges::viewable_range R>
void appendArray(rapidjson::Value* val, R const& values, rapidjson::Document::AllocatorType& allocator);

enum class ArrayInsertion : bool {
    extend,
    nested,
};

/**
 * @brief Appends a given value to an array
 * @details If toAppend is an array, the array
 * @param destination The rapidjson value to append to.
 * @param source The value to append.
 * @param allocator The allocator to use when adding the value to the array.
 * @param insertion The type of insertion to perform.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 */
void appendArray(rapidjson::Value* destination, rapidjson::Value* source, rapidjson::Document::AllocatorType& allocator, ArrayInsertion insertion = ArrayInsertion::extend);

//------------------------------------------
// Conversion

/**
 * @brief Converts a rapidjson value to a given type.
 * @details Conversion of JSON strings to std::string preserves embedded NUL bytes.
 * @tparam T The type to convert to.
 * @param jsonValue The rapidjson value to convert.
 * @param result The variable to store the result of.
 * @param defaultValue The default value to use if conversion fails.
 * @throws std::bad_alloc if string allocation fails.
 * @throws std::length_error if a resulting string exceeds its maximum size.
 * @throws Any exception propagated by a conversion specialization or assignment to T.
 */
template <typename T> requires (!std::is_trivially_copyable_v<T>)
void convertFromJsonValue(rapidjson::Value const& jsonValue, T& result, T const& defaultValue = T());

/**
 * @brief Converts a rapidjson value to a given type.
 * @tparam T The type to convert to.
 * @param jsonValue The rapidjson value to convert.
 * @param result The variable to store the result of.
 * @param defaultValue The default value to use if conversion fails.
 * @throws std::bad_alloc if constructing a string stream fails.
 * @throws Any exception propagated by stream construction or a conversion specialization.
 */
template <typename T> requires std::is_trivially_copyable_v<T>
void convertFromJsonValue(rapidjson::Value const& jsonValue, T& result, T defaultValue = T());

/**
 * @brief Converts a given type to a rapidjson value.
 * @tparam T The type to convert from.
 * @param data The variable to convert.
 * @param jsonValue The rapidjson value to store the result.
 * @param allocator The allocator to use for creating new rapidjson values.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws std::bad_variant_access if a SimpleValue is valueless.
 * @throws Any exception propagated by a conversion specialization.
 */
template <typename T> requires (!std::is_trivially_copyable_v<T>)
void convertToJsonValue(T const& data, rapidjson::Value& jsonValue, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Converts a given type to a rapidjson value.
 * @tparam T The type to convert from.
 * @param data The variable to convert.
 * @param jsonValue The rapidjson value to store the result.
 * @param allocator The allocator to use for creating new rapidjson values.
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 * @throws Any exception propagated by a conversion specialization.
 */
template <typename T> requires std::is_trivially_copyable_v<T>
void convertToJsonValue(T data, rapidjson::Value& jsonValue, rapidjson::Document::AllocatorType& allocator);

//------------------------------------------
// Document traversal

/**
 * @brief Classifies a JSON value as null, scalar, array, or object.
 * @param val The value to classify.
 * @return The corresponding JSON key type.
 */
[[nodiscard]] JsonMetadata::KeyType getKeyType(rapidjson::Value const& val) noexcept;

/**
 * @brief Returns owning metadata for every node in a JSON tree.
 * @details Includes the root at depth zero, followed by depth-first traversal.
 *          Object members are sorted lexicographically; arrays retain index order.
 *          Paths are JSON Pointers relative to the root, with an empty root path.
 *          Null and container nodes have no scalar payload. Empty containers are included.
 *          Traversal is iterative and does not modify the source.
 *          Example input and flattened output:
 * @code
 * Input: {"items": [42, "hello"]}
 * Output:
 *     path,        key,     depth, type,   value,   childCount
 * [
 *     {"",         "",      0,     object, nullopt, 1},
 *     {"/items",   "items", 1,     array,  nullopt, 2},
 *     {"/items/0", "0",     2,     value,  42,      0},
 *     {"/items/1", "1",     2,     value,  "hello", 0},
 * ]
 * @endcode
 * @param root The tree to flatten, which must remain unchanged during traversal.
 * @return Nodes whose strings and scalar values are independent of the source.
 * @throws std::bad_alloc if allocating the result or traversal state fails.
 * @throws std::length_error if a string or container exceeds its maximum size.
 */
[[nodiscard]] std::vector<JsonMetadata::FlatTreeNode> flattenTree(rapidjson::Value const& root);

/**
 * @brief Traverses rapidjson value to find a value within identified by its key.
 * @param key The key to search for.
 * @param val The rapidjson value to search within.
 * @return A pointer to the found rapidjson value, or nullptr if not found.
 */
rapidjson::Value* traversePath(std::string_view key, rapidjson::Value& val);

/**
 * @brief Structure to hold the result of traversing a rapidjson value to find the parent of a value identified by its key.
 */
struct TraverseResult {
    rapidjson::Value* parent;
    std::string_view poppedMember;
    int poppedIndex;
};

/**
 * @brief Traverses a rapidjson value to find the parent of a value identified by its key.
 *        - `parent.child`           -> returns `parent`,       poppedMember = `child`,   poppedIndex = -1
 *        - `parent.child[index]`    -> returns `parent.child`, poppedMember = `child`,   poppedIndex = index
 *        - `parent[index]`          -> returns `parent`,       poppedMember = "",        poppedIndex = index
 * @param keyStr The child key
 * @param root The rapidjson value to search within.
 * @return A traverseResult containing the parent value and traversal information.
 */
TraverseResult traverseToParent(std::string_view keyStr, rapidjson::Value& root);

/**
 * @brief Traverses a rapidjson value to find or create a value within identified by its key.
 *
 * @param key The key to search for.
 * @param val The rapidjson value to search within.
 * @param allocator The allocator to use for creating new values.
 * @return A pointer to the found or created rapidjson value.
 *         Note that the returned value may be nullptr if the given key is invalid
 *         (e.g., trying to index into a non-array or using a malformed index).
 * @throws std::bad_alloc if RapidJSON lazily creates its base allocator and allocation fails.
 */
rapidjson::Value* ensurePath(std::string_view key, rapidjson::Value& val, rapidjson::Document::AllocatorType& allocator);

//------------------------------------------
// Serialization/Deserialization

/**
 * @brief Enum representing the type of serialization for JSON output.
 *        - compact: No extra whitespace or indentation.
 *        - pretty: Indented and formatted for readability.
 */
enum class SerializationType : bool {
    compact,
    pretty,
};

/**
 * @brief Serializes a rapidjson document to a string.
 * @param doc The rapidjson document to serialize.
 * @param type Type of serialization. Defaults to pretty printing.
 * @return The serialized JSON string.
 * @throws std::bad_alloc if a C++ allocation fails while sorting or serializing.
 * @throws std::length_error if a string or container exceeds its maximum size.
 */
std::string serialize(rapidjson::Document const& doc, SerializationType type = SerializationType::pretty);

/**
 * @brief Serializes a rapidjson value to a string.
 * @param val The rapidjson value to serialize.
 * @param type Type of serialization. Defaults to pretty printing.
 * @return The serialized JSON string.
 * @throws std::bad_alloc if a C++ allocation fails while sorting or serializing.
 * @throws std::length_error if a string or container exceeds its maximum size.
 */
std::string serialize(rapidjson::Value const& val, SerializationType type = SerializationType::pretty);

/**
 * @brief Deserializes a JSON string into a rapidjson document.
 * @param doc The rapidjson document to populate.
 * @param serialOrLink The JSON string or document path to deserialize.
 * @throws std::bad_alloc if a C++ allocation fails.
 * @throws std::filesystem::filesystem_error if filesystem inspection of a path fails.
 * @throws std::system_error if locking the document cache fails.
 * @throws Any exception propagated by document loading, caching, or error reporting.
 */
void deserialize(rapidjson::Document& doc, std::string_view serialOrLink);

/**
 * @brief Deserializes a JSON string into a rapidjson document.
 * @details Only use if the given string is guaranteed to be a valid JSON string!
 * @param doc The rapidjson document to populate.
 * @param json The JSON string to deserialize.
 * @throws std::bad_alloc if a C++ allocation fails during parsing or error reporting.
 * @throws Any exception propagated by error reporting.
 * @note Parse errors are logged rather than thrown; the input check is an assertion.
 */
void deserializeFromJson(rapidjson::Document& doc, std::string_view json);

//------------------------------------------
// Helper functions

/**
 * @brief Sorts a rapidjson value, including all its sub-values.
 * @param value The rapidjson value to sort.
 * @param allocator The allocator to use for creating new rapidjson values.
 * @return A new rapidjson value representing the sorted input.
 * @throws std::bad_alloc if a C++ allocation fails while copying or sorting.
 * @throws std::length_error if a string or container exceeds its maximum size.
 */
rapidjson::Value sortRecursive(rapidjson::Value const& value, rapidjson::Document::AllocatorType& allocator);

/**
 * @brief Checks if a string is in JSON or JSONC format.
 * @param str The string to check.
 * @return true if the string is JSON or JSONC, false otherwise.
 * @throws std::bad_alloc if a C++ allocation fails while parsing.
 */
bool isJsonOrJsonc(std::string_view str);

//------------------------------------------
// Member management

/**
 * @brief Empties a rapidjson document.
 * @param doc The rapidjson document to empty.
 */
void empty(rapidjson::Document& doc);

/**
 * @brief Removes a member from a rapidjson object by key.
 * @param key The key of the member to remove.
 * @param val The rapidjson object to remove the member from.
 */
void removeMember(std::string_view key, rapidjson::Value& val);

/**
 * @brief Validates if a key string is valid for traversal.
 * @param key The key string to validate.
 * @return true if the key is valid, false otherwise.
 */
bool isValidKey(std::string_view key);

/**
 * @brief Lists all available keys in a rapidjson object.
 * @param val The rapidjson object to list keys from.
 * @return A vector of strings containing all available keys.
 *         - For objects, returns member names, preserving embedded NUL bytes.
 *         - For arrays, returns indices in bracket notation (e.g., "[0]", "[1]", ...).
 *         - For any other type, returns an empty vector.
 * @throws std::bad_alloc if allocating the result fails.
 * @throws std::length_error if a string or container exceeds its maximum size.
 */
std::vector<std::string> listAvailableMembers(rapidjson::Value const& val);

// Special characters for key parsing
struct SpecialCharacter {
    static auto constexpr arrayOpen = '[';
    static auto constexpr arrayClose = ']';
    static auto constexpr dot = '.';

    static auto constexpr arrayOpenAndClose = "[]";
    static auto constexpr dotAndArrayOpen = ".[";
};

} // namespace Nebulite::Data::RjDirectAccess
#include "Nebulite/Data/Document/RjDirectAccess.tpp" // NOLINT(misc-include-cleaner)
#endif // NEBULITE_DATA_DOCUMENT_RJDIRECTACCESS_HPP
