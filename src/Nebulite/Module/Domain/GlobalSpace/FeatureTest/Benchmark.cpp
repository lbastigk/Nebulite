//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// Nebulite
#include "Nebulite/Constants/Event.hpp"
#include "Nebulite/Constants/StandardCapture.hpp"
#include "Nebulite/Core/GlobalSpace.hpp"
#include "Nebulite/Math/FFT.hpp"
#include "Nebulite/Module/Domain/GlobalSpace/FeatureTest/Benchmark.hpp"
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"
#include "Nebulite/Utility/StringHandler.hpp"
#include "Nebulite/Utility/Testing.hpp"
#include "Nebulite/Utility/Time.hpp"

//------------------------------------------
namespace Nebulite::Module::Domain::GlobalSpace::FeatureTest {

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
