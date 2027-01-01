#ifndef NEBULITE_DATA_DOCUMENT_JSONCACHE_HPP
#define NEBULITE_DATA_DOCUMENT_JSONCACHE_HPP

//------------------------------------------
// Includes

// Standard library
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint> // NOLINT
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

// External
#include <absl/hash/hash.h>

// Nebulite
#include "Nebulite/Data/Document/SimpleValue.hpp"
#include "Nebulite/Utility/CompileTimeEvaluate.hpp"

//------------------------------------------
namespace Nebulite::Data {

/**
 * @brief The amount of pre-cached double values per Document.
 */
static auto constexpr cachelineSize = 1024 / sizeof(double);

// Make sure cache size is a power of two for optimal performance
static_assert(Utility::CompileTimeEvaluate::isPowerOfTwo(cachelineSize), "cachelineSize must be a power of two for optimal performance.");
static_assert(cachelineSize > 0, "cachelineSize must be positive.");

/**
 * @brief Handles fixed size continuous memory cache allocation
 */
class CacheAllocator {
    using CacheLine = std::array<double, cachelineSize>;

    std::vector<std::unique_ptr<CacheLine>> cacheLines;
    std::size_t currentCacheLineIndex = 0;
    double initValue;

public:
    explicit CacheAllocator(double iv);

    // No copy, allow move
    CacheAllocator(CacheAllocator const&) = delete;
    CacheAllocator& operator=(CacheAllocator const&) = delete;
    CacheAllocator(CacheAllocator&& /*other*/) noexcept ;
    CacheAllocator& operator=(CacheAllocator&& /*other*/) noexcept ;

    ~CacheAllocator();

    template<std::size_t N>
    double* allocate() {
        static_assert(N > 0, "N must be greater than 0");
        static_assert(N <= cachelineSize, "Requested amount is too large");
        if (currentCacheLineIndex + N > cachelineSize) {
            cacheLines.emplace_back(std::make_unique<CacheLine>(CacheLine{initValue}));
            currentCacheLineIndex = 0;
        }
        double* result = cacheLines.back()->data() + currentCacheLineIndex;
        currentCacheLineIndex += N;
        return result;
    }
};

/**
 * @struct CacheEntry
 * @brief Represents a cached entry in the JSON document, including its value, state, and stable pointer for double values.
 */
struct CacheEntry {
    /**
     * @brief Standard numeric value used for initializing cache entries and failed variant conversions
     */
    static double constexpr standardNumericValue = 0.0;

    //------------------------------------------
    // Constructors

    explicit CacheEntry([[clang::lifetimebound]] CacheAllocator& allocator);

    CacheEntry([[clang::lifetimebound]] CacheAllocator& allocator, std::string_view key);

    ~CacheEntry();

    //------------------------------------------
    // No copying or moving

    CacheEntry(CacheEntry const&) = delete;
    CacheEntry& operator=(CacheEntry const&) = delete;
    CacheEntry(CacheEntry&&) = delete;
    CacheEntry& operator=(CacheEntry&&) = delete;

    [[nodiscard]] bool stableDoublePointerWasModified() const {
        // Detect signed-zero changes without repeatedly dirtying unchanged NaNs.
        return std::bit_cast<std::uint64_t>(*stableDoublePointer) != std::bit_cast<std::uint64_t>(*lastDoubleValue);
    }

    /**
     * @brief Rejects incompatible signatures while allowing paths without an available signature.
     */
    [[nodiscard]] bool mayMatchPathSignature(std::string_view const parentSignature) const {
        return pathSignature.empty() || pathSignature.starts_with(parentSignature);
    }

    void updateNumericValue();

    void markAsDeleted();

    void setValueClean(SimpleValue const& newValue);

    void setValueDirty(SimpleValue const& newValue);

    template <typename NewType>
    std::optional<NewType> convertTo();

    /**
     * @brief Checks dirty state and externally modified numeric storage, excluding malformed keys.
     */
    [[nodiscard]] bool needsFlush() const {
        return state != State::malformed
            && (state == State::dirty || stableDoublePointerWasModified());
    }

    //------------------------------------------
    // Data members

    /**
     * @enum State
     * @brief Represents the state of a cached entry in the JSON document.
     *        How it works:
     *        - On reloading a full document, all entries become DELETED.
     *        - If we access a double pointer of a deleted/nonexistent value, we mark the entry as VIRTUAL,
     *          as it's a resurrected entry, but its potentially not the real value due to casting.
     *        - A value becomes DIRTY if it was previously CLEAN, and we notice a change in its double value.
     *        - On flushing, all DIRTY entries become CLEAN again. VIRTUAL entries remain VIRTUAL as they are not flushed.
     *        - Values may be marked DELETED if their parent is modified or deleted.
     */
    enum class State : std::uint8_t {
        clean, // Synchronized with RapidJSON document, real value. NOTE: This may be invalid at any time if double pointer is used elsewhere! This just marks the last known state.
        dirty, // Modified in cache, needs flushing to RapidJSON, real value
        derived, // Deleted/nonexistent entry that was accessed via double pointer
        deleted, // Deleted entry due to deserialization or child invalidation, inner value is invalid
        malformed, // A key that is known to be malformed due to transformations. Used in getStableDoublePointer for integrity.
    };

    SimpleValue value = standardNumericValue;
    double* lastDoubleValue = nullptr;
    double* stableDoublePointer = nullptr; // Stable pointer to double value
    State state = State::dirty; // Default to dirty: each new entry needs flushing

    /**
     * @brief Cached conservative path filter, retained through value changes and deletion.
     * @details An empty signature is a wildcard for root or unsupported paths, including
     *          non-decimal index aliases. Exact string checks still determine their relationship.
     */
    std::string pathSignature;
};

class JsonCache {
    /**
     * @struct KeyHasher
     * @brief Retains fast heterogeneous Abseil hashing in exception-safe lookup containers.
     */
    struct KeyHasher {
        using is_transparent = void;

        // Omitting noexcept lets libstdc++ retain hashes rather than rehash long paths.
        [[nodiscard]] std::size_t operator()(std::string_view const key) const {
            return absl::Hash<std::string_view>{}(key);
        }
    };

    /**
     * @brief Allocation of numeric values (both the stable double pointer and its reference value)
     */
    CacheAllocator allocator;

    /**
     * @brief The Caching system used for fast access to frequently used values.
     */
    std::unordered_map<std::string, std::shared_ptr<CacheEntry>, KeyHasher, std::equal_to<>> cache;

    using KeyAndEntry = std::pair<std::string, std::shared_ptr<CacheEntry>>;

    /**
     * @brief Iteration-friendly vector of CacheEntries
     */
    std::vector<KeyAndEntry> cacheVector;

    /**
     * @struct RelatedView
     * @brief Retains exact subtree membership by append-stable cache indices.
     */
    struct RelatedView {
        std::vector<std::size_t> indices;
        std::size_t inspected = 0;
        std::size_t lastUsed = 0;
        std::uint8_t warmupRequestsRemaining = 2;
        bool admitted = false;
        bool oversized = false;
    };

    /**
     * @struct RelatedViews
     * @brief Lazily allocated query metadata, kept out of small and temporary documents.
     */
    struct RelatedViews {
        std::unordered_map<std::string, RelatedView, KeyHasher, std::equal_to<>> entries;
        std::size_t clock = 0;
        std::size_t nextAgingCheck = 0;
    };

    mutable std::unique_ptr<RelatedViews> relatedViews;
    static auto constexpr maximumRelatedViews = 64UZ;
    static auto constexpr minimumCacheSizeForRelatedViews = 256UZ;
    static auto constexpr maximumRelatedViewIndices = 4096UZ;
    static auto constexpr maximumIdleRelatedViewRequests = 4 * maximumRelatedViews;
    static auto constexpr minimumRequestsBetweenAgingChecks = 2UZ;

    /**
     * @brief Evicts cold metadata unless an admitted scope has become stale.
     * @details Spaces aging evictions briefly so returning scopes can refresh retained views.
     */
    void evictRelatedView() const;

    /**
     * @brief Updates append-stable membership, falling back if its index budget is exceeded.
     */
    [[nodiscard]] std::optional<std::span<std::size_t const>> updateRelatedView(RelatedView& view, std::string_view parentKey) const;

    /**
     * @brief Creates a new cache entry for the given key and returns a reference to it.
     * @param key The key for which to create a new cache entry.
     * @return A reference to the newly created cache entry.
     */
    CacheEntry& createNewCacheEntry(std::string_view key);

public:
    JsonCache();

    JsonCache(JsonCache const&) = delete;
    JsonCache& operator=(JsonCache const&) = delete;

    JsonCache(JsonCache&& other) noexcept ;
    JsonCache& operator=(JsonCache&& other) noexcept ;

    ~JsonCache();

    /**
     * @brief Clears the cache, removing all entries and resetting the cache vector.
     * @details This function should only be called when the JSON document is being destroyed
     *          or when it is guaranteed that no stable double pointers are in use.
     * @todo Using Utility::Promise would be nice, but we cannot reference JSON from here due to circular dependency issues.
     *       This is not a big issue as a promise does nothing and is only a programming convenience, but it would be nice to have.
     */
    void clear();

    /**
     * @brief Deletes a cache entry by its key.
     * @param key The key of the cache entry to delete.
     */
    void deleteEntry(std::string_view key);

    /**
     * @brief Checks whether the cache contains no entries.
     * @details Deleted entries remain cached and count as entries.
     * @return True if the cache vector is empty.
     */
    [[nodiscard]] bool empty() const noexcept {
        return cacheVector.empty();
    }

    /**
     * @brief Enables memoized subtree scans only for sufficiently large caches.
     */
    [[nodiscard]] bool useRelatedViews() const noexcept {
        return cacheVector.size() >= minimumCacheSizeForRelatedViews;
    }

    /**
     * @brief Returns exact subtree membership on the third request for a parent.
     * @details The first two requests return std::nullopt so cold scopes (parents without an
     *          admitted membership view) use the normal scan.
     *          Retains at most 64 views and inspects only newly appended entries.
     *          Deleted entries keep their indices and membership.
     *          Stale admitted scopes can be evicted despite cold records. Each view retains
     *          at most 4096 indices, bounding index buffers to 2 MiB on 64-bit platforms.
     *          Oversized scopes use flat scans until clear or eviction; entries only append.
     *          The returned span is valid until the next membership query or clear.
     */
    [[nodiscard]] std::optional<std::span<std::size_t const>> relatedIndices(std::string_view parentKey) const [[clang::lifetimebound]];

    /**
     * @brief Reuses an admitted view without allocating metadata or recording a cold scope.
     * @details Refreshes membership for appended entries and the view's usage timestamp.
     *          The span has the same lifetime as the result of relatedIndices.
     */
    [[nodiscard]] std::optional<std::span<std::size_t const>> existingRelatedIndices(std::string_view parentKey) const [[clang::lifetimebound]];

    /**
     * @brief Accesses an entry using an index returned by relatedIndices.
     */
    [[nodiscard]] auto const& entryAt(std::size_t const index) const [[clang::lifetimebound]] {
        return cacheVector[index];
    }

    /**
     * @brief Checks the original dot/bracket subtree relationship, including root.
     */
    [[nodiscard]] static bool isRelatedToKey(std::string_view key, std::string_view parentKey);

    /**
     * @brief Returns an iterator to the beginning of the cache vector.
     * @return An iterator to the beginning of the cache vector.
     */
    [[nodiscard]] auto begin() const [[clang::lifetimebound]] -> decltype(cacheVector.begin());

    /**
     * @brief Returns an iterator to the end of the cache vector.
     * @return An iterator to the end of the cache vector.
     */
    [[nodiscard]] auto end() const [[clang::lifetimebound]] -> decltype(cacheVector.end()) ;

    /**
     * @brief Finds a cache entry by its key.
     * @param key The key of the cache entry to find.
     * @return An optional reference to the cache entry if found, or std::nullopt if not found.
     */
    [[nodiscard]] std::optional<CacheEntry&> find(std::string_view key) const [[clang::lifetimebound]] ;

    /**
     * @brief Inserts a new cache entry with the given key and applies a modifier function to it.
     * @tparam F The type of the modifier function, which must be invocable with a CacheEntry& and return void.
     * @param key The key of the cache entry to insert.
     * @param modifier The modifier function to apply to the new cache entry.
     */
    template<typename F>
    void insert(std::string_view key, F&& modifier);

    /**
     * @brief Inserts a new cache entry with the given key, applies a modifier function to it, and returns a value using a return function.
     * @tparam R The type of the value to return.
     * @tparam ModifierFunc The type of the modifier function, which must be invocable with a CacheEntry& and return void.
     * @tparam ReturnFunc The type of the return function, which must be invocable with a CacheEntry& and return R.
     * @param key The key of the cache entry to insert.
     * @param modifierFunc The modifier function to apply to the new cache entry.
     * @param returnFunc The return function to use for retrieving the value.
     * @return The value returned by the return function.
     */
    template<typename R, typename ModifierFunc, typename ReturnFunc>
    R insertAndGet(std::string_view key, ModifierFunc&& modifierFunc, ReturnFunc&& returnFunc);
};

} // namespace Nebulite::Data
#include "Nebulite/Data/Document/JsonCache.tpp" // NOLINT(misc-include-cleaner)
#endif // NEBULITE_DATA_DOCUMENT_JSONCACHE_HPP
