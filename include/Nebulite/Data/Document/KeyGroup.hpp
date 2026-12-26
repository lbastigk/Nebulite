#ifndef NEBULITE_DATA_DOCUMENT_KEYGROUP_HPP
#define NEBULITE_DATA_DOCUMENT_KEYGROUP_HPP

//------------------------------------------
// Includes

// Standard library
#include <optional>

// Nebulite
#include "Nebulite/Data/Document/ScopedKeyView.hpp"
#include "Nebulite/Data/OptionalFixedString.hpp"

//------------------------------------------
namespace Nebulite::Data {
/**
 * @class KeyGroup
 * @brief A template class to group related keys under a common scope.
 * @details This class allows for defining a group of related keys that share a common scope.
 *          The scope is defined by a fixed prefix or a ScopePattern marker.
 *          With noScope, the keys are relative to the scope in which they are used.
 *          This is useful for organizing keys related to specific domains or modules within the Nebulite framework.
 * @tparam Prefix A string that defines the scope prefix for the keys in this group.
 *                Pass Data::ScopePattern::noScope to indicate that the keys in this group are not scoped and can be used in any scope.
 *                Note that there is a difference between a root scope (Prefix = "") and no scope (Prefix = Data::ScopePattern::noScope):
 *                - a root scope means the jsonScope we access with the key must also be at the root, otherwise access will fail
 *                - no scope means the jsonScope may be at any scope, and the key will be accessed at the root of that scope,
 *                  meaning it can be used in any scope without failing. Of course, if the jsonScope is not at the expected scope, the retrieval may return an error.
 *                - Data::ScopePattern::domainRootScope requires the enclosing domain to supply its scope;
 *                  keys using that scope must be constructed at runtime.
 */
template <OptionalFixedString Prefix>
class KeyGroup {
    // Store the prefix as member
    static auto constexpr prefix = Prefix;

public:
    static auto consteval makeScoped(char const* keyStr) {
        static_assert(!Prefix.requiresExternalValue(), "Cannot create scoped keys when the scope must be supplied externally");
        return ScopedKeyView::createFromOptionalFixedString<Prefix>(keyStr);
    }

    static auto constexpr root() requires (!Prefix.requiresExternalValue()) {
        return ScopedKeyView::createFromOptionalFixedString<Prefix>("");
    }

    static auto constexpr getPrefix() {
        return prefix;
    }

    static auto constexpr getScope() {
        if constexpr (Prefix.hasValue()) {
            return Prefix.view();
        } else {
            return std::nullopt;
        }
    }

    static auto constexpr hasScope() {
        return Prefix.hasValue();
    }

    static auto constexpr requiresExternalScope() {
        return Prefix.requiresExternalValue();
    }
};
} // namespace Nebulite::Data
#endif // NEBULITE_DATA_DOCUMENT_KEYGROUP_HPP
