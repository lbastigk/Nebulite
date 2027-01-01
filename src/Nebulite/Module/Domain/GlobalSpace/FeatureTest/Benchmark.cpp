//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonCache.hpp"
#include "Nebulite/Math/FFT.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/Benchmark.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"
#include "Nebulite/Utility/StringHandler.hpp"
#include "Nebulite/Utility/Testing.hpp"
#include "Nebulite/Utility/Time.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

namespace {
void benchmarkScopeRotation(Data::Json const& json, auto const& probes, auto const& pointers, auto const& offsets, auto const& measure, std::string_view const shape, std::size_t const size) {
    measure(shape, size, "rotating-pointer", 5000, [&](std::size_t const i) {
        auto const group = i % probes.size();
        *pointers[offsets[group]] += 1;
        (void)json.memberType(probes[group]);
    });
    if (probes.size() == 128) {
        for (std::size_t pass = 0; pass < 3; ++pass) {
            for (std::size_t group = 64; group < 128; ++group) {
                (void)json.memberType(probes[group]);
            }
        }
        measure(shape, size, "phase-shift-pointer", 5000, [&](std::size_t const i) {
            auto const group = i % 64;
            *pointers[offsets[group]] += 1;
            (void)json.memberType(probes[group]);
        });
    }
}

void benchmarkCacheScaling(std::string_view const shape, std::size_t const size, auto const& measure, std::size_t const requestedGroups = 64) {
    Data::Json json;
    std::string const prefix = shape.starts_with("short") ? "dataset" : "dataset.shared.configuration.rendering.pipeline.effects.parameters.settings.options";
    auto const groupCount = std::min(size, requestedGroups);
    std::vector<std::string> probes(groupCount);
    std::vector<std::size_t> offsets;
    auto const membersPerGroup = size / groupCount;
    std::vector<std::string> keys;
    std::vector<double*> pointers;
    keys.reserve(size);
    pointers.reserve(size);
    for (std::size_t group = 0; group < groupCount; ++group) {
        offsets.push_back(keys.size());
        probes[group] = prefix + ".groups[" + std::to_string(group) + "].value0";
        auto const groupSize = membersPerGroup + static_cast<std::size_t>(group < size % groupCount);
        for (std::size_t member = 0; member < groupSize; ++member) {
            keys.push_back(prefix + ".groups[" + std::to_string(group) + "].value" + std::to_string(member));
            json.set(keys.back(), 0.0);
            pointers.push_back(json.getStableDoublePointer(keys.back()));
        }
    }
    (void)json.memberType("");
    auto constexpr iterations = std::size_t{5000};
    measure(shape, size, "clean-partial", iterations, [&](std::size_t) { (void)json.memberType(probes[0]); });
    measure(shape, size, "cached-leaf", iterations, [&](std::size_t) {
        Utility::Testing::benchmarkDoNotOptimize(json.get<double>(keys[0]).value());
    });
    measure(shape, size, "pointer-partial", iterations, [&](std::size_t) {
        *pointers[0] += 1;
        (void)json.memberType(probes[0]);
    });
    if (json.getSubDoc(probes[0]).get<double>("") != static_cast<double>(iterations)) {
        throw std::logic_error("Selective cache benchmark lost pointer writes");
    }
    measure(shape, size, "setter-partial", iterations, [&](std::size_t) {
        json.set(keys[0], *pointers[0] + 1);
        (void)json.memberType(probes[0]);
    });
    if (json.getSubDoc(probes[0]).get<double>("") != static_cast<double>(2 * iterations)) {
        throw std::logic_error("Selective cache benchmark lost setter writes");
    }
    std::string const transformationKey = probes[0] + "|add 1";
    measure(shape, size, "scalar-transformation", iterations / 10, [&](std::size_t) {
        Utility::Testing::benchmarkDoNotOptimize(json.getSubDoc(transformationKey).get<double>("").value());
    });
    if (json.getSubDoc(transformationKey).get<double>("") != *pointers[0] + 1) {
        throw std::logic_error("Cache benchmark returned an incorrect scalar transformation");
    }
    for (std::size_t i = offsets[1]; i < size; ++i) {
        json.set(keys[i], 1.0);
    }
    measure(shape, size, "dirty-unrelated", iterations, [&](std::size_t) { (void)json.memberType(probes[0]); });
    measure(shape, size, "mixed-partial", iterations, [&](std::size_t) {
        *pointers[0] += 1;
        (void)json.memberType(probes[0]);
    });
    (void)json.memberType("");
    benchmarkScopeRotation(json, probes, pointers, offsets, measure, shape, size);
    measure(shape, size, "root-clean", iterations, [&](std::size_t) { (void)json.memberType(""); });
    measure(shape, size, "root-pointer", iterations, [&](std::size_t) {
        *pointers[0] += 1;
        (void)json.memberType("");
    });
    measure(shape, size, "root-all-pointer", 16, [&](std::size_t) {
        for (auto* const pointer : pointers) {
            *pointer += 1;
        }
        (void)json.memberType("");
    });
    auto const snapshot = json.getSubDoc("");
    for (std::size_t i = 0; i < size; ++i) {
        if (snapshot.get<double>(keys[i]) != *pointers[i]) {
            throw std::logic_error("Cache benchmark lost rotating, unrelated, or root pointer writes");
        }
    }
    Data::Json replacement;
    replacement.set("value0", 7.0);
    auto const parent = Data::Json::findParentKey(probes[0]);
    measure(shape, size, "synchronize-parent", 200, [&](std::size_t) { json.setSubDoc(parent, replacement); });
    if (*pointers[0] != 7.0 || json.getSubDoc(probes[0]).get<double>("") != 7.0) {
        throw std::logic_error("Cache synchronization benchmark lost replacement values");
    }
}

void benchmarkOverlappingScopes(auto const& measure) {
    Data::Json json;
    std::vector<std::string> probes;
    std::string prefix;
    for (std::size_t depth = 0; depth < 64; ++depth) {
        prefix += "scope" + std::to_string(depth) + ".";
        probes.push_back(prefix + "value0");
    }
    std::vector<double*> pointers;
    for (std::size_t i = 0; i < 8192; ++i) {
        auto const key = prefix + "value" + std::to_string(i);
        json.set(key, 0.0);
        pointers.push_back(json.getStableDoublePointer(key));
    }
    measure("overlapping", 8192, "rotating-pointer", 1024, [&](std::size_t const i) {
        *pointers[0] += 1;
        (void)json.memberType(probes[i % probes.size()]);
    });
    if (json.getSubDoc(probes.back()).get<double>("") != 1024.0) {
        throw std::logic_error("Overlapping scopes lost pointer writes");
    }
}
} // namespace

Constants::Event Benchmark::jsonCacheScalingBenchmark() const {
    domain.capture.log.println("JSON object sizes: Json=", sizeof(Data::Json), ", JsonCache=", sizeof(Data::JsonCache));
    domain.capture.log.println("json-cache,shape,entries,case,iterations,seconds");
    auto const measure = [&](std::string_view const shape, std::size_t const size, std::string_view const name, std::size_t const iterations, auto const& operation) {
        auto const start = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < iterations; ++i) {
            operation(i);
        }
        auto const seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        domain.capture.log.println("json-cache,", shape, ",", size, ",", name, ",", iterations, ",", seconds);
    };
    for (std::size_t const size : {16UZ, 128UZ, 255UZ, 256UZ, 257UZ, 1024UZ, 16384UZ}) {
        for (std::string_view const shape : {"short", "deep"}) {
            benchmarkCacheScaling(shape, size, measure);
        }
    }
    benchmarkCacheScaling("short-65", 16384, measure, 65);
    benchmarkCacheScaling("short-128", 16384, measure, 128);
    benchmarkOverlappingScopes(measure);
    Data::Json growing;
    measure("unique-parents", 1024, "growth", 1024, [&](std::size_t const i) {
        std::string const key = "records[" + std::to_string(i) + "].value";
        growing.set(key, static_cast<double>(i));
        (void)growing.memberType(key);
    });
    if (growing.getSubDoc("records[1023].value").get<double>("") != 1023.0) {
        throw std::logic_error("Cache growth benchmark lost its last insertion");
    }
    auto constexpr lifetimeIterations = 100'000UZ;
    measure("lifetime", 0, "construct-empty", lifetimeIterations, [](std::size_t) {
        Data::Json const json;
        Utility::Testing::benchmarkDoNotOptimize(&json);
    });
    measure("lifetime", 1, "construct-scalar", lifetimeIterations, [](std::size_t) {
        Data::Json json;
        json.set("", 1.0);
        Utility::Testing::benchmarkDoNotOptimize(&json);
    });
    Data::Json source;
    source.set("", 1.0);
    measure("lifetime", 0, "copy-scalar", lifetimeIterations, [&](std::size_t) {
        Data::Json copy;
        copy.copyFrom(source);
        Utility::Testing::benchmarkDoNotOptimize(&copy);
    });
    measure("lifetime", 1, "move-scalar", lifetimeIterations, [](std::size_t) {
        Data::Json original;
        original.set("", 1.0);
        Data::Json const moved(std::move(original));
        Utility::Testing::benchmarkDoNotOptimize(&moved);
    });
    measure("lifetime-batch64", 0, "construct-empty", lifetimeIterations / 100, [](std::size_t) {
        std::array<Data::Json, 64> const batch{};
        Utility::Testing::benchmarkDoNotOptimize(batch.data());
    });
    return Constants::Event::success;
}

Constants::Event Benchmark::largeFft(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() < 2) {
        return Constants::StandardCapture::Warning::Functional::tooFewArgs(domain.capture);
    }
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    auto size = Utility::Convert::Cast::String::to<std::size_t>(args[1]);
    if (!size.has_value()) {
        return Constants::StandardCapture::Warning::Functional::invalidArgument(domain.capture);
    }

    std::vector data(size.value(), 0.0);
    for (std::size_t i = 0; i < size.value(); ++i) {
        data[i] = static_cast<double>(i % 100); // Fill with some sample data
    }

    auto const start = Utility::Time::getTime();
    auto const result = Math::Fft::fft(data);
    auto const end = Utility::Time::getTime();

    domain.capture.log.println("FFT of size ", size.value(), " computed. Took ", end - start, " ms. First 10 results of ", result.size(), " total:");
    for (std::size_t i = 0; i < std::min(result.size(), static_cast<std::size_t>(10)); ++i) {
        domain.capture.log.println(result[i]);
    }
    if (result.size() != std::bit_ceil(size.value())) {
        domain.capture.error.println("FFT result size mismatch: expected ", std::bit_ceil(size.value()), " but got ", result.size());
        return Constants::Event::error;
    }
    return Constants::Event::success;
}

Constants::Event Benchmark::segmentedStringViewBenchmark(Utility::Args::SegmentedStringView const& args) const {
    if (args.size() > 2) {
        return Constants::StandardCapture::Warning::Functional::tooManyArgs(domain.capture);
    }

    auto constexpr nDefault = std::size_t{1'000'000};
    auto const n = args.size() == 2 ? Utility::Convert::Cast::String::to<std::size_t>(args[1]).value_or(nDefault) : nDefault;

    // NOLINTBEGIN
    auto constexpr strRaw = "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua."
        " Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat."
        " Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur."
        " Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.";
    auto constexpr strRawContains = "voluptate velit";
    auto constexpr strRawMissing = "missing string";
    // NOLINTEND

    auto const ssvArgs = Utility::StringHandler::split(strRaw, ' ');
    auto const ssv = Utility::Args::SegmentedStringView(ssvArgs);

    // Second ssv with same string for accurate operator== comparison
    auto const ssvArgs2 = Utility::StringHandler::split(strRaw, ' ');
    auto const ssv2 = Utility::Args::SegmentedStringView(ssvArgs2);

    std::string const longText(2048, 'x');
    std::array<std::string_view, 1> const longTokens{longText};
    auto const longView = Utility::Args::SegmentedStringView(longTokens.data(), longTokens.size());
    std::array<std::string_view, 6> const namedTokens{"--selected", longText, "--ignored", "ignored", "--selected", "tail"};
    auto const namedView = Utility::Args::SegmentedStringView(namedTokens.data(), namedTokens.size()).getNamedArgument<"--selected">();
    std::array<std::string_view, 1> constexpr suffixTokens{"tail"};
    auto const suffixView = Utility::Args::SegmentedStringView(suffixTokens.data(), suffixTokens.size());

    std::string const singleHaystackText(strRaw);
    std::array<std::string_view, 1> const singleHaystackTokens{singleHaystackText};
    auto const singleHaystack = Utility::Args::SegmentedStringView(singleHaystackTokens.data(), singleHaystackTokens.size());
    std::string const singleNeedleText(strRawContains);
    std::array<std::string_view, 1> const singleNeedleTokens{singleNeedleText};
    auto const singleNeedle = Utility::Args::SegmentedStringView(singleNeedleTokens.data(), singleNeedleTokens.size());
    std::string const shortText("hello world");
    std::array<std::string_view, 1> const shortTokens{shortText};
    auto const shortView = Utility::Args::SegmentedStringView(shortTokens.data(), shortTokens.size());
    std::string const shortNeedleText("world");
    std::array<std::string_view, 1> const shortNeedleTokens{shortNeedleText};
    auto const shortNeedle = Utility::Args::SegmentedStringView(shortNeedleTokens.data(), shortNeedleTokens.size());
    std::array<std::string_view, 2> constexpr multiNeedleTokens{"voluptate", "velit"};
    auto const multiNeedle = Utility::Args::SegmentedStringView(multiNeedleTokens.data(), multiNeedleTokens.size());
    std::string const repeatedText(192, 'a');
    std::string const repeatedNeedle = std::string(31, 'a') + 'b';
    std::array<std::string_view, 1> const repeatedTokens{repeatedText};
    auto const repeatedView = Utility::Args::SegmentedStringView(repeatedTokens.data(), repeatedTokens.size());
    std::array<std::string_view, 1> const repeatedNeedleTokens{repeatedNeedle};
    auto const repeatedNeedleView = Utility::Args::SegmentedStringView(repeatedNeedleTokens.data(), repeatedNeedleTokens.size());
    std::array<std::string_view, 5> const filteredTokens{"--selected", repeatedText, "--ignored", "ignored", "--selected"};
    auto const filteredView = Utility::Args::SegmentedStringView(filteredTokens.data(), filteredTokens.size()).getNamedArgument<"--selected">();

    std::array constexpr queries = {
        std::string_view{strRawContains},
        std::string_view{strRawMissing},
    };

    Utility::Testing::timeBenchmark([&] { return ssv.contains(queries[0]); }, n, "SegmentedStringView contains (true)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return ssv.contains(queries[1]); }, n, "SegmentedStringView contains (false)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return singleHaystack.contains(queries[0]); }, n, "SegmentedStringView contains single token (string_view match)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return singleHaystack.contains(singleNeedle); }, n, "SegmentedStringView contains single token (view match)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return shortView.contains(shortNeedle); }, n, "SegmentedStringView contains short token (view match)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return shortView.contains("missing"); }, n, "SegmentedStringView contains short token (string_view miss)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return repeatedView.contains(repeatedNeedle); }, n, "SegmentedStringView contains single token (string_view repeated miss)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return repeatedView.contains(repeatedNeedleView); }, n, "SegmentedStringView contains single token (view repeated miss)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return filteredView.contains(repeatedNeedleView); }, n, "SegmentedStringView contains filtered token (view repeated miss)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return singleHaystack.contains(multiNeedle); }, n, "SegmentedStringView contains multi-token needle", domain.capture);
    Utility::Testing::timeBenchmark([&] { return ssv.contains(multiNeedle); }, n, "SegmentedStringView contains across token boundary", domain.capture);
    Utility::Testing::timeBenchmark([&] { return ssv == ssv2; }, n, "SegmentedStringView equality", domain.capture); // NOLINT
    Utility::Testing::timeBenchmark([&] { return ssv.endsWith("laborum."); }, n, "SegmentedStringView endsWith (many tokens)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return longView.endsWith("xxxx"); }, n, "SegmentedStringView endsWith (long token)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return namedView.endsWith(suffixView); }, n, "SegmentedStringView endsWith (filtered)", domain.capture);
    Utility::Testing::timeBenchmark([&] { return longView.substring(2000, 8); }, n, "SegmentedStringView substring (long token)", domain.capture);
    return Constants::Event::success;
}

} // namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest
