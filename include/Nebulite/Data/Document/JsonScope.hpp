#ifndef NEBULITE_DATA_DOCUMENT_JSONSCOPE_HPP
#define NEBULITE_DATA_DOCUMENT_JSONSCOPE_HPP

//------------------------------------------
// Includes

// Standard library
#include <array>
#include <complex>
#include <concepts>
#include <cstddef>
#include <cstdint> // NOLINT
#include <expected>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

// Nebulite
#include "Nebulite/Constants/ThreadSettings.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Data/Document/ScopedKey.hpp"
#include "Nebulite/Data/Document/ScopedKeyView.hpp"
#include "Nebulite/Data/Document/SimpleValue.hpp"
#include "Nebulite/Data/Document/SimpleValueError.hpp"
#include "Nebulite/Data/MappedOrderedCacheList.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Coordination/LazyInit.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Data {
class Json;
} // namespace Nebulite::Data

//------------------------------------------
namespace Nebulite::Data {
/**
 * @class Nebulite::Data::JsonScope
 * @brief The JsonScope class provides a scoped interface for accessing and modifying JSON documents.
 * @details It allows for modifications to a JSON document within a specific scope,
 *          that is a key-prefixed section of the document. This is useful for modular data management,
 *          where different parts of a JSON document can be managed independently.
 *          This class also includes an ordered cache list system for fast caching of numeric value references,
 *          breaking down the complexity of set/get operations into a more efficient structure for hot paths.
 */
class JsonScope final {
public:
    static auto constexpr cacheLookupThreadCount = Constants::ThreadSettings::Maximum::totalThreadCount + 4; // A bit extra, just in case

private:
    std::shared_ptr<Json> baseDocument;

    Json& doc() { // NOLINT For non-const-access, carrying over the non-const-attribute of baseDocument
        return *baseDocument;
    }

    /**
     * @brief The Prefix of the scope. A nullopt indicates that this JsonScope is a dummy (no access allowed).
     * @details Dummy scopes do not allow any access to the underlying JSON document.
     *          The retrieval of the scope prefix of a dummy scope will fail, exiting the program.
     */
    std::optional<std::string> scopePrefix;

    //------------------------------------------
    // Ordered double pointers system

    /**
     * @brief Mapped ordered double pointers intended for non-locking access
     */
    std::array<
        Utility::Coordination::LazyInit<MappedOrderedCacheList, JsonScope&>,
        cacheLookupThreadCount>
    odpCache;

    // Valid prefix check and generation

    /**
     * @brief Generates a proper prefix given a user-provided prefix.
     * @details Ensures that the prefix ends with a dot if it's not empty.
     * @param givenPrefix The user-provided prefix.
     * @return The properly formatted prefix.
     */
    static std::string generatePrefix(std::string const& givenPrefix);

    /**
     * @brief Generates the scope prefix based on the provided document and optional prefix.
     * @tparam DocType The type of the document, either JSON or JsonScope.
     * @param doc The document from which to generate the scope prefix.
     * @param prefix An optional prefix to be used in generating the scope prefix.
     * @return An optional string containing the generated scope prefix, or std::nullopt if no prefix is provided.
     */
    template<typename DocType>
    std::optional<std::string> generateScopePrefix(DocType const& doc, std::optional<std::string> const& prefix);

    static auto getArrayKeys(ScopedKey const& key, std::size_t const exclusiveMax) {
        return std::views::iota(0)
            | std::views::take_while([exclusiveMax](std::size_t const i) { return i < exclusiveMax; })
            | std::views::transform([&key](std::size_t const i) { return key.addIndex(i); });
    }

    static auto getArrayKeys(ScopedKeyView const& key, std::size_t const exclusiveMax) {
        return std::views::iota(0)
            | std::views::take_while([exclusiveMax](std::size_t const i) { return i < exclusiveMax; })
            | std::views::transform([&key](std::size_t const i) { return key.addIndex(i); });
    }

public:
    //------------------------------------------
    // Constructors

    // Constructing a JsonScope from a JSON document and a prefix
    explicit JsonScope(Json& doc, std::optional<std::string> const& prefix);

    // Constructing a JsonScope from another JsonScope and a sub-prefix
    explicit JsonScope(JsonScope const& other, std::optional<std::string> const& prefix);

    // Default constructor, we create a self-owned empty JSON document
    explicit JsonScope();

    //------------------------------------------
    // Special member functions

    // Disabled copy/move to avoid issues with Domain ownership and infinite recursion

    JsonScope(JsonScope const& other) = delete;
    JsonScope(JsonScope&& other) noexcept = delete;
    JsonScope& operator=(JsonScope const& other) = delete;
    JsonScope& operator=(JsonScope&& other) noexcept = delete;

    ~JsonScope();

    //------------------------------------------
    // Get the prefix of this scope

    /**
     * @brief Gets the scope prefix with trailing dot.
     * @details If the prefix is empty, returns an empty string.
     * @return The scope prefix as a const reference to std::string.
     * @throws std::runtime_error if this is a dummy scope.
     */
    [[nodiscard]] std::string const& getScopePrefix() const ;

    /**
     * @brief Returns the key representing the root of this scope.
     * @return The root scope key.
     */
    [[nodiscard]] ScopedKeyView getRootScope() const ;

    //------------------------------------------
    // Scope sharing

    template<typename F>
    bool onNarrowScope(std::size_t index, F&& f);

    // When requesting a scope to share, we always assume its relative to our current scope
    // So we can pass a key as string and generate the full key internally based on our scopePrefix

    [[nodiscard]] JsonScope& shareScope(ScopedKeyView const& key) const ;
    [[nodiscard]] JsonScope& shareScope(ScopedKey const& key) const ;
    [[nodiscard]] JsonScope& shareScope(std::string const& key) const ;

    // Share a dummy scope, where all access is denied
    [[nodiscard]] JsonScope& shareDummyScope() ;

    //------------------------------------------
    // Getter

    template<typename T, typename... Keys>
    auto getMultiple(Keys const&... keys) const ;

    template<typename T>
    std::expected<T, SimpleValueRetrievalError> get(ScopedKeyView const& key) const ;

    template<typename T>
    std::expected<T, SimpleValueRetrievalError> get(ScopedKey const& key) const {return get<T>(key.view());}

    template<typename T>
    std::optional<std::vector<T>> getArrayOf(ScopedKeyView const& key) const;
    template<typename T>
    std::optional<std::vector<T>> getArrayOf(ScopedKey const& key) const {return getArrayOf<T>(key.view());}

    template<typename T>
    std::vector<std::optional<T>> getArrayOfOptional(ScopedKeyView const& key) const;
    template<typename T>
    std::vector<std::optional<T>> getArrayOfOptional(ScopedKey const& key) const {return getArrayOfOptional<T>(key.view());}

    template<typename T>
    std::vector<T> getArrayOf(ScopedKeyView const& key, T const& defaultValue) const;
    template<typename T>
    std::vector<T> getArrayOf(ScopedKey const& key, T const& defaultValue) const {
        return getArrayOf<T>(key.view(), defaultValue);
    }

    [[nodiscard]] std::expected<SimpleValue, SimpleValueRetrievalError> getVariant(ScopedKeyView const& key) const ;
    [[nodiscard]] std::expected<SimpleValue, SimpleValueRetrievalError> getVariant(ScopedKey const& key) const ;

    [[nodiscard]] Json getSubDoc(ScopedKeyView const& key) const ;
    [[nodiscard]] Json getSubDoc(ScopedKey const& key) const ;

    [[nodiscard]] std::vector<JsonMetadata::FlatTreeNode> flattenTree(ScopedKeyView const& key) const;
    [[nodiscard]] std::vector<JsonMetadata::FlatTreeNode> flattenTree(ScopedKey const& key) const;

    [[nodiscard]] double* getStableDoublePointer(ScopedKeyView const& key) const ;
    [[nodiscard]] double* getStableDoublePointer(ScopedKey const& key) const ;

    // Requires both real and imaginary parts to be present, otherwise returns nullopt
    [[nodiscard]] std::optional<std::complex<double>> getComplex(ScopedKeyView const& key) const ;
    [[nodiscard]] std::optional<std::complex<double>> getComplex(ScopedKey const& key) const ;

    //------------------------------------------
    // Setter

    template<typename T> void set(ScopedKeyView const& key, T const& value);
    template<typename T> void set(ScopedKey const& key, T const& value){set(key.view(), value);}

    void setVariant(ScopedKeyView const& key, SimpleValue const& value);
    void setVariant(ScopedKey const& key, SimpleValue const& value);

    void setSubDoc(ScopedKeyView const& key, Json const& subDoc);
    void setSubDoc(ScopedKey const& key, Json const& subDoc);

    void setSubDoc(ScopedKeyView const& key, JsonScope const& subDoc);
    void setSubDoc(ScopedKey const& key, JsonScope const& subDoc);

    void setEmptyObject(ScopedKeyView const& key);
    void setEmptyObject(ScopedKey const& key);

    void setComplex(ScopedKeyView const& key, std::complex<double> const& value);
    void setComplex(ScopedKey const& key, std::complex<double> const& value);

    void setEmptyArray(ScopedKeyView const& key);
    void setEmptyArray(ScopedKey const& key);

    /**
     * @brief Replaces an array, optionally mapping struct fields to literal JSON member names.
     * @details Pass std::pair{"name", &T::member} for each selected field.
     *          Use std::tuple{"name", &T::member, converter} to transform a field into a
     *          supported value. Enum fields require a non-enum conversion.
     * @note Member mappings are the manual approach until C++26 static reflection
     *       is used in this codebase.
     */
    template <std::ranges::viewable_range R, typename... Members>
    requires std::ranges::input_range<R const> && (RjDirectAccess::ArrayMemberMapping<std::ranges::range_reference_t<R const>, Members> && ...)
    void insertArray(ScopedKeyView const& key, R const& values, Members const&... members);
    template <std::ranges::viewable_range R, typename... Members>
    requires std::ranges::input_range<R const> && (RjDirectAccess::ArrayMemberMapping<std::ranges::range_reference_t<R const>, Members> && ...)
    void insertArray(ScopedKey const& key, R const& values, Members const&... members){insertArray(key.view(), values, members...);}
    void insertArray(ScopedKeyView const& key, Json const& values, std::string_view valuesKey);
    void insertArray(ScopedKey const& key, Json const& values, std::string_view valuesKey);

    template <std::ranges::viewable_range R>
    void appendArray(ScopedKeyView const& key, R const& values);
    template <std::ranges::viewable_range R>
    void appendArray(ScopedKey const& key, R const& values){appendArray(key.view(), values);}
    void appendArray(ScopedKeyView const& key, Json const& values, std::string_view valuesKey);
    void appendArray(ScopedKey const& key, Json const& values, std::string_view valuesKey);

    //------------------------------------------
    // Special sets for threadsafe maths operations

    void setAdditive(ScopedKeyView const& key, double val);
    void setAdditive(ScopedKey const& key, double val);

    void setAdditive(ScopedKeyView const& key, std::int64_t val);
    void setAdditive(ScopedKey const& key, std::int64_t val);

    void setMultiplicative(ScopedKeyView const& key, double val);
    void setMultiplicative(ScopedKey const& key, double val);

    void setMultiplicative(ScopedKeyView const& key, std::int64_t val);
    void setMultiplicative(ScopedKey const& key, std::int64_t val);

    void setConcatenative(ScopedKeyView const& key, std::string const& valStr);
    void setConcatenative(ScopedKey const& key, std::string const& valStr);

    //------------------------------------------
    // Range of members

    [[nodiscard]] auto arrayKeys(ScopedKeyView const& key) const { return getArrayKeys(key, memberSize(key)); }
    [[nodiscard]] auto arrayKeys(ScopedKey const& key) const  { return getArrayKeys(key, memberSize(key)); }

    template<typename T>
    [[nodiscard]] auto arrayItemsAs(ScopedKeyView const& key) const {
        return getArrayKeys(key, memberSize(key))
            | std::views::transform([&](auto const& k) { return get<T>(k); });
    }

    template<typename T>
    [[nodiscard]] auto arrayItemsAs(ScopedKey const& key) const {
        return getArrayKeys(key, memberSize(key))
            | std::views::transform([&](auto const& k) { return get<T>(k); });
    }

    //------------------------------------------
    // Locking

    [[nodiscard]] std::unique_lock<std::recursive_mutex> lock() const ;

    //------------------------------------------
    // Extra fast ordered cache list retrieval with minimal locking

    /**
     * @brief Used internally to assign a thread-local index for cache lookup.
     * @details Use externally if you need to assign an index for any thread and ensure that it is within the bounds of the non-locking array size.
     * @return A unique index for the current thread, suitable for accessing the non-locking array of ordered cache lists.
     *         Not guaranteed to stay within the bounds!
     */
    static std::size_t assignCacheLookupIndex();

    /**
     * @brief Ensures the existence of an ordered cache list of double pointers for a set of keys.
     * @details Non-locking version, intended for use in threads that have been assigned a unique index via assignCacheLookupIndex().
     * @tparam R A range of ScopedKeyView objects
     * @param uniqueId The unique id of the entry
     * @param keys The keys to potentially create the entry with
     * @return An ordered vector of double pointers corresponding to the keys, either retrieved from the map or newly created if it did not exist.
     */
    template <std::ranges::input_range R> requires std::same_as<std::remove_cvref_t<std::ranges::range_reference_t<R>>,ScopedKeyView>
    double** ensureOrderedCacheList(std::uint64_t uniqueId, R const& keys);

    //------------------------------------------
    // Key Types, Sizes

    [[nodiscard]] JsonMetadata::KeyType memberType(ScopedKeyView const& key) const ;
    [[nodiscard]] JsonMetadata::KeyType memberType(ScopedKey const& key) const ;

    [[nodiscard]] std::string memberTypeString(ScopedKeyView const& key) const ;
    [[nodiscard]] std::string memberTypeString(ScopedKey const& key) const ;

    [[nodiscard]] std::size_t memberSize(ScopedKeyView const& key) const ;
    [[nodiscard]] std::size_t memberSize(ScopedKey const& key) const ;

    //------------------------------------------
    // Member manipulation

    void removeMember(ScopedKeyView const& key);
    void removeMember(ScopedKey const& key);

    void moveMember(ScopedKeyView const& fromKey, ScopedKeyView const& toKey);
    void moveMember(ScopedKey const& fromKey, ScopedKey const& toKey);
    void moveMember(ScopedKeyView const& fromKey, ScopedKey const& toKey);
    void moveMember(ScopedKey const& fromKey, ScopedKeyView const& toKey);

    void copyMember(ScopedKeyView const& fromKey, ScopedKeyView const& toKey);
    void copyMember(ScopedKey const& fromKey, ScopedKey const& toKey);
    void copyMember(ScopedKeyView const& fromKey, ScopedKey const& toKey);
    void copyMember(ScopedKey const& fromKey, ScopedKeyView const& toKey);

    void ensureArray(ScopedKeyView const& key);
    void ensureArray(ScopedKey const& key);

    //------------------------------------------
    // Member listing

    [[nodiscard]] std::vector<ScopedKey> listAvailableKeys(ScopedKeyView const& key) const ;
    [[nodiscard]] std::vector<ScopedKey> listAvailableKeys(ScopedKey const& key) const ;

    // Helper struct for holding a member name as well as its full key
    struct MemberAndKey {
        std::string member;
        ScopedKey key;
    };

    [[nodiscard]] std::vector<MemberAndKey> listAvailableMembersAndKeys(ScopedKeyView const& key) const ;
    [[nodiscard]] std::vector<MemberAndKey> listAvailableMembersAndKeys(ScopedKey const& key) const ;

    [[nodiscard]] std::vector<std::string> listAvailableMembers(ScopedKeyView const& key) const ;
    [[nodiscard]] std::vector<std::string> listAvailableMembers(ScopedKey const& key) const ;

    //------------------------------------------
    // Serialize/Deserialize

    [[nodiscard]] std::string serialize() const ;
    [[nodiscard]] std::string serialize(ScopedKeyView const& key) const ;
    [[nodiscard]] std::string serialize(ScopedKey const& key) const ;

    void deserialize(std::string_view serialOrLink);

    //------------------------------------------
    // Transform

    /**
     * @brief Transforms the Scope based on a provided transformation
     * @details Must be a single transformation! Even on failure, this will potentially modify data!
     * @param args The arguments to parse
     * @return True if the transformation was successful, false otherwise.
     */
    bool transform(Utility::Args::SegmentedStringView const& args);

    //------------------------------------------
    // Access test

    /**
     * @brief Asserts access to the given key within this scope.
     * @details If access is not granted, this function will throw a runtime error.
     *          This may be used in any class constructors or functions that require guaranteed access to certain keys,
     *          to catch access violations early.
     * @param key The scoped key to check access for.
     */
    void assertAccess(ScopedKeyView const& key) const ;
    void assertAccess(ScopedKey const& key) const ;

    [[nodiscard]] bool isDummy() const ;
};
} // namespace Nebulite::Data
#include "Nebulite/Data/Document/JsonScope.tpp" // NOLINT(misc-include-cleaner)
#endif // NEBULITE_DATA_DOCUMENT_JSONSCOPE_HPP
