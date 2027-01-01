//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cstddef>
#include <cstdint> // NOLINT
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

// Nebulite
#include "Nebulite/Data/Document/JsonCache.hpp"
#include "Nebulite/Data/Document/PathHasher.hpp"
#include "Nebulite/Data/Document/SimpleValue.hpp"

//------------------------------------------
namespace Nebulite::Data {

CacheAllocator::CacheAllocator(double const iv) : initValue(iv) {
    cacheLines.emplace_back(std::make_unique<CacheLine>(CacheLine{initValue}));
}

CacheAllocator::CacheAllocator(CacheAllocator&& other) noexcept
    : cacheLines(std::move(other.cacheLines))
    , currentCacheLineIndex(other.currentCacheLineIndex)
    , initValue(other.initValue) {}

CacheAllocator& CacheAllocator::operator=(CacheAllocator&& other) noexcept {
    cacheLines = std::move(other.cacheLines);
    currentCacheLineIndex = other.currentCacheLineIndex;
    initValue = other.initValue;
    return *this;
}

CacheAllocator::~CacheAllocator() = default;

CacheEntry::CacheEntry(CacheAllocator& allocator) : stableDoublePointer(allocator.allocate<2>()) {
    lastDoubleValue = stableDoublePointer + 1;
}

CacheEntry::CacheEntry(CacheAllocator& allocator, std::string_view const key) : CacheEntry(allocator) {
    if (auto signature = PathHasher::tryHash(key)) {
        pathSignature = std::move(*signature);
    }
}

CacheEntry::~CacheEntry() = default;

void CacheEntry::updateNumericValue(){
    if (stableDoublePointerWasModified()) {
        // Value changed since last check
        *lastDoubleValue = *stableDoublePointer;
        value = *stableDoublePointer;
        state = State::dirty;
    }
}

void CacheEntry::markAsDeleted() {
    state = State::deleted;
    value = standardNumericValue;
    *stableDoublePointer = standardNumericValue;
    *lastDoubleValue = standardNumericValue;
}

void CacheEntry::setValueClean(SimpleValue const& newValue) {
    state = State::clean;
    value = newValue;
    *stableDoublePointer = convertTo<double>().value_or(standardNumericValue);
    *lastDoubleValue = *stableDoublePointer;
}

void CacheEntry::setValueDirty(SimpleValue const& newValue) {
    state = State::dirty;
    value = newValue;
    *stableDoublePointer = convertTo<double>().value_or(standardNumericValue);
    *lastDoubleValue = *stableDoublePointer;
}

CacheEntry& JsonCache::createNewCacheEntry(std::string_view const key) {
    auto const newEntry = std::make_shared<CacheEntry>(allocator, key);
    KeyAndEntry vectorEntry(std::string(key), newEntry);
    if (cacheVector.size() == cacheVector.capacity()) {
        if (cacheVector.size() == cacheVector.max_size()) {
            throw std::length_error("JSON cache scan storage is full");
        }
        cacheVector.reserve(std::min(cacheVector.max_size(), cacheVector.size() + std::max(cacheVector.size(), 1UZ)));
    }
    if (!cache.try_emplace(vectorEntry.first, newEntry).second) {
        throw std::logic_error("Duplicate JSON cache entry: " + vectorEntry.first);
    }
    // All allocation precedes the map commit; appending the prepared pair cannot throw.
    static_assert(std::is_nothrow_move_constructible_v<KeyAndEntry>);
    cacheVector.push_back(std::move(vectorEntry));
    return *newEntry.get();
}

JsonCache::JsonCache() : allocator(CacheEntry::standardNumericValue) {}

JsonCache::JsonCache(JsonCache&& other) noexcept = default;

JsonCache& JsonCache::operator=(JsonCache&& other) noexcept = default;

JsonCache::~JsonCache() {
    cache.clear();
    cacheVector.clear();
}

void JsonCache::clear() {
    relatedViews.reset();
    cache.clear();
    cacheVector.clear();
}

bool JsonCache::isRelatedToKey(std::string_view const key, std::string_view const parentKey) {
    if (parentKey.empty()) {
        return true;
    }
    if (!key.starts_with(parentKey) || key.size() == parentKey.size()) {
        return false;
    }
    char const next = key[parentKey.size()];
    return next == '.' || next == '[';
}

std::optional<std::span<std::size_t const>> JsonCache::relatedIndices(std::string_view const parentKey) const {
    if (!relatedViews) {
        relatedViews = std::make_unique<RelatedViews>();
    }
    auto& views = relatedViews->entries;
    auto it = views.find(parentKey);
    if (it == views.end()) {
        if (views.size() == maximumRelatedViews) {
            evictRelatedView();
        }
        it = views.try_emplace(std::string(parentKey)).first;
    }
    auto& view = it->second;
    view.lastUsed = ++relatedViews->clock;
    if (view.warmupRequestsRemaining > 0) {
        --view.warmupRequestsRemaining;
        return std::nullopt;
    }
    return updateRelatedView(view, parentKey);
}

void JsonCache::evictRelatedView() const {
    auto& metadata = *relatedViews;
    auto& views = metadata.entries;
    auto victim = std::ranges::find_if(views, [](auto const& pair) { return !pair.second.admitted; });
    if (victim == views.end() || metadata.clock >= metadata.nextAgingCheck) {
        auto const oldest = std::ranges::min_element(views, {}, [](auto const& pair) { return pair.second.lastUsed; });
        if (victim == views.end() || metadata.clock - oldest->second.lastUsed >= maximumIdleRelatedViewRequests) {
            victim = oldest;
            // Let rotating workloads refresh other hot scopes before another aging eviction.
            metadata.nextAgingCheck = metadata.clock + minimumRequestsBetweenAgingChecks;
        } else {
            metadata.nextAgingCheck = metadata.clock + maximumRelatedViews;
        }
    }
    views.erase(victim);
}

std::optional<std::span<std::size_t const>> JsonCache::existingRelatedIndices(std::string_view const parentKey) const {
    if (!relatedViews) {
        return std::nullopt;
    }
    auto const it = relatedViews->entries.find(parentKey);
    if (it == relatedViews->entries.end() || !it->second.admitted) {
        return std::nullopt;
    }
    it->second.lastUsed = ++relatedViews->clock;
    return updateRelatedView(it->second, parentKey);
}

std::optional<std::span<std::size_t const>> JsonCache::updateRelatedView(RelatedView& view, std::string_view const parentKey) const {
    if (view.oversized) {
        return std::nullopt;
    }
    while (view.inspected < cacheVector.size()) {
        if (isRelatedToKey(cacheVector[view.inspected].first, parentKey)) {
            if (view.indices.size() < maximumRelatedViewIndices && view.indices.size() == view.indices.capacity()) {
                view.indices.reserve(std::min(maximumRelatedViewIndices, std::max(8UZ, 2 * view.indices.capacity())));
            }
            if (view.indices.size() == maximumRelatedViewIndices || view.indices.capacity() > maximumRelatedViewIndices) {
                view.oversized = true;
                view.admitted = false;
                decltype(view.indices){}.swap(view.indices);
                return std::nullopt;
            }
            view.indices.push_back(view.inspected);
        }
        ++view.inspected;
    }
    view.admitted = true;
    return std::span<std::size_t const>(view.indices);
}

void JsonCache::deleteEntry(std::string_view const key) {
    if (auto const it = cache.find(key); it != cache.end()) {
        it->second->markAsDeleted();
    }
}

[[nodiscard]] auto JsonCache::begin() const [[clang::lifetimebound]] -> decltype(cacheVector.begin()) {
    return cacheVector.begin();
}

[[nodiscard]] auto JsonCache::end() const [[clang::lifetimebound]] -> decltype(cacheVector.end()) {
    return cacheVector.end();
}

[[nodiscard]] std::optional<CacheEntry&> JsonCache::find(std::string_view const key) const {
    if (auto const it = cache.find(key); it != cache.end()) {
        return *it->second;
    }
    return std::nullopt;
}

} // namespace Nebulite::Data
