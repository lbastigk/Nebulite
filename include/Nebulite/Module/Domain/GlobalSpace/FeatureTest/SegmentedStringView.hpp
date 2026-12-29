#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_SEGMENTEDSTRINGVIEW_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_SEGMENTEDSTRINGVIEW_HPP

//------------------------------------------
// Includes

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Module/Base/DomainModule.hpp"

//------------------------------------------
// Forward declarations

namespace Nebulite::Core {
class GlobalSpace;
} // namespace Nebulite::Core

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {
class SegmentedStringView final : public Base::DomainModule<Core::GlobalSpace> {
public:
    [[nodiscard]] Constants::Event segmentedStringViewCompare() const;
    static auto constexpr segmentedStringViewCompareName = "feature-test segmented-string-view compare";
    static auto constexpr segmentedStringViewCompareDesc = "Segmented string view comparison tests.\n"
        "Prints the message 'SegmentedStringView test passed.' or 'SegmentedStringView test failed: <reason>'"
        "Usage: feature-test segmented-string-view compare\n";

    [[nodiscard]] Constants::Event segmentedStringViewContains() const;
    static auto constexpr segmentedStringViewContainsName = "feature-test segmented-string-view contains";
    static auto constexpr segmentedStringViewContainsDesc = "Tests the contains method of the SegmentedStringView class.\n"
        "Prints the message 'SegmentedStringView test passed.' or 'SegmentedStringView test failed: <reason>'"
        "Usage: feature-test segmented-string-view contains\n";

    explicit SegmentedStringView(ConstructorParams const& params) : DomainModule(params) {
        bindCategory("feature-test segmented-string-view", "Functions for testing segmented string view functionality.\n");
        bindFunction(&SegmentedStringView::segmentedStringViewCompare, segmentedStringViewCompareName, segmentedStringViewCompareDesc);
        bindFunction(&SegmentedStringView::segmentedStringViewContains, segmentedStringViewContainsName, segmentedStringViewContainsDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_SEGMENTEDSTRINGVIEW_HPP
