//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint> // NOLINT
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Data/Document/Json.hpp"
#include "Nebulite/Data/Document/JsonCache.hpp"
#include "Nebulite/Data/Document/PathHasher.hpp"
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

/**
 * @struct SignatureCacheEntry
 * @brief Models signature metadata stored alongside a real cache entry.
 */
struct SignatureCacheEntry : Data::CacheEntry {
    SignatureCacheEntry(Data::CacheAllocator& allocator, std::string_view const key)
        : CacheEntry(allocator, key) {}
};

enum class MockState : std::uint8_t { clean,
                                      dirty,
                                      pointerModified,
                                      mixed };
enum class MockFilter : std::uint8_t { baseline,
                                       beforeNumeric,
                                       afterNumeric };

/**
 * @struct MockScanResult
 * @brief Records candidate identity checksums and untimed scan operation counts.
 */
struct MockScanResult {
    std::size_t selected = 0;
    std::size_t checksum = 0;
    std::size_t exactChecks = 0;
    std::size_t numericChecks = 0;
    std::size_t signatureChecks = 0;
};

/**
 * @struct MockFixture
 * @brief Holds immutable cached keys and a query for a candidate-scan workload.
 */
struct MockFixture {
    std::string query;
    std::vector<std::string> keys;
    std::vector<std::size_t> relatedIds;
};

MockFixture makeMockFixture(std::string_view const name, std::size_t const size) {
    MockFixture fixture{.query = "", .keys = {}, .relatedIds = {}};
    std::string const shared = "configurationForTheEntireApplication.sharedSettingsForEverySubsystem";
    std::string const deep = "settings.rendering.pipeline.effects.parameters";
    if (name == "short")
        fixture.query = "target.value";
    else if (name == "long-prefix")
        fixture.query = shared + ".branch0.value";
    else if (name == "deep")
        fixture.query = deep + ".group0.value";
    else if (name == "array" || name == "array-collision")
        fixture.query = "items[0].value";
    else if (name == "member-collision")
        fixture.query = "apple.value";
    else if (name != "root")
        throw std::logic_error("Unknown path signature benchmark fixture");

    fixture.keys.reserve(size);
    fixture.keys.emplace_back(Data::Json::findParentKey(fixture.query));
    if (name == "root")
        fixture.relatedIds.push_back(0);
    for (std::size_t i = 1; i < size; ++i) {
        auto const group = (i - 1) % 16;
        auto const suffix = ".value" + std::to_string(i);
        if (name == "long-prefix")
            fixture.keys.emplace_back(shared + ".branch" + std::to_string(group) + suffix);
        else if (name == "deep")
            fixture.keys.emplace_back(deep + ".group" + std::to_string(group) + suffix);
        else if (name == "array")
            fixture.keys.emplace_back("items[" + std::to_string(group) + "]" + suffix);
        else if (name == "array-collision")
            fixture.keys.emplace_back("items[" + std::to_string(group == 0 ? 0 : 3844) + "]" + suffix);
        else if (name == "member-collision")
            fixture.keys.emplace_back(std::string(group == 0 ? "apple" : "angle") + suffix);
        else
            fixture.keys.emplace_back((group == 0 ? "target" : "other" + std::to_string(group)) + suffix);
        if (name == "root" || group == 0)
            fixture.relatedIds.push_back(i);
    }
    return fixture;
}

template <typename Entry>
auto makeMockCache(std::vector<std::string> const& keys, Data::CacheAllocator& allocator, MockState const state) {
    std::vector<std::pair<std::string, std::shared_ptr<Entry>>> cache;
    cache.reserve(keys.size());
    for (std::size_t i = 0; i < keys.size(); ++i) {
        auto entry = [&] {
            if constexpr (std::is_same_v<Entry, SignatureCacheEntry>)
                return std::make_shared<Entry>(allocator, keys[i]);
            else
                return std::make_shared<Entry>(allocator);
        }();
        entry->setValueClean(static_cast<double>(i));
        bool modified = state == MockState::pointerModified;
        if (state == MockState::dirty)
            entry->state = Data::CacheEntry::State::dirty;
        else if (state == MockState::mixed) {
            switch ((i + i / 16) % 8) {
            case 0:
                entry->state = Data::CacheEntry::State::dirty;
                break;
            case 1:
                modified = true;
                break;
            case 2:
                entry->state = Data::CacheEntry::State::derived;
                modified = true;
                break;
            case 3:
                entry->state = Data::CacheEntry::State::deleted;
                modified = true;
                break;
            case 4:
                entry->state = Data::CacheEntry::State::derived;
                break;
            case 5:
                entry->state = Data::CacheEntry::State::deleted;
                break;
            case 6:
                entry->state = Data::CacheEntry::State::malformed;
                modified = true;
                break;
            case 7:
                break;
            default:
                throw std::logic_error("Unknown mock cache state");
            }
        }
        if (modified)
            *entry->stableDoublePointer += 1;
        cache.emplace_back(keys[i], std::move(entry));
    }
    return cache;
}

template <MockFilter Filter, bool Instrument, typename Entry>
MockScanResult mockCandidateScan(std::vector<std::pair<std::string, std::shared_ptr<Entry>>> const& cache,
                                 std::string_view const parent, std::string_view const signature,
                                 std::vector<std::size_t>* const selectedIds) {
    MockScanResult result;
    for (std::size_t i = 0; i < cache.size(); ++i) {
        auto const& [key, entry] = cache[i];
        if (entry->state == Data::CacheEntry::State::malformed)
            continue;
        auto const rejectSignature = [&] {
            if constexpr (Filter == MockFilter::baseline)
                return false;
            else {
                if constexpr (Instrument)
                    ++result.signatureChecks;
                return !entry->mayMatchPathSignature(signature);
            }
        };
        if constexpr (Filter == MockFilter::beforeNumeric) {
            if (rejectSignature())
                continue;
        }
        if (entry->state != Data::CacheEntry::State::dirty) {
            if constexpr (Instrument)
                ++result.numericChecks;
            if (!entry->stableDoublePointerWasModified())
                continue;
        }
        if constexpr (Filter == MockFilter::afterNumeric) {
            if (rejectSignature())
                continue;
        }
        // Match Json::flush's proper-descendant boundary check, including its root exception.
        if (!parent.empty()) {
            if constexpr (Instrument)
                ++result.exactChecks;
            if (!key.starts_with(parent) || key.size() == parent.size())
                continue;
            if (key[parent.size()] != '.' && key[parent.size()] != '[')
                continue;
        }
        ++result.selected;
        result.checksum += i + 1;
        if constexpr (Instrument) {
            if (selectedIds != nullptr)
                selectedIds->push_back(i);
        }
    }
    return result;
}

template <MockFilter Filter, bool Instrument = false, typename Entry>
MockScanResult mockFlushScan(std::vector<std::pair<std::string, std::shared_ptr<Entry>>> const& cache,
                             std::string_view const query, std::vector<std::size_t>* const selectedIds = nullptr) {
    auto const parent = Data::Json::findParentKey(query);
    if (parent.empty())
        return mockCandidateScan<MockFilter::baseline, Instrument>(cache, parent, {}, selectedIds);
    if constexpr (Filter == MockFilter::baseline)
        return mockCandidateScan<Filter, Instrument>(cache, parent, {}, selectedIds);
    else {
        auto const signature = Data::PathHasher::hash(parent);
        return mockCandidateScan<Filter, Instrument>(cache, parent, signature, selectedIds);
    }
}

template <typename F>
double measureMockScan(F&& scan, std::size_t const iterations) {
    auto const start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        Utility::Testing::benchmarkDoNotOptimize(scan());
    }
    auto const elapsed = std::chrono::steady_clock::now() - start;
    return std::chrono::duration<double, std::nano>(elapsed).count() / static_cast<double>(iterations);
}

template <typename Entry>
double measureMockInsertion(std::vector<std::string> const& keys) {
    std::array<double, 5> samples{};
    for (auto& sample : samples) {
        Data::CacheAllocator allocator(Data::CacheEntry::standardNumericValue);
        auto const start = std::chrono::steady_clock::now();
        auto const cache = makeMockCache<Entry>(keys, allocator, MockState::clean);
        auto const elapsed = std::chrono::steady_clock::now() - start;
        Utility::Testing::benchmarkDoNotOptimize(cache.data());
        sample = std::chrono::duration<double, std::nano>(elapsed).count() / static_cast<double>(keys.size());
    }
    std::sort(samples.begin(), samples.end());
    return samples[samples.size() / 2];
}

} // namespace

Constants::Event Benchmark::pathHasherBenchmark() const {
    domain.capture.log.println("Mock candidate scans only: no RapidJSON writes or exact-lookup hashmap.");
    domain.capture.log.println("Entry signatures are cached; parent selection/encoding are timed; root queries bypass signatures.");
    domain.capture.log.println("Scan times are medians of three rotated rounds; insertion times are medians of five builds, excluding destruction.");
    domain.capture.log.println("All mock entries use the current CacheEntry layout; baseline insertion omits signature encoding.");
    domain.capture.log.println("Signature slot storage per entry: ", sizeof(Data::CacheEntry::pathSignature), " bytes, plus any heap-backed signature payload.");
    domain.capture.log.println("insertion,case,entries,baseline_ns_per_entry,signature_ns_per_entry,signature_payload_bytes");
    domain.capture.log.println("scan,case,state,entries,iterations,mode,ns_per_scan,selected,exact_checks,numeric_checks,signature_checks");
    std::array<std::string_view, 4> constexpr stateNames{"clean", "dirty", "pointer-modified", "mixed"};
    std::array<std::string_view, 3> constexpr filterNames{"baseline", "signature-before", "signature-after"};
    for (std::size_t const size : {16, 128, 1024}) {
        for (std::string_view const name : {"root", "short", "long-prefix", "deep", "array", "member-collision", "array-collision"}) {
            auto const fixture = makeMockFixture(name, size);
            auto const baselineInsertion = measureMockInsertion<Data::CacheEntry>(fixture.keys);
            auto const signatureInsertion = measureMockInsertion<SignatureCacheEntry>(fixture.keys);
            for (std::size_t stateIndex = 0; stateIndex < stateNames.size(); ++stateIndex) {
                auto const state = static_cast<MockState>(stateIndex);
                Data::CacheAllocator baselineAllocator(Data::CacheEntry::standardNumericValue);
                Data::CacheAllocator signatureAllocator(Data::CacheEntry::standardNumericValue);
                auto const baseline = makeMockCache<Data::CacheEntry>(fixture.keys, baselineAllocator, state);
                auto const signatures = makeMockCache<SignatureCacheEntry>(fixture.keys, signatureAllocator, state);
                if (stateIndex == 0) {
                    std::size_t payload = 0;
                    for (auto const& [key, entry] : signatures)
                        payload += entry->pathSignature.size();
                    domain.capture.log.println("insertion,", name, ",", size, ",", baselineInsertion, ",", signatureInsertion, ",", payload);
                }

                std::array<std::vector<std::size_t>, 3> selectedIds;
                std::array const counts{
                    mockFlushScan<MockFilter::baseline, true>(baseline, fixture.query, &selectedIds[0]),
                    mockFlushScan<MockFilter::beforeNumeric, true>(signatures, fixture.query, &selectedIds[1]),
                    mockFlushScan<MockFilter::afterNumeric, true>(signatures, fixture.query, &selectedIds[2]),
                };
                std::vector<std::size_t> expectedIds;
                for (auto const id : fixture.relatedIds) {
                    auto const& entry = baseline[id].second;
                    if (entry->state != Data::CacheEntry::State::malformed && (entry->state == Data::CacheEntry::State::dirty || entry->stableDoublePointerWasModified())) {
                        expectedIds.push_back(id);
                    }
                }
                for (auto const& ids : selectedIds) {
                    if (ids != expectedIds) {
                        throw std::logic_error("Incorrect mock scan candidates for " + std::string(name) + "/" + std::string(stateNames[stateIndex]));
                    }
                }
                auto const baselineScan = [&] {
                    auto const result = mockFlushScan<MockFilter::baseline>(baseline, fixture.query);
                    return result.checksum ^ result.selected;
                };
                auto const beforeScan = [&] {
                    auto const result = mockFlushScan<MockFilter::beforeNumeric>(signatures, fixture.query);
                    return result.checksum ^ result.selected;
                };
                auto const afterScan = [&] {
                    auto const result = mockFlushScan<MockFilter::afterNumeric>(signatures, fixture.query);
                    return result.checksum ^ result.selected;
                };
                for (std::size_t i = 0; i < 100; ++i) {
                    Utility::Testing::benchmarkDoNotOptimize(baselineScan());
                    Utility::Testing::benchmarkDoNotOptimize(beforeScan());
                    Utility::Testing::benchmarkDoNotOptimize(afterScan());
                }
                auto const iterations = std::max(std::size_t{1000}, std::size_t{1'000'000} / size);
                std::array<std::array<double, 3>, 3> samples{};
                for (std::size_t round = 0; round < 3; ++round) {
                    for (std::size_t offset = 0; offset < 3; ++offset) {
                        auto const mode = (round + offset) % 3;
                        switch (mode) {
                        case 0:
                            samples[mode][round] = measureMockScan(baselineScan, iterations);
                            break;
                        case 1:
                            samples[mode][round] = measureMockScan(beforeScan, iterations);
                            break;
                        case 2:
                            samples[mode][round] = measureMockScan(afterScan, iterations);
                            break;
                        default:
                            throw std::logic_error("Unknown mock scan filter");
                        }
                    }
                }
                for (std::size_t mode = 0; mode < samples.size(); ++mode) {
                    std::sort(samples[mode].begin(), samples[mode].end());
                    auto const& count = counts[mode];
                    domain.capture.log.println("scan,", name, ",", stateNames[stateIndex], ",", size, ",", iterations, ",", filterNames[mode],
                                               ",", samples[mode][1], ",", count.selected, ",", count.exactChecks, ",", count.numericChecks, ",", count.signatureChecks);
                }
            }
        }
    }
    return Constants::Event::success;
}

Constants::Event Benchmark::jsonFlushBenchmark() const {
    for (std::size_t const size : {16, 128, 1024}) {
        Data::Json json;
        json.deserialize(R"({"target":{"value":1},"other":{}})");
        auto* const target = json.getStableDoublePointer("target.value");
        for (std::size_t i = 0; i < size; ++i) {
            json.set("other.value" + std::to_string(i), static_cast<double>(i));
        }
        domain.capture.log.println("JSON flush with ", size, " unrelated cached values:");
        auto constexpr iterations = std::size_t{100'000};
        Utility::Testing::timeBenchmark([&] { return json.memberType(""); }, iterations, "JSON root flush (clean)", domain.capture);
        Utility::Testing::timeBenchmark([&] { return json.memberType("target.value"); }, iterations, "JSON partial flush (clean)", domain.capture);
        Utility::Testing::timeBenchmark([&] {
            *target += 1;
            return json.memberType("");
        }, iterations, "JSON root flush (pointer write)", domain.capture);
        Utility::Testing::timeBenchmark([&] {
            *target += 1;
            return json.memberType("target.value");
        }, iterations, "JSON partial flush (pointer write)", domain.capture);
        Utility::Testing::timeBenchmark([&] {
            json.set("target.value", *target + 1);
            return json.memberType("target.value");
        }, iterations, "JSON partial flush (setter write)", domain.capture);
        Utility::Testing::timeBenchmark([&] {
            return json.getSubDoc("target.value|add 1").get<double>("").value();
        }, iterations / 10, "JSON scalar transformation", domain.capture);
    }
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
