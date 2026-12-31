#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_JSON_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_JSON_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class GlobalSpace;
} // namespace Nebulite::Core

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {
class Json final : public Base::DomainModule<Core::GlobalSpace> {
public:
    /**
     * @brief Tests JSON path signatures, prefix compatibility, and malformed-index rejection.
     * @return Success if all path signature checks pass.
     */
    [[nodiscard]] static Constants::Event pathHashing();
    static auto constexpr pathHashingName = "feature-test json path-hashing";
    static auto constexpr pathHashingDesc = "Tests fixed-width JSON path signatures.\n"
        "Usage: feature-test json path-hashing\n";

    /**
     * @brief Tests flushing of dirty values and stable pointers across cache growth and subtree replacement.
     * @return Success if all cache flushing checks pass.
     */
    [[nodiscard]] static Constants::Event cacheFlushing();
    static auto constexpr cacheFlushingName = "feature-test json cache-flushing";
    static auto constexpr cacheFlushingDesc = "Tests JSON cache flushing and stable pointer synchronization.\n"
        "Usage: feature-test json cache-flushing\n";

    /**
     * @brief Tests JSON string ownership, conversion, and embedded NUL preservation.
     * @return Success if all string regression checks pass, or error with a captured diagnostic.
     */
    [[nodiscard]] Constants::Event stringConversion() const;
    static auto constexpr stringConversionName = "feature-test json string-conversion";
    static auto constexpr stringConversionDesc = "Tests JSON string ownership and embedded NUL preservation.\n"
        "Usage: feature-test json string-conversion\n";

    [[nodiscard]] static Constants::Event jsonStructArray();
    static auto constexpr jsonStructArrayName = "feature-test json json-struct-array";
    static auto constexpr jsonStructArrayDesc = "Tests mapped struct array insertion and cache synchronization.\n"
        "Usage: feature-test json json-struct-array\n";

    [[nodiscard]] Constants::Event keyCombination(Utility::Args::SegmentedStringView const& args) const;
    static auto constexpr keyCombinationName = "feature-test json key-combination";
    static auto constexpr keyCombinationDesc = "Tests key-combinations for the ScopedKey class.\n"
        "Usage: feature-test json key-combination <key1> <key2>\n"
        "Using <empty> as argument will treated as an empty key.\n";

    [[nodiscard]] Constants::Event findParentKey(Utility::Args::SegmentedStringView const& args) const;
    static auto constexpr findParentKeyName = "feature-test json find-parent-key";
    static auto constexpr findParentKeyDesc = "Finds the parent key of a given key using the Json::findParentKey method.\n"
        "Usage: feature-test json find-parent-key <key>\n"
        "Using no argument will treated as an empty key.\n";

    explicit Json(ConstructorParams const& params) : DomainModule(params) {
        bindCategory("feature-test json", "Functions for testing JSON and scoped keys.\n");
        bindFunction(&Json::pathHashing, pathHashingName, pathHashingDesc);
        bindFunction(&Json::cacheFlushing, cacheFlushingName, cacheFlushingDesc);
        bindFunction(&Json::jsonStructArray, jsonStructArrayName, jsonStructArrayDesc);
        bindFunction(&Json::stringConversion, stringConversionName, stringConversionDesc);
        bindFunction(&Json::keyCombination, keyCombinationName, keyCombinationDesc);
        bindFunction(&Json::findParentKey, findParentKeyName, findParentKeyDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_JSON_HPP
