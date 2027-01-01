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
    /**
     * @brief Measures real cache flushing, writes, transformations, growth, and JSON lifetimes.
     * @details Covers tiny and large caches, deep paths, repeated or rotating parents,
     *          construction, scalar copy/move, batches of empty documents, and object sizes.
     *          Includes admission thresholds, phase shifts, scope pressure, overlaps, and synchronization.
     * @return Success if the workloads preserve all writes.
     */
    [[nodiscard]] Constants::Event jsonCacheScalingBenchmark() const;
    static auto constexpr jsonCacheScalingBenchmarkName = "feature-test benchmark json-cache-scaling";
    static auto constexpr jsonCacheScalingBenchmarkDesc = "Measures JSON caches with selective and root writes, setters, scalar transformations, rotating scopes, deep paths, cache growth, and JSON lifetimes.\n"
                                                          "Usage: feature-test benchmark json-cache-scaling\n";

    [[nodiscard]] Constants::Event largeFft(Utility::Args::SegmentedStringView const& args) const;
    static auto constexpr largeFftName = "feature-test benchmark large-fft";
    static auto constexpr largeFftDesc = "Tests the FFT implementation with a large dataset.\n"
        "Usage: feature-test benchmark large-fft <size>\n";

    [[nodiscard]] Constants::Event segmentedStringViewBenchmark(Utility::Args::SegmentedStringView const& args) const;
    static auto constexpr segmentedStringViewBenchmarkName = "feature-test benchmark segmented-string-view";
    static auto constexpr segmentedStringViewBenchmarkDesc = "Benchmarks segmented string-view comparison and substring methods.\n"
        "Prints the amount of milliseconds the test took.\n"
        "Usage: feature-test benchmark segmented-string-view <size>\n";

    explicit Benchmark(ConstructorParams const& params) : DomainModule(params) {
        bindCategory("feature-test benchmark", "Feature-test benchmarks.\n");
        bindFunction(&Benchmark::jsonCacheScalingBenchmark, jsonCacheScalingBenchmarkName, jsonCacheScalingBenchmarkDesc);
        bindFunction(&Benchmark::largeFft, largeFftName, largeFftDesc);
        bindFunction(&Benchmark::segmentedStringViewBenchmark, segmentedStringViewBenchmarkName, segmentedStringViewBenchmarkDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_BENCHMARK_HPP
