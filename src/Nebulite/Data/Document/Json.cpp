//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <cassert>
#include <complex>
#include <cstddef>
#include <cstdint> // NOLINT
#include <expected>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// External
#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

// Nebulite
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonCache.hpp"
#include "Nebulite/Data/Document/JsonMetadata.hpp"
#include "Nebulite/Data/Document/JsonScope.hpp"
#include "Nebulite/Data/Document/JsonTransformer.hpp"
#include "Nebulite/Data/Document/PathHasher.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.tpp" // NOLINT TODO: why is this required? Without it, clang-tidy says "no header providing xyz is directly included"
#include "Nebulite/Data/Document/SimpleValue.hpp"
#include "Nebulite/Data/Document/SimpleValueError.hpp"
#include "Nebulite/Math/Equality.hpp"
#include "Nebulite/Module/Base/TransformationModule.hpp"
#include "Nebulite/Nebulite.hpp"
#include "Nebulite/Utility/StringHandler.hpp"

//------------------------------------------
namespace {
bool isRelatedToKey(std::string_view const key, std::string_view const parentKey) {
    // If the parent key is empty, all keys are considered related
    if (parentKey.empty()) {
        return true;
    }

    // If the key does not start with the parent key, or if they are equal, they are not related
    if (!key.starts_with(parentKey) || key.length() == parentKey.length()) {
        return false;
    }

    // At this point, we know that the key starts with the parent key and is longer than it.
    // If the next character after the parent key is a dot or an array open bracket, then the key is related to the parent key.
    char const next = key[parentKey.length()];
    return next == Nebulite::Data::Json::SpecialCharacter::dot
        || next == Nebulite::Data::Json::SpecialCharacter::arrayOpen;
}
} // namespace

//------------------------------------------
namespace Nebulite::Data {

//------------------------------------------
// Cache System

//------------------------------------------
//#define JSON_USE_OLD_FLUSH
//------------------------------------------

#ifdef JSON_USE_OLD_FLUSH

void Json::synchronizeChildren(std::string_view const parentKey) const {
    auto cacheToSync = cache // NOLINT
        | std::views::filter([&](auto& pair) {
            auto const& [entryKey, entry] = pair;
            return isRelatedToKey(entryKey, parentKey);
        });

    // Find all child keys and invalidate them
    for (auto const& [key, entry] : cacheToSync) {
        if (auto const variant = RjDirectAccess::getSimpleValue(key, doc); variant.has_value()) {
            entry->setValueClean(variant.value());
        }
        else {
            entry->markAsDeleted();
        }
    }
}

void Json::flush(std::string_view const key) const {
    auto const parentKey = findParentKey(key);

    auto cacheToSync = cache // NOLINT
        | std::views::filter([&](auto& pair) {
            auto const& [entryKey, entry] = pair;
            return entry->state != CacheEntry::State::malformed
                && isRelatedToKey(entryKey, parentKey);
        });

    for (auto const& [entryKey, entry] : cacheToSync) {
        // Every dirty entry is flushed back to the document and marked clean
        entry->updateNumericValue();
        if (entry->state == CacheEntry::State::dirty) {
            if (!RjDirectAccess::set(entryKey, entry->value, doc, doc.GetAllocator())) {
                throw std::runtime_error("Failed to flush key to document: " + std::string(entryKey));
            }
            entry->state = CacheEntry::State::clean;
        }
    }
}

#else // JSON_USE_OLD_FLUSH

void Json::synchronizeChildren(std::string_view const parentKey) const {
    if (cache.empty()) {
        return;
    }
    auto const parentSignature = parentKey.empty() ? std::nullopt : PathHasher::tryHash(parentKey);
    auto cacheToSync = cache // NOLINT
        | std::views::filter([&](auto& pair) {
            auto const& [entryKey, entry] = pair;
            return (!parentSignature || entry->mayMatchPathSignature(*parentSignature))
                && isRelatedToKey(entryKey, parentKey);
        });

    // Find all child keys and invalidate them
    for (auto const& [key, entry] : cacheToSync) {
        if (auto const variant = RjDirectAccess::getSimpleValue(key, doc); variant.has_value()) {
            entry->setValueClean(variant.value());
        }
        else {
            entry->markAsDeleted();
        }
    }
}

void Json::flush(std::string_view const key) const {
    if (cache.empty()) {
        return;
    }
    std::string_view parentKey;
    std::optional<std::string> parentSignature;
    bool parentComputed = false;

    for (auto const& [entryKey, entry] : cache) {
        if (entry->state == CacheEntry::State::malformed) {
            continue;
        }

        // Most entries are unchanged; avoid comparing their paths on every flush.
        if (entry->state != CacheEntry::State::dirty && !entry->stableDoublePointerWasModified()) {
            continue;
        }

        // Delay parent lookup and encoding until a candidate needs flushing.
        if (!parentComputed) {
            parentKey = findParentKey(key);
            if (!parentKey.empty()) {
                parentSignature = PathHasher::tryHash(parentKey);
            }
            parentComputed = true;
        }
        if (parentSignature && !entry->mayMatchPathSignature(*parentSignature)) {
            continue;
        }
        if (!isRelatedToKey(entryKey, parentKey)) {
            continue;
        }

        // Every dirty entry is flushed back to the document and marked clean
        entry->updateNumericValue();
        if (entry->state == CacheEntry::State::dirty) {
            if (!RjDirectAccess::set(entryKey, entry->value, doc, doc.GetAllocator())) {
                throw std::runtime_error("Failed to flush key to document: " + std::string(entryKey));
            }
            entry->state = CacheEntry::State::clean;
        }
    }
}

#endif // JSON_USE_OLD_FLUSH

//------------------------------------------
// Return Value Transformation system

bool Json::getSubDocWithTransformations(std::string_view const key, Json& outDoc) const {
    auto args = splitKeyWithTransformations(key);
    auto const argsView = Utility::Args::SegmentedStringView(args.data(), args.size()).subspan(1); // Skip the base key
    outDoc = getSubDoc(args[0]); // First argument is the base key, which we use to initialize the output document
    return JsonTransformer::instance().parse(argsView, outDoc);
}

std::vector<std::string_view> Json::splitKeyWithTransformations(std::string_view const key) {
    auto result = Utility::StringHandler::splitOnSameDepth(key, SpecialCharacter::transformationPipe);
    for (auto& arg : result) {
        if (arg.starts_with(SpecialCharacter::transformationPipe)) {
            arg = arg.substr(1);
        }
    }
    std::erase_if(result, [](std::string_view const arg) { return arg.empty(); });
    if (!key.empty() && key.starts_with(SpecialCharacter::transformationPipe)) {
        // No key provided, assume root and push back an empty string
        result.insert(result.begin(), "");
    }
    assert(!result.empty()); // Should always have at least one element (the base key)
    return result;
}

//------------------------------------------
// Constructor/Destructor

Json::Json() = default;

Json::~Json() {
    std::scoped_lock const lockGuard(mtx);
    doc.SetObject();
}

//------------------------------------------
// Move

Json& Json::operator=(Json&& other) noexcept {
    if (this != &other) {
        std::scoped_lock const lockGuard(mtx, other.mtx);
        doc = std::move(other.doc);
        cache = std::move(other.cache);
    }
    return *this;
}

Json::Json(Json&& other) noexcept : cache(std::move(other.cache)), doc(std::move(other.doc)) {}

//------------------------------------------
// Scope sharing

JsonScope& Json::fullScope() {
    std::scoped_lock const lockGuard(mtx);
    if (!fullScopeInstance) {
        fullScopeInstance = std::make_unique<JsonScope>(*this, "");
    }
    return *fullScopeInstance;
}

JsonScope& Json::shareManagedScope(std::string_view const prefix) {
    std::scoped_lock const lockGuard(mtx);

    if (auto const it = managedScopes.find(prefix); it != managedScopes.end()) {
        return *it->second;
    }
    managedScopes[prefix] = std::make_unique<JsonScope>(*this, std::string(prefix));
    return *managedScopes[prefix];
}

JsonScope& Json::getDummyScope() {
    std::scoped_lock const lockGuard(mtx);
    if (!dummyScopeInstance) {
        dummyScopeInstance = std::make_unique<JsonScope>(*this, std::nullopt);
    }
    return *dummyScopeInstance;
}

//------------------------------------------
// Custom copy method

void Json::copyFrom(Json const& other) {
    setSubDoc("", other);
}

//------------------------------------------
// Static helpers

bool Json::isJsonOrJsonc(std::string_view const str) {
    return RjDirectAccess::isJsonOrJsonc(str);
}

std::string_view Json::findParentKey(std::string_view const key) {
    if (key.empty()) {
        return {}; // Key is root -> parent of root is root
    }
    std::size_t const lastPos = key.find_last_of(".]");
    if (lastPos == std::string_view::npos || lastPos == 0) {
        return {}; // Single member: Parent is root
    }
    if (lastPos == key.length() - 1) {
        return findParentKey(key.substr(0, key.length() > 1 ? key.length() - 1 : 0));
    }
    if (key[lastPos] == ']') {
        return key.substr(0, lastPos+1);
    }
    return key.substr(0, lastPos);
}

//------------------------------------------
// Get methods

std::expected<SimpleValue, SimpleValueRetrievalError> Json::getVariant(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // Check for transformations
    if (key.contains(SpecialCharacter::transformationPipe)) {
        if (Json tmp; getSubDocWithTransformations(key, tmp)) {
            return tmp.getVariant(Module::Base::TransformationModule::rootKeyStr);
        }
        return std::unexpected{SimpleValueRetrievalError::transformationFailure};
    }

    // Check cache first
    if (!std::ranges::any_of(cache, [&key](auto const& pair) {
        auto& [cachedKey, entry] = pair;
        return cachedKey.starts_with(key)
            && cachedKey != key
            && entry->state != CacheEntry::State::deleted
            && !entry->stableDoublePointerWasModified();
    })) {
        // Checking for malformed shouldn't be necessary, but just in case
        auto const entry = cache.find(key);
        if (entry.has_value() && entry.value().state == CacheEntry::State::malformed) {
            Global::capture().error.println("Warning: Attempted to access malformed key in getVariant(): ", key);
            Global::capture().error.println("This is a serious logic issue, the malformed key check should have happened already. Please report to the developers!");
            return std::unexpected{SimpleValueRetrievalError::malformedKey};
        }

        if (entry.has_value() && entry.value().state != CacheEntry::State::deleted) {
            // Entry exists and is not deleted
            entry.value().updateNumericValue();
            return entry.value().value;
        }
    }

    // Check document, if not in cache
    flush(key);
    return getSimpleValueFromDocument(key);
}

Json Json::getSubDoc(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // Check if a transformation is present
    if (key.contains(SpecialCharacter::transformationPipe)) {
        if (Json tmp; getSubDocWithTransformations(key, tmp)) {
            return tmp;
        }
        return Json{};
    }

    // Transformation dispatch already flushes its base key through getSubDoc.
    flush(key);

    if (rapidjson::Value const* keyVal = RjDirectAccess::traversePath(key, doc); keyVal != nullptr) {
        // turn keyVal to doc
        Json json;
        json.doc.CopyFrom(*keyVal, json.doc.GetAllocator());
        return json;
    }
    return Json{};
}

std::vector<JsonMetadata::FlatTreeNode> Json::flattenTree(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);
    if (key.contains(SpecialCharacter::transformationPipe)) {
        Json transformed;
        if (!getSubDocWithTransformations(key, transformed)) {
            throw std::runtime_error("Failed to apply transformations while flattening JSON key: " + std::string(key));
        }
        return transformed.flattenTree();
    }

    flush(key);
    auto const* value = RjDirectAccess::traversePath(key, doc);
    if (!value) {
        throw std::out_of_range("Cannot flatten missing JSON key: " + std::string(key));
    }
    return RjDirectAccess::flattenTree(*value);
}

std::optional<std::complex<double>> Json::getComplex(std::string_view const key) const {
    auto const memberKey = [key](std::string_view const member) {
        return key.empty()
            ? std::string(member)
            : std::string(key) + "." + std::string(member);
    };
    auto const realKey = memberKey(RjDirectAccess::complexRealMember);
    auto const imaginaryKey = memberKey(RjDirectAccess::complexImaginaryMember);
    auto const realPart = get<double>(realKey);
    if (auto const imaginaryPart = get<double>(imaginaryKey); realPart.has_value() && imaginaryPart.has_value()) {
        return std::complex(realPart.value(), imaginaryPart.value());
    }
    return std::nullopt;
}

double* Json::getStableDoublePointer(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // Check for transformations
    // TODO: could this be an assert?
    if (key.contains(SpecialCharacter::transformationPipe)) {
        throw std::runtime_error("Transformations are not supported in getStableDoublePointer()");
    }

    // Check cache first
    if (auto const entry = cache.find(key); entry.has_value()) {
        // If the entry is deleted, we need to update its value from the document
        if (entry.value().state == CacheEntry::State::deleted) {
            *entry.value().stableDoublePointer = get<double>(key).value_or(0.0); // Default to 0.0 if retrieval fails
            *entry.value().lastDoubleValue = *entry.value().stableDoublePointer;
            entry.value().state = CacheEntry::State::derived;
        }
        return entry.value().stableDoublePointer;
    }

    // Try loading from document into cache
    if (auto const* val = RjDirectAccess::traversePath(key, doc); val != nullptr) {
        if (auto const& v = RjDirectAccess::getSimpleValue(val); v.has_value()) {
            // Insert into cache and return value
            return cache.insertAndGet<double*>(
                key,
                [v](CacheEntry& entry) {
                    entry.setValueClean(v.value());
                }, [](CacheEntry const& entry) {
                    return entry.stableDoublePointer;
                }
            );
        }
    }

    // If loading from document failed, create a new derived entry
    return cache.insertAndGet<double*>(
        key,
        [](CacheEntry& entry) {
            entry.value = CacheEntry::standardNumericValue;
            *entry.stableDoublePointer = CacheEntry::standardNumericValue;
            *entry.lastDoubleValue = CacheEntry::standardNumericValue;
            entry.state = CacheEntry::State::derived;
        },
        [](CacheEntry const& entry) {
            return entry.stableDoublePointer;
        }
    );
}

std::unique_lock<std::recursive_mutex> Json::lock() const {
    return std::unique_lock(mtx);
}

//------------------------------------------
// Set methods

void Json::setVariant(std::string_view const key, SimpleValue const& val) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation

    // Check if key is valid
    if (!RjDirectAccess::isValidKey(key)) {
        Global::capture().error.println("Invalid key: ", key);
        return;
    }

    // Check if key contains transformations
    if (key.contains(SpecialCharacter::transformationPipe)) {
        Global::capture().error.println("Transformations are not supported in set(): ", key);
        return;
    }

    // Set value in cache
    if (auto const entry = cache.find(key); entry.has_value()) {
        // Existing cache value, structure validity guaranteed
        entry.value().setValueDirty(val);
    } else {
        // New cache value, structural validity is not guaranteed
        // so we flush contents into the rapidjson document after inserting

        // Synchronize structure
        synchronizeChildren(key);

        // Create new entry directly in DIRTY state
        cache.insert(key, [val](CacheEntry& newEntry) {
            newEntry.setValueDirty(val);
        });

        // Flush to RapidJSON document for structural integrity
        flush(key);
    }
}

void Json::setSubDoc(std::string_view const key, Json const& child, std::string_view const childKey) {
    std::scoped_lock const lockGuard(mtx);

    // Delete cache entry
    cache.deleteEntry(key);

    // Flush own contents
    flush(key);
    helperNonConstVar++; // Signal non-const operation
    child.flush(childKey);

    if (auto const* childVal = RjDirectAccess::traversePath(childKey, child.doc); childVal == nullptr) {
        RjDirectAccess::removeMember(key, doc);
    }
    else {
        // If the child and this object are the same, we need to be careful with copying to avoid self-assignment issues
        if (&child == this) {
            // Copy childVal into keyVal
            rapidjson::Value childCopy;
            childCopy.CopyFrom(*childVal, doc.GetAllocator());
            rapidjson::Value* keyVal = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
            if (keyVal == nullptr) {
                throw std::runtime_error("Failed to create or access path: " + std::string(key));
            }
            keyVal->CopyFrom(childCopy, doc.GetAllocator());

            // Delete cache entry
            cache.deleteEntry(childKey);

            // Delete the child copy to free memory, since it's no longer needed
            childCopy.SetNull();
        }
        else {
            // Normal case, just copy the value from child to this document
            rapidjson::Value* keyVal = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
            if (keyVal == nullptr) {
                throw std::runtime_error("Failed to create or access path: " + std::string(key));
            }
            keyVal->CopyFrom(*childVal, doc.GetAllocator());
        }
    }

    // Sync cache entry with root value
    if (auto const entry = cache.find(key); entry.has_value()) {
        if (auto const val = child.getVariant(""); val.has_value()) {
            entry->setValueClean(val.value());
        }
    }

    // Since we inserted an entire document, we need sync its children
    synchronizeChildren(key);
}

void Json::setComplex(std::string_view const key, std::complex<double> const& value) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation
    flush(key);
    rapidjson::Value* val = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    if (val == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }
    RjDirectAccess::setComplex(val, value, doc.GetAllocator());
    synchronizeChildren(key);
}

void Json::setEmptyObject(std::string_view const key) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation
    flush(key);
    rapidjson::Value* val = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    if (val == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }
    val->SetObject();
}

void Json::setEmptyArray(std::string_view const key) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation
    flush(key);
    rapidjson::Value* val = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    if (val == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }
    RjDirectAccess::setEmptyArray(val);
}

void Json::insertArray(std::string_view const key, Json const& values, std::string_view const valuesKey){
    rapidjson::Document staged(rapidjson::kArrayType);
    {
        std::scoped_lock const sourceLock(values.mtx);
        values.flush(valuesKey);
        auto* const source = RjDirectAccess::ensurePath(valuesKey, values.doc, values.doc.GetAllocator());
        if (source == nullptr) {
            throw std::runtime_error("Failed to create or access path: " + std::string(valuesKey));
        }
        RjDirectAccess::appendArray(&staged, source, staged.GetAllocator());
    }

    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++;
    flush(key);
    auto* const existingValue = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    if (existingValue == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }
    RjDirectAccess::insertArray(existingValue, staged.GetArray(), doc.GetAllocator());
    cache.deleteEntry(key);
    synchronizeChildren(key);
}

void Json::appendArray(std::string_view const key, Json const& values, std::string_view const valuesKey){
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++;
    flush(key);
    auto* existingValue = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    if (existingValue == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }

    auto* toAppend = RjDirectAccess::ensurePath(valuesKey, values.doc, values.doc.GetAllocator());
    if (toAppend == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }
    RjDirectAccess::appendArray(existingValue, toAppend, doc.GetAllocator());
    synchronizeChildren(key);
}

//------------------------------------------
// Special sets for threadsafe maths operations

// TODO: add a lock-free setVariant and getVariant to reduce locking.

void Json::setAdditive(std::string_view const key, double const val) {
    std::scoped_lock const lockGuard(mtx);

    // Get current value
    auto const current = get<double>(key).value_or(CacheEntry::standardNumericValue); // Default to 0 if retrieval fails
    setVariant(key, current + val);
    assert(cache.find(key).has_value()); // Ensure the key was inserted
}

void Json::setAdditive(std::string_view const key, std::int64_t const val) {
    std::scoped_lock const lockGuard(mtx);
    static_assert(Math::isZero(CacheEntry::standardNumericValue),
        "This function relies on the standard numeric value being 0 for correct defaulting."
        " If this assertion fails, please review the implementation of setAdditive for int"
        " and ensure it properly defaults to 0 when retrieval fails."
    );
    auto const current = getVariant(key).value_or(CacheEntry::standardNumericValue);
    std::visit([&]<typename T>(T const& currentVal) {
        // Check if it's an integer
        if constexpr(std::is_integral_v<T>) {
            set<int64_t>(key, static_cast<int64_t>(currentVal) + val);
        }
        else if constexpr(std::is_floating_point_v<T>) {
            set<double>(key, currentVal + static_cast<double>(val));
        }
        else { // Fallback to double for any other type.
            auto const currentDbl = convertSimpleValue<double>(current).value_or(CacheEntry::standardNumericValue);
            set<double>(key, currentDbl + static_cast<double>(val));
        }
    }, current);
}

void Json::setMultiplicative(std::string_view const key, double const val) {
    std::scoped_lock const lockGuard(mtx);

    // Get current value
    auto const current = get<double>(key).value_or(CacheEntry::standardNumericValue); // Default to 0 if retrieval fails
    setVariant(key, current * val);
    assert(cache.find(key).has_value()); // Ensure the key was inserted
}

void Json::setMultiplicative(std::string_view const key, std::int64_t const val) {
    std::scoped_lock const lockGuard(mtx);
    static_assert(Math::isZero(CacheEntry::standardNumericValue),
        "This function relies on the standard numeric value being 0 for correct defaulting."
        " If this assertion fails, please review the implementation of setAdditive for int"
        " and ensure it properly defaults to 0 when retrieval fails."
    );
    auto const current = getVariant(key).value_or(CacheEntry::standardNumericValue);
    std::visit([&]<typename T>(T const& currentVal) {
        if constexpr(std::is_integral_v<T>) {
            set<int64_t>(key, static_cast<int64_t>(currentVal) * val);
        }
        else if constexpr(std::is_floating_point_v<T>) {
            set<double>(key, currentVal * static_cast<double>(val));
        }
        else { // Fallback to double for any other type.
            auto const currentDbl = convertSimpleValue<double>(current).value_or(CacheEntry::standardNumericValue);
            set<double>(key, currentDbl * static_cast<double>(val));
        }
    }, current);
}

void Json::setConcatenative(std::string_view const key, std::string_view const valStr) {
    std::scoped_lock const lockGuard(mtx);

    auto const current = get<std::string>(key).value_or(""); // Default to empty string if retrieval fails
    set<std::string>(key, current + valStr);

    // Update double pointer value to default NAN
    if (auto const entry = cache.find(key); entry.has_value()) {
        // Strings Default to 0
        *entry.value().stableDoublePointer = CacheEntry::standardNumericValue;
        *entry.value().lastDoubleValue = CacheEntry::standardNumericValue;
    }
}

//------------------------------------------
// Key Types, Sizes

JsonMetadata::KeyType Json::memberType(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // See if transformations are present
    if (key.contains(SpecialCharacter::transformationPipe)) {
        // Apply transformations to a temp document
        if (Json tmp; getSubDocWithTransformations(key, tmp)) {
            return tmp.memberType("");
        }
        return JsonMetadata::KeyType::null;
    }

    // Checking cache is risky, as inner values may have changed ...
    // Flush before accessing the document to ensure integrity
    flush(key);

    // If not cached, check rapidjson doc
    auto const* val = RjDirectAccess::traversePath(key, doc);
    if (val == nullptr) {
        return JsonMetadata::KeyType::null;
    }
    return RjDirectAccess::getKeyType(*val);
}

namespace {

auto constexpr numericTypeList = std::array{
    std::make_pair(&rapidjson::Value::IsInt64, "value:int:64"),
    std::make_pair(&rapidjson::Value::IsInt, "value:int:32"),
    std::make_pair(&rapidjson::Value::IsDouble, "value:float:64"),
    std::make_pair(&rapidjson::Value::IsFloat, "value:float:32"),
    std::make_pair(&rapidjson::Value::IsUint64, "value:uint:64"),
    std::make_pair(&rapidjson::Value::IsUint, "value:uint:32"),
};

std::string numberType(rapidjson::Value const* val) {
    for (auto const& [checkFunc, typeStr] : numericTypeList) {
        if (std::invoke(checkFunc, val)) {
            return typeStr;
        }
    }
    std::unreachable();
}

using Verifier = bool (rapidjson::Value::*)() const;
using Formatter = std::string (*)(rapidjson::Value const*);

auto constexpr generalTypeList = std::array<std::pair<Verifier, Formatter>, 6>{
    std::make_pair(&rapidjson::Value::IsArray, [](rapidjson::Value const* val) -> std::string {return "array:" + std::to_string(val->Size());}),
    std::make_pair(&rapidjson::Value::IsBool, [](rapidjson::Value const*) -> std::string {return "value:bool";}),
    std::make_pair(&rapidjson::Value::IsNull, [](rapidjson::Value const*) -> std::string {return "null";}),
    std::make_pair(&rapidjson::Value::IsNumber, [](rapidjson::Value const* val) -> std::string {return numberType(val);}),
    std::make_pair(&rapidjson::Value::IsObject, [](rapidjson::Value const* val) -> std::string {return "object:" + std::to_string(val->MemberCount());}),
    std::make_pair(&rapidjson::Value::IsString, [](rapidjson::Value const* val) -> std::string {return "value:string:" + std::to_string(val->GetStringLength());}),
};

} // namespace

std::string Json::memberTypeString(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // See if transformations are present
    if (key.contains(SpecialCharacter::transformationPipe)) {
        // Apply transformations to a temp document
        if (Json tmp; getSubDocWithTransformations(key, tmp)) {
            return tmp.memberTypeString("");
        }
        return "null";
    }

    // Checking cache is risky, as inner values may have changed ...
    // Once partial flushing is available, we should use that to minimize the performance impact!
    // Flush before accessing the document to ensure integrity
    flush(key);
    auto const* val = RjDirectAccess::traversePath(key, doc);
    if (val == nullptr) {
        return "null";
    }
    for (auto const& [checkFunc, typeFunc] : generalTypeList) {
        if (std::invoke(checkFunc, val)) {
            return std::invoke(typeFunc, val);
        }
    }
    std::unreachable(); // If it's any other type, something went wrong...
}

size_t Json::memberSize(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // See if transformations are present
    if (key.contains(SpecialCharacter::transformationPipe)) {
        // Apply transformations to a temp document
        if (Json tempDoc; getSubDocWithTransformations(key, tempDoc)) {
            return tempDoc.memberSize("");
        }
        return 0;
    }

    auto const kt = memberType(key);
    if (kt == JsonMetadata::KeyType::null) {
        return 0;
    }
    if (kt == JsonMetadata::KeyType::value || kt == JsonMetadata::KeyType::object) {
        return 1; // Should we return 0 instead?
    }
    // Is array, get size
    flush(key); // Ensure cache is flushed before accessing doc
    auto const* val = RjDirectAccess::traversePath(key, doc);
    return val->Size();
}

void Json::removeMember(std::string_view const key) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation

    // Ensure cache is flushed before removing key
    flush(key);

    // Remove member from cache, synchronize children
    cache.deleteEntry(key);
    RjDirectAccess::removeMember(key, doc);
    synchronizeChildren(key);
}

void Json::moveMember(std::string_view const fromKey, std::string_view const toKey) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation

    // Ensure cache is flushed before moving key
    flush("");

    // Edge case: toKey starts with fromKey, we need a temporary key to avoid deleting after moving
    if (std::string(toKey).starts_with(fromKey)) {
        // Edge case 2: if fromKey is empty
        if (std::string(fromKey).empty()) {
            setSubDoc(toKey, *this);

            // Normalize toKey by removing trailing dot if present
            auto toKeyStr = std::string(toKey);
            if (toKeyStr.ends_with(SpecialCharacter::dot)) {
                toKeyStr.pop_back();
            }

            // Remove all other members except toKey
            for (auto const keys = listAvailableMembers(); auto const& key : keys) {
                if (key != toKeyStr) {
                    removeMember(key);
                }
            }
        }
        // Edge case 3: if fromKey starts with an array, the temporary key must be inside the array to avoid collisions
        else if (fromKey.starts_with(SpecialCharacter::arrayOpen)) {
            auto const arraySize = memberSize("");
            std::string tempKey = std::string("[") + std::to_string(arraySize) + "]"; // Unlikely to collide with existing keys

            // Edge case 4: If the new temp key collides with toKey, we need to find a new temp key
            if (toKey.starts_with(tempKey)) {
                tempKey = std::string("[") + std::to_string(arraySize + 1) + "]"; // Unlikely to collide with existing keys
            }

            setSubDoc(tempKey, *this, fromKey);
            setSubDoc(toKey, *this, tempKey);
            removeMember(tempKey);
        }
        else {
            // TODO: this is really ugly. Maybe we should rather create a temporary subdoc
            //       while doing so, we should also add more member move tests
            std::string const tempKey = std::string("__temp_move_") + fromKey; // Unlikely to collide with existing keys
            setSubDoc(tempKey, *this, fromKey);
            setSubDoc(toKey, *this, tempKey);
            removeMember(tempKey);
        }
    }
    else {
        // Direct move without temporary key
        setSubDoc(toKey, *this, fromKey);
        removeMember(fromKey);
    }
}

void Json::copyMember(std::string_view const fromKey, std::string_view const toKey) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation

    // Ensure cache is flushed before copying key
    flush("");

    setSubDoc(toKey, *this, fromKey);
}

void Json::ensureArray(std::string_view const key){
    // TODO: use key for flush and synchronizeChildren?
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation

    // Ensure cache is flushed before copying key
    flush("");

    auto* val = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    RjDirectAccess::ensureArray(val, doc.GetAllocator());
    synchronizeChildren("");
}

std::vector<std::string> Json::listAvailableMembers(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // Flush cache before accessing document
    flush(key);

    // Traverse to the specified key
    if (rapidjson::Value const* val = RjDirectAccess::traversePath(key, doc); val != nullptr) {
        return RjDirectAccess::listAvailableMembers(*val);
    }
    return {};
}

//------------------------------------------
// Serialize/Deserialize

std::string Json::serialize(std::string_view const key, RjDirectAccess::SerializationType const type) const {
    std::scoped_lock const lockGuard(mtx);
    flush(key); // Ensure all changes are reflected in the document
    if (key.empty()) {
        // Serialize entire doc
        return RjDirectAccess::serialize(doc, type);
    }
    Json const sub = getSubDoc(key);
    return sub.serialize();
}

void Json::deserialize(std::string_view const serialOrLink) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++; // Signal non-const operation

    // Reset document and cache
    flush("");
    for (auto const& entry : std::views::values(cache)) {
        entry->markAsDeleted();
    }

    //------------------------------------------
    // Load the JSON file
    RjDirectAccess::deserialize(doc, serialOrLink);

    //------------------------------------------
    // Sync all cache entries
    synchronizeChildren("");
}

//------------------------------------------
// JSON - Rapidjson

std::expected<SimpleValue, SimpleValueRetrievalError> Json::getSimpleValueFromDocument(std::string_view const key) const {
    if (rapidjson::Value const* val = RjDirectAccess::traversePath(key, doc); val != nullptr) {
        // Check for simple value
        if (auto v = RjDirectAccess::getSimpleValue(val); v.has_value()) {
            // Since we already have a value, load it into the cache/update existing entry
            if (auto const entry = cache.find(key); !entry.has_value()) {
                cache.insert(key, [v](CacheEntry& newEntry) {
                    newEntry.setValueClean(v.value());
                });
            }
            else {
                entry.value().setValueClean(v.value());
            }
            return v.value();
        }

        // If we reach here, the value is not a simple value, return appropriate error
        if (val->IsNull()) {
            return std::unexpected{SimpleValueRetrievalError::isNull};
        }
        if (val->IsArray()) {
            return std::unexpected{SimpleValueRetrievalError::isArray};
        }
        if (val->IsObject()) {
            return std::unexpected{SimpleValueRetrievalError::isObject};
        }
        return std::unexpected{SimpleValueRetrievalError::conversionFailure};
    }

    // Value could not be found, return empty optional
    return std::unexpected{SimpleValueRetrievalError::isNull};
}

} // namespace Nebulite::Data
