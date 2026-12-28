#ifndef NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_BENCHMARK_HPP
#define NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_BENCHMARK_HPP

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
class Benchmark final : public Base::DomainModule<Core::GlobalSpace> {
public:
    [[nodiscard]] Constants::Event largeFft(Utility::Args::SegmentedStringView const& args) const;
    static auto constexpr largeFftName = "feature-test benchmark large-fft";
    static auto constexpr largeFftDesc = "Tests the FFT implementation with a large dataset.\n"
        "Usage: feature-test benchmark large-fft <size>\n";

    [[nodiscard]] Constants::Event segmentedStringViewBenchmark(Utility::Args::SegmentedStringView const& args) const;
    static auto constexpr segmentedStringViewBenchmarkName = "feature-test benchmark segmented-string-view";
    static auto constexpr segmentedStringViewBenchmarkDesc = "Tests benchmark for segmented string-view, using compare and contains methods.\n"
        "Prints the amount of milliseconds the test took.\n"
        "Usage: feature-test benchmark segmented-string-view <size>\n";

    explicit Benchmark(ConstructorParams const& params) : DomainModule(params) {
        bindCategory("feature-test benchmark", "Feature-test benchmarks.\n");
        bindFunction(&Benchmark::largeFft, largeFftName, largeFftDesc);
        bindFunction(&Benchmark::segmentedStringViewBenchmark, segmentedStringViewBenchmarkName, segmentedStringViewBenchmarkDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_BENCHMARK_HPP
