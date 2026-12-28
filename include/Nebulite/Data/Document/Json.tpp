// IWYU pragma: private, include "Nebulite/Data/Document/Json.hpp"
#ifndef NEBULITE_DATA_DOCUMENT_JSON_TPP
#define NEBULITE_DATA_DOCUMENT_JSON_TPP

//------------------------------------------
// Includes

// Standard library
#include <concepts>
#include <expected>
#include <mutex>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

// External
#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

// Nebulite
#include "Nebulite/Data/Document/JsonCache.hpp"
#include "Nebulite/Data/Document/JsonTransformer.hpp"
#include "Nebulite/Data/Document/RjDirectAccess.hpp"
#include "Nebulite/Data/Document/SimpleValueError.hpp"
#include "Nebulite/Module/Base/TransformationModule.hpp"
#include "Nebulite/Utility/TypeCheck.hpp"

//------------------------------------------
// Conditional includes

#ifndef NEBULITE_DATA_DOCUMENT_JSON_HPP
    #include "Nebulite/Data/Document/Json.hpp"
#endif // NEBULITE_DATA_DOCUMENT_JSON_HPP

//------------------------------------------
namespace Nebulite::Data {

template<typename T>
void Json::set(std::string_view const key, T const& val){
    // Check if T is an optional/expected type, and if so, throw an assertion error
    static_assert(!Utility::TypeCheck::isOptional<T>,
        "Setting optional types directly is not allowed. "
        "Please use the value inside the optional instead."
    );
    static_assert(!Utility::TypeCheck::isExpected<T>,
        "Setting expected types directly is not allowed. "
        "Please use the value inside the expected instead."
    );

    // string_view is not a simple value, so we need to convert it to string before setting it
    if constexpr (std::is_same_v<T, std::string_view>) {
        setVariant(key, RjDirectAccess::SimpleValue(std::string(val)));
    }
    // otherwise, we can directly set the value as a simple value
    else {
        setVariant(key, RjDirectAccess::SimpleValue(val));
    }
}

template <std::ranges::viewable_range R, typename... Members>
requires std::ranges::input_range<R const> && (RjDirectAccess::ArrayMemberMapping<std::ranges::range_reference_t<R const>, Members> && ...)
void Json::insertArray(std::string_view const key, R const& values, Members const&... members) {
    // Stage documents before modifying the destination, which may also be a source.
    if constexpr (sizeof...(Members) == 0 && std::same_as<std::remove_cvref_t<std::ranges::range_reference_t<R const>>, Json>) {
        rapidjson::Document staged(rapidjson::kArrayType);
        for (auto const& source : values) {
            std::scoped_lock const sourceLock(source.mtx); // NOLINT
            source.flush("");
            rapidjson::Value copy;
            copy.CopyFrom(source.doc, staged.GetAllocator());
            staged.PushBack(copy, staged.GetAllocator());
        }
        std::scoped_lock const lockGuard(mtx);
        helperNonConstVar++;
        flush(key);
        auto* const value = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
        if (value == nullptr) {
            throw std::runtime_error("Failed to create or access path: " + std::string(key));
        }
        RjDirectAccess::insertArray(value, staged.GetArray(), doc.GetAllocator());
        cache.deleteEntry(key);
        synchronizeChildren(key);
    } else {
        std::scoped_lock const lockGuard(mtx);
        helperNonConstVar++;
        flush(key);
        auto* const value = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
        if (value == nullptr) {
            throw std::runtime_error("Failed to create or access path: " + std::string(key));
        }
        RjDirectAccess::insertArray(value, values, doc.GetAllocator(), members...);
        cache.deleteEntry(key);
        synchronizeChildren(key);
    }
}

template <std::ranges::viewable_range R>
void Json::appendArray(std::string_view const key, R const& values) {
    std::scoped_lock const lockGuard(mtx);
    helperNonConstVar++;
    flush(key);
    auto* const value = RjDirectAccess::ensurePath(key, doc, doc.GetAllocator());
    if (value == nullptr) {
        throw std::runtime_error("Failed to create or access path: " + std::string(key));
    }
    RjDirectAccess::appendArray(value, values, doc.GetAllocator());
    cache.deleteEntry(key);
    synchronizeChildren(key);
}

template<typename T>
std::expected<T, SimpleValueRetrievalError> Json::get(std::string_view const key) const {
    std::scoped_lock const lockGuard(mtx);

    // Check if a transformation is present
    if (key.contains(SpecialCharacter::transformationPipe)) {
        auto const optionalVal = getWithTransformations<T>(key);
        if (optionalVal.has_value()){
            return optionalVal.value();
        }
        return std::unexpected(optionalVal.error());
    }

    // Get variant and convert to requested type
    auto const var = getVariant(key);
    if(var.has_value()){
        if (auto const converted = RjDirectAccess::convertSimpleValue<T>(var.value()); converted.has_value()) {
            return converted.value();
        }
        return std::unexpected(SimpleValueRetrievalError::conversionFailure);
    }
    return std::unexpected{var.error()};
}

template<typename T>
std::optional<std::vector<T>> Json::getArrayOf(std::string_view const key) const {
    // T must be a simpleValue
    static_assert(RjDirectAccess::isSimpleValue<T>(), "T must be a simple value");

    std::scoped_lock const lockGuard(mtx);
    flush(key);

    auto* val = RjDirectAccess::traversePath(key, doc);
    if (!val || !val->IsArray()) {
        return {};
    }

    std::vector<T> result;
    result.reserve(val->Size());
    for (auto const& member : val->GetArray()) {
        auto const simpleValue = RjDirectAccess::getSimpleValue(&member);
        if (!simpleValue.has_value()) {
            return std::nullopt;
        }
        auto value = RjDirectAccess::convertSimpleValue<T>(simpleValue.value());
        if (!value.has_value()) {
            return std::nullopt;
        }
        result.emplace_back(value.value());
    }
    return result;
}

template<typename T>
std::vector<std::optional<T>> Json::getArrayOfOptional(std::string_view const key) const {
    // T must be a simpleValue
    static_assert(RjDirectAccess::isSimpleValue<T>(), "T must be a simple value");

    std::scoped_lock const lockGuard(mtx);
    flush(key);

    auto* val = RjDirectAccess::traversePath(key, doc);
    if (!val || !val->IsArray()) {
        return {};
    }

    std::vector<std::optional<T>> result;
    result.reserve(val->Size());
    for (auto const& member : val->GetArray()) {
        auto const simpleValue = RjDirectAccess::getSimpleValue(&member);
        if (!simpleValue.has_value()) {
            result.emplace_back(std::nullopt);
            continue;
        }
        result.emplace_back(RjDirectAccess::convertSimpleValue<T>(simpleValue.value()));
    }
    return result;
}

template<typename T>
std::vector<T> Json::getArrayOf(std::string_view const key, T const& defaultValue) const {
    // T must be a simpleValue
    static_assert(RjDirectAccess::isSimpleValue<T>(), "T must be a simple value");

    std::scoped_lock const lockGuard(mtx);
    flush(key);

    auto* val = RjDirectAccess::traversePath(key, doc);
    if (!val || !val->IsArray()) {
        return {};
    }

    std::vector<T> result;
    result.reserve(val->Size());
    for (auto const& member : val->GetArray()) {
        if (auto const simpleValue = RjDirectAccess::getSimpleValue(&member); !simpleValue.has_value()) {
            result.emplace_back(defaultValue);
        }
        else {
            result.emplace_back(RjDirectAccess::convertSimpleValue<T>(simpleValue.value()).value_or(defaultValue));
        }

    }
    return result;
}

template<typename T>
std::expected<T, SimpleValueRetrievalError> Json::getWithTransformations(std::string_view const key) const {
    // Guaranteed to have at least one element (the base key), even if no transformations are present
    auto const args = splitKeyWithTransformations(key);

    // In order to minimize the re-initialization overhead of an entire JSON document,
    // we use a thread-local temporary JSON document for applying transformations.
    // Then, on each call, we clear the entire document and re-initialize it with the base keys sub-document,
    // which we use as the starting point for transformations.
    // This approach ensures a temporary document with the same value as this JSON object,
    // but without the overhead of creating and destroying a new JSON object on each call.
    thread_local Json tempDoc;

    // Simply overwriting with setSubDoc isn't enough, as this may leave behind stale entries for stable double pointers, which we don't need here.
    // So we manually clear the entire cache.
    // Clearing the cache is okay, as tempDoc never leaves this function, and no stable double pointers are ever returned from this function.
    tempDoc.cache.clear();
    tempDoc.doc.SetObject();
    tempDoc.setSubDoc("", *this, args[0]); // Make a copy of the required member to transform

    // Apply each transformation in sequence
    if (auto const argsSpan = Utility::Args::SegmentedStringView(args).subspan(1); !JsonTransformer::instance().parse(argsSpan, tempDoc)) {
        return std::unexpected(SimpleValueRetrievalError::transformationFailure); // if any transformation fails, return default value
    }
    return tempDoc.get<T>(Module::Base::TransformationModule::rootKeyStr);
}

} // namespace Nebulite::Data
#endif // NEBULITE_DATA_DOCUMENT_JSON_TPP
