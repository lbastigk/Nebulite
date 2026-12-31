//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <expected>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Nebulite
#include "Nebulite/Utility/Args/SegmentedStringView.hpp"
#include "Nebulite/Utility/Args/StringIterators.hpp"

//------------------------------------------
// Defines

/**
 * @brief Will use memcmp if contiguous memory is available
 * @details Still slower than character-by-character-comparisons.
 */
//#define NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED

//------------------------------------------

namespace {

std::size_t countCharacters(Nebulite::Utility::Args::FoundationalType const strings) {
    auto const whitespaceCount = strings.empty() ? 0 : strings.size() - 1;
    return whitespaceCount + std::ranges::fold_left(
        strings,
        std::size_t{0},
        [](std::size_t const acc, std::string_view const s) {
            return acc + s.size();
        }
    );
}

template<StringIteratorLike A, StringIteratorLike B>
bool constexpr bothAreStringViewIterators() {
    return std::is_same_v<A, Nebulite::Utility::Args::StringViewIterator>
        && std::is_same_v<B, Nebulite::Utility::Args::StringViewIterator>;
}

template<StringIteratorLike A, StringIteratorLike B>
bool isEqual(A itA, B itB) {
    if constexpr (bothAreStringViewIterators<A, B>()) {
        auto lA = itA.contiguousMemoryAvailable();
        auto lB = itB.contiguousMemoryAvailable();
        if (lA != lB) {
            return false;
        }
        return std::__memcmp(itA.contiguousData(), itB.contiguousData(), lA) == 0;
    }
    else {
        while (!itA.endReached() && !itB.endReached()) {
#ifdef NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
            auto n = std::min(
                itA.contiguousMemoryAvailable(),
                itB.contiguousMemoryAvailable()
            );
            if (n > 0) {
                if (std::__memcmp(itA.contiguousData(), itB.contiguousData(), n) != 0) {
                    return false;
                }
                itA.advanceBy(n);
                itB.advanceBy(n);
            }
            else {
#endif // NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
                if (itA.get() != itB.get()) {
                    return false;
                }
                ++itA;
                ++itB;
#ifdef NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
            }
#endif // NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
        }
        return itA.endReached() && itB.endReached();
    }
}

template<StringIteratorLike A, StringIteratorLike B>
bool compareUntilOneEnds(A itA, B itB) {
    if constexpr (bothAreStringViewIterators<A, B>()) {
        auto n = std::min(
            itA.contiguousMemoryAvailable(),
            itB.contiguousMemoryAvailable()
        );
        return std::__memcmp(itA.contiguousData(), itB.contiguousData(), n) == 0;
    }
    else {
        while (!itA.endReached() && !itB.endReached()) {
#ifdef NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
            auto n = std::min(
                itA.contiguousMemoryAvailable(),
                itB.contiguousMemoryAvailable()
            );
            if (n > 0) {
                if (std::__memcmp(itB.contiguousData(), itA.contiguousData(), n) != 0) {
                    return false;
                }
                itA.advanceBy(n);
                itB.advanceBy(n);
            }
            else {
#endif // NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
                if (itA.get() != itB.get()) {
                    return false;
                }
                ++itA;
                ++itB;
#ifdef NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
            }
#endif // NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_COMPARE_BATCHED
        }
        return true;
    }
}

} // namespace

namespace Nebulite::Utility::Args {

//------------------------------------------
// CharacterCount helper struct

CharacterCount::CharacterCount(FoundationalType const args) : count(countCharacters(args)) {}

CharacterCount::CharacterCount(std::size_t const c) : count(c) {}

//------------------------------------------
// Constructor etc.

SegmentedStringView::SegmentedStringView() = default;

SegmentedStringView::SegmentedStringView(FoundationalType const args) : data(args) {}

//------------------------------------------
// Operators

bool SegmentedStringView::operator==(SegmentedStringView const& other) const {
    if (data.size() != other.data.size()) {
        return false;
    }
    for (std::size_t index = 0; index < data.size(); ++index) {
        assert(!data[index].contains(' ')  && "All strings must be split properly by whitespaces!");
        assert(!other.data[index].contains(' ') && "All strings must be split properly by whitespaces!");
        if (data[index] != other[index]) {
            return false;
        }
    }
    return true;
}

bool SegmentedStringView::operator!=(SegmentedStringView const& other) const{
    return !(*this == other); // NOLINT(readability-redundant-parentheses)
}

bool SegmentedStringView::operator==(std::string_view const other) const {
    return isEqual(SpanIterator{data}, StringViewIterator{other});
}

bool SegmentedStringView::operator!=(std::string_view const other) const{
    return !(*this == other); // NOLINT(readability-redundant-parentheses)
}

[[nodiscard]] std::string_view SegmentedStringView::operator[](std::size_t const index) const {
    return data[index];
}

//------------------------------------------
// Range

[[nodiscard]] decltype(SegmentedStringView::data.at(0)) SegmentedStringView::at(std::size_t const index) const {
    return data.at(index);
}

[[nodiscard]] decltype(SegmentedStringView::data.begin()) SegmentedStringView::begin() const {
    return data.begin();
}

[[nodiscard]] decltype(SegmentedStringView::data.end()) SegmentedStringView::end() const {
    return data.end();
}

[[nodiscard]] decltype(SegmentedStringView::data.front()) SegmentedStringView::front() const {
    return data.front();
}

[[nodiscard]] decltype(SegmentedStringView::data.back()) SegmentedStringView::back() const {
    return data.back();
}

//------------------------------------------
// Size

bool SegmentedStringView::empty() const {
    return data.empty();
}

std::size_t SegmentedStringView::characterCount() const {
    return charCount.get(data).count;
}

std::size_t SegmentedStringView::size() const {
    return data.size();
}

//------------------------------------------
// Span

SegmentedStringView SegmentedStringView::subspan(std::size_t const index) const {
    return SegmentedStringView(data.subspan(index));
}

SegmentedStringView SegmentedStringView::subspan(std::size_t const startIndex, std::size_t const count) const {
    return SegmentedStringView(data.subspan(startIndex, count));
}

std::expected<void, std::string> SegmentedStringView::validateNamedArguments(std::span<NamedArgument const> const specifications) const {
    for (std::size_t i = 0; i < specifications.size(); ++i) {
        auto const name = specifications[i].name;
        if (!name.starts_with("--") || name.size() <= 2) {
            return std::unexpected("invalid argument specification '" + std::string(name) + "'.");
        }
        if (std::ranges::find(specifications.first(i), name, &NamedArgument::name) != specifications.first(i).end()) {
            return std::unexpected("duplicate argument specification '" + std::string(name) + "'.");
        }
    }

    std::vector seen(specifications.size(), false);
    for (std::size_t i = 0; i < data.size(); i += 2) {
        auto const specification = std::ranges::find(specifications, data[i], &NamedArgument::name);
        if (specification == specifications.end()) {
            return std::unexpected("unknown argument '" + std::string(data[i]) + "'.");
        }
        auto const index = static_cast<std::size_t>(std::distance(specifications.begin(), specification));
        if (seen[index]) {
            return std::unexpected("duplicate argument '" + std::string(data[i]) + "'.");
        }
        if (i + 1 == data.size() || data[i + 1].starts_with("--")) {
            return std::unexpected("argument '" + std::string(data[i]) + "' requires a value.");
        }
        if (!specification->allowEmpty && data[i + 1].empty()) {
            return std::unexpected("argument '" + std::string(data[i]) + "' requires a non-empty value.");
        }
        seen[index] = true;
    }

    for (std::size_t i = 0; i < specifications.size(); ++i) {
        if (specifications[i].requirement == NamedArgument::Requirement::required && !seen[i]) {
            return std::unexpected("missing required argument '" + std::string(specifications[i].name) + "'.");
        }
    }
    return {};
}

std::string_view SegmentedStringView::getNamedArgumentImpl(std::string_view const name) const{
    assert(name.starts_with("--"));
    assert(name.size() > 2);
    if (auto it = std::ranges::find(data, name); it != data.end()) {
        std::advance(it, 1);
        // Another named argument is not a value
        if (it != data.end() && !it->starts_with("--")) {
            return *it;
        }
    }
    return {};
}

SegmentedStringView SegmentedStringView::getNamedSpannedArgumentImpl(std::string_view const name) const {
    assert(name.starts_with("--"));
    assert(name.size() > 2);

    auto const it = std::ranges::find(data, name);
    if (it == data.end()) {
        return {};
    }

    // The named argument itself is not part of the returned span.
    auto const first = std::next(it);
    if (first == data.end()) {
        return SegmentedStringView{};
    }

    // Find the next named argument.
    auto const last = std::ranges::find_if(
        first,
        data.end(),
        [](std::string_view const arg) {
            return arg.starts_with("--");
        }
    );

    return SegmentedStringView{std::span{first, last}};
}

//------------------------------------------
// Substring

std::string SegmentedStringView::substring(std::size_t const startIndex, std::size_t const count) const {
    if (count == 0 || startIndex > characterCount()) {
        return "";
    }
    std::string result;
    result.reserve(characterCount() - startIndex);
    auto it = SpanIterator{data};
    for (std::size_t i = 0; i < startIndex + count && !it.endReached(); ++i) {
        if (i < startIndex) {
            ++it;
        }
        else {
            result += it.get();
        }
    }
    return result;
}

//------------------------------------------
// Copy

void SegmentedStringView::copy(std::vector<std::string_view>& other) const{
    std::ranges::copy(data, std::back_inserter(other));
}

void SegmentedStringView::copySubspan(std::vector<std::string_view>& other, std::size_t const startIndex) const {
    std::ranges::copy(data.subspan(startIndex), std::back_inserter(other));
}

void SegmentedStringView::copySubspan(std::vector<std::string_view>& other, std::size_t const startIndex, std::size_t const count) const{
    std::ranges::copy(data.subspan(startIndex, count), std::back_inserter(other));
}

void SegmentedStringView::copy(std::vector<std::string>& other) const{
    for (auto const& arg : data) {
        other.emplace_back(arg);
    }
}

void SegmentedStringView::copySubspan(std::vector<std::string>& other, std::size_t const startIndex) const {
    for (auto const& arg : data.subspan(startIndex)) {
        other.emplace_back(arg);
    }
}

void SegmentedStringView::copySubspan(std::vector<std::string>& other, std::size_t const startIndex, std::size_t const count) const{
    for (auto const& arg : data.subspan(startIndex, count)) {
        other.emplace_back(arg);
    }
}

//------------------------------------------
// Generate

namespace {
std::string recombineAny(FoundationalType const& args, std::size_t const startIndex, std::size_t const count) {
    auto const max = std::min( args.size(), startIndex+count);
    std::string result;
    if (startIndex >= max) {
        return result;
    }
    for (std::size_t i = startIndex; i < max; ++i) {
        // TODO: consider adding back quotes if any arg has a whitespace
        //       if arg.contains(' ')
        //         if arg.contains('"')
        //           result += '\'' + arg + '\''
        //         else
        //           result += '"' + arg + '"'
        result += args[i];
        // Don't add a whitespace if it's the last argument
        if (i < max - 1) {
            result += ' ';
        }
    }
    return result;
}
} // namespace

std::string SegmentedStringView::recombine() const {
    return recombineAny(data, 0, data.size());
}

std::string SegmentedStringView::recombineSubspan(std::size_t const startIndex) const {
    return recombineAny(data, startIndex, data.size());
}

std::string SegmentedStringView::recombineSubspan(std::size_t const startIndex, std::size_t const count) const {
    return recombineAny(data, startIndex, count);
}

//------------------------------------------
// Compare

bool SegmentedStringView::beginsWith(char const c) const{
    if (empty()) {
        return false;
    }
    return data.begin()->starts_with(c);
}

bool SegmentedStringView::beginsWith(std::string_view const other) const {
    if (other.size() > characterCount()) {
        return false;
    }
    return compareUntilOneEnds(SpanIterator{data}, StringViewIterator{other});
}

bool SegmentedStringView::beginsWith(SegmentedStringView const& other) const {
    if (other.characterCount() > characterCount()) {
        return false;
    }
    return compareUntilOneEnds(SpanIterator{data}, SpanIterator{other.data});
}

bool SegmentedStringView::endsWith(char const c) const {
    if (empty()) {
        return false;
    }
    return data.back().ends_with(c);
}

bool SegmentedStringView::endsWith(std::string_view const other) const {
    if (other.size() > characterCount()) {
        return false;
    }
    auto itSelf = SpanIterator{data};
    auto const itOther = StringViewIterator{other};

    auto const sizeDiff = characterCount() - other.size();
    for (std::size_t i = 0; i < sizeDiff; ++i) {
        ++itSelf;
    }
    return isEqual(itOther, itSelf);
}

bool SegmentedStringView::endsWith(SegmentedStringView const& other) const {
    if (other.characterCount() > characterCount()) {
        return false;
    }
    auto itSelf = SpanIterator{data};
    auto const itOther = SpanIterator{other.data};

    auto const sizeDiff = characterCount() - other.characterCount();
    for (std::size_t i = 0; i < sizeDiff; ++i) {
        ++itSelf;
    }
    return isEqual(itOther, itSelf);
}

bool SegmentedStringView::contains(char const c) const{
    return checkEachCharacter([c](char const ch) {
        return ch == c;
    });
}

bool SegmentedStringView::contains(std::string_view const other) const {
    if (other.size() > characterCount()) {
        return false;
    }
    if (other.empty()){
        return true;
    }
    auto itSelf = SpanIterator{data};
    auto const itOther = StringViewIterator{other};
    auto const sizeDiff = characterCount() - other.size();
    if (sizeDiff == 0) {
        return isEqual(itOther, itSelf);
    }
    for (std::size_t i = 0; i <= sizeDiff; ++i) {
        if (compareUntilOneEnds(itOther, itSelf)) {
            return true;
        }
        ++itSelf;
    }
    return false;
}

bool SegmentedStringView::contains(SegmentedStringView const& other) const {
    if (other.characterCount() > characterCount()) {
        return false;
    }
    if (other.empty()) {
        return true;
    }
    auto itSelf = SpanIterator{data};
    auto const itOther = SpanIterator{other.data};
    auto const sizeDiff = characterCount() - other.characterCount();
    if (sizeDiff == 0) {
        return isEqual(itOther, itSelf);
    }
    for (std::size_t i = 0; i <= sizeDiff; ++i) {
        if (compareUntilOneEnds(itOther, itSelf)) {
            return true;
        }
        ++itSelf;
    }
    return false;
}

} // namespace Nebulite::Utility::Args
