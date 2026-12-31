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
     * @brief Compares mock cache candidate scans with and without path signature filtering.
     * @details Measures parent signature construction, filter placement, and mock insertion costs.
     *          Checks selected entry identities, but does not perform RapidJSON writes.
     * @return Success if all scan variants select identical entries.
     */
    [[nodiscard]] Constants::Event pathHasherBenchmark() const;
    static auto constexpr pathHasherBenchmarkName = "feature-test benchmark path-hasher";
    static auto constexpr pathHasherBenchmarkDesc = "Benchmarks mock JSON candidate scans and cached path signature overhead.\n"
        "Usage: feature-test benchmark path-hasher\n";

    /**
     * @brief Benchmarks root and partial JSON flushing with clean and dirty flat caches.
     * @return Success after measuring all cache sizes.
     */
    [[nodiscard]] Constants::Event jsonFlushBenchmark() const;
    static auto constexpr jsonFlushBenchmarkName = "feature-test benchmark json-flush";
    static auto constexpr jsonFlushBenchmarkDesc = "Benchmarks JSON flushing with 16, 128, and 1024 unrelated cached values.\n"
        "Usage: feature-test benchmark json-flush\n";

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
        bindFunction(&Benchmark::pathHasherBenchmark, pathHasherBenchmarkName, pathHasherBenchmarkDesc);
        bindFunction(&Benchmark::jsonFlushBenchmark, jsonFlushBenchmarkName, jsonFlushBenchmarkDesc);
        bindFunction(&Benchmark::largeFft, largeFftName, largeFftDesc);
        bindFunction(&Benchmark::segmentedStringViewBenchmark, segmentedStringViewBenchmarkName, segmentedStringViewBenchmarkDesc);
    }
};
} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
#endif // NEBULITE_MODULE_DOMAIN_GLOBALSPACE_FEATURETEST_BENCHMARK_HPP
