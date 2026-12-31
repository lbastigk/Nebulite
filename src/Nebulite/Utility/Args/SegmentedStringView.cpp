//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <expected>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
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
// Constructor etc.

SegmentedStringView::SegmentedStringView() = default;

SegmentedStringView::SegmentedStringView(FoundationalType const args) : data(args) {}

SegmentedStringView::SegmentedStringView(FoundationalType const args, std::optional<std::string_view> const argumentName, bool const startsInSelectedGroup)
    : data(args), name(argumentName), startsSelected(startsInSelectedGroup) {}

//------------------------------------------
// Iterator

SegmentedStringView::Iterator::Iterator(FoundationalType const args, std::optional<std::string_view> const argumentName, bool const startsInSelectedGroup, bool const atEnd)
    : it(atEnd ? args.end() : args.begin()), last(args.end()), name(argumentName),
      activeName(startsInSelectedGroup && argumentName ? argumentName.value() : std::string_view{}) {
    seek();
}

void SegmentedStringView::Iterator::seek() {
    if (!name) {
        return;
    }
    while (it != last) {
        if ((*it).starts_with("--")) {
            activeName = (*it).substr(2);
        } else if (activeName == name.value()) {
            return;
        }
        ++it;
    }
}

SegmentedStringView::Iterator::reference SegmentedStringView::Iterator::operator*() const {
    return *it;
}

SegmentedStringView::Iterator& SegmentedStringView::Iterator::operator++() {
    ++it;
    seek();
    return *this;
}

SegmentedStringView::Iterator SegmentedStringView::Iterator::operator++(int) {
    auto previous = *this;
    ++*this;
    return previous;
}

bool SegmentedStringView::Iterator::operator==(Iterator const& other) const {
    return it == other.it && last == other.last && name == other.name;
}

//------------------------------------------
// Operators

bool SegmentedStringView::operator==(SegmentedStringView const& other) const {
    if (name || other.name) {
        return std::ranges::equal(*this, other);
    }
    if (data.size() != other.data.size()) {
        return false;
    }
    for (std::size_t index = 0; index < data.size(); ++index) {
        if (data[index] != other[index]) {
            return false;
        }
    }
    return true;
}

bool SegmentedStringView::operator!=(SegmentedStringView const& other) const {
    return !(*this == other); // NOLINT(readability-redundant-parentheses)
}

bool SegmentedStringView::operator==(std::string_view const other) const {
    return isEqual(SpanIterator{begin(), end()}, StringViewIterator{other});
}

bool SegmentedStringView::operator!=(std::string_view const other) const {
    return !(*this == other); // NOLINT(readability-redundant-parentheses)
}

[[nodiscard]] std::string_view SegmentedStringView::operator[](std::size_t const index) const {
    return name ? at(index) : data[index];
}

//------------------------------------------
// Range

std::string_view const& SegmentedStringView::at(std::size_t const index) const {
    if (!name) {
        return data.at(index);
    }
    auto it = begin();
    auto const last = end();
    std::size_t skipped = 0;
    while (skipped < index && it != last) {
        ++it;
        ++skipped;
    }
    if (it == last) {
        throw std::out_of_range("SegmentedStringView::at index exceeds the selected token count");
    }
    return *it;
}

SegmentedStringView::Iterator SegmentedStringView::begin() const {
    return {data, name, startsSelected, false};
}

SegmentedStringView::Iterator SegmentedStringView::end() const {
    return {data, name, startsSelected, true};
}

std::string_view const& SegmentedStringView::front() const {
    return name ? *begin() : data.front();
}

std::string_view const& SegmentedStringView::back() const {
    if (!name) {
        return data.back();
    }
    auto it = begin();
    auto const last = end();
    assert(it != last);
    auto const* result = &*it;
    for (++it; it != last; ++it) {
        result = &*it;
    }
    return *result;
}

//------------------------------------------
// Size

bool SegmentedStringView::empty() const {
    return name ? begin() == end() : data.empty();
}

std::size_t SegmentedStringView::characterCount() const {
    if (!charCount) {
        if (!name) {
            charCount = countCharacters(data);
        } else {
            std::size_t count = 0;
            bool first = true;
            for (auto const value : *this) {
                count += value.size() + (first ? 0 : 1);
                first = false;
            }
            charCount = count;
        }
    }
    return charCount.value();
}

std::size_t SegmentedStringView::size() const {
    return name ? static_cast<std::size_t>(std::ranges::distance(begin(), end())) : data.size();
}

//------------------------------------------
// Span

SegmentedStringView SegmentedStringView::subspan(std::size_t const index) const {
    if (!name) {
        return SegmentedStringView(data.subspan(index));
    }
    auto it = begin();
    auto const last = end();
    std::size_t skipped = 0;
    while (skipped < index && it != last) {
        ++it;
        ++skipped;
    }
    if (skipped != index) {
        throw std::out_of_range("SegmentedStringView::subspan index exceeds the selected token count");
    }
    return {FoundationalType{it.it, data.end()}, name, true};
}

SegmentedStringView SegmentedStringView::subspan(std::size_t const startIndex, std::size_t const count) const {
    if (!name) {
        return SegmentedStringView(data.subspan(startIndex, count));
    }
    auto const tail = subspan(startIndex);
    auto it = tail.begin();
    auto const last = tail.end();
    std::size_t taken = 0;
    while (taken < count && it != last) {
        ++it;
        ++taken;
    }
    if (taken != count) {
        throw std::out_of_range("SegmentedStringView::subspan count exceeds the selected token count");
    }
    return {FoundationalType{tail.data.begin(), it.it}, name, true};
}

std::expected<void, std::string> SegmentedStringView::validateNamedArguments(std::span<NamedArgument const> const specifications) const {
    for (std::size_t i = 0; i < specifications.size(); ++i) {
        auto const argumentName = specifications[i].name;
        if (!argumentName.starts_with("--") || argumentName.size() <= 2) {
            return std::unexpected("invalid argument specification '" + std::string(argumentName) + "'.");
        }
        if (std::ranges::find(specifications.first(i), argumentName, &NamedArgument::name) != specifications.first(i).end()) {
            return std::unexpected("duplicate argument specification '" + std::string(argumentName) + "'.");
        }
    }

    std::vector seen(specifications.size(), false);
    auto it = begin();
    auto const last = end();
    while (it != last) {
        auto const argument = *it;
        ++it;
        auto const specification = std::ranges::find(specifications, argument, &NamedArgument::name);
        if (specification == specifications.end()) {
            return std::unexpected("unknown argument '" + std::string(argument) + "'.");
        }
        auto const index = static_cast<std::size_t>(std::distance(specifications.begin(), specification));
        if (seen[index]) {
            return std::unexpected("duplicate argument '" + std::string(argument) + "'.");
        }
        if (it == last || (*it).starts_with("--")) {
            return std::unexpected("argument '" + std::string(argument) + "' requires a value.");
        }
        if (!specification->allowEmpty && (*it).empty()) {
            return std::unexpected("argument '" + std::string(argument) + "' requires a non-empty value.");
        }
        ++it;
        seen[index] = true;
    }

    for (std::size_t i = 0; i < specifications.size(); ++i) {
        if (specifications[i].requirement == NamedArgument::Requirement::required && !seen[i]) {
            return std::unexpected("missing required argument '" + std::string(specifications[i].name) + "'.");
        }
    }
    return {};
}

std::optional<std::string_view> SegmentedStringView::single() const {
    if (!name) {
        return data.size() == 1 ? std::optional{data.front()} : std::nullopt;
    }
    auto it = begin();
    if (it == end()) {
        return std::nullopt;
    }
    auto const value = *it;
    if (++it != end()) {
        return std::nullopt;
    }
    return value;
}

//------------------------------------------
// Substring

std::string SegmentedStringView::substring(std::size_t const startIndex, std::size_t const count) const {
    auto const length = characterCount();
    if (count == 0 || startIndex >= length) {
        return "";
    }
    std::string result;
    auto const copyCount = std::min(count, length - startIndex);
    result.reserve(copyCount);
    auto it = SpanIterator{begin(), end()};
    for (std::size_t i = 0; i < startIndex; ++i) {
        ++it;
    }
    for (std::size_t i = 0; i < copyCount; ++i) {
        result += it.get();
        ++it;
    }
    return result;
}

//------------------------------------------
// Copy

void SegmentedStringView::copy(std::vector<std::string_view>& other) const {
    if (!name) {
        std::ranges::copy(data, std::back_inserter(other));
    } else {
        std::ranges::copy(*this, std::back_inserter(other));
    }
}

void SegmentedStringView::copySubspan(std::vector<std::string_view>& other, std::size_t const startIndex) const {
    subspan(startIndex).copy(other);
}

void SegmentedStringView::copySubspan(std::vector<std::string_view>& other, std::size_t const startIndex, std::size_t const count) const {
    subspan(startIndex, count).copy(other);
}

void SegmentedStringView::copy(std::vector<std::string>& other) const {
    for (auto const& arg : *this) {
        other.emplace_back(arg);
    }
}

void SegmentedStringView::copySubspan(std::vector<std::string>& other, std::size_t const startIndex) const {
    subspan(startIndex).copy(other);
}

void SegmentedStringView::copySubspan(std::vector<std::string>& other, std::size_t const startIndex, std::size_t const count) const {
    subspan(startIndex, count).copy(other);
}

//------------------------------------------
// Generate

namespace {
std::string recombineAny(FoundationalType const& args, std::size_t const startIndex, std::size_t const count) {
    if (startIndex >= args.size()) {
        return {};
    }
    // TODO: Consider restoring quotes around values containing whitespace.
    return args.subspan(startIndex, std::min(count, args.size() - startIndex))
        | std::views::join_with(' ')
        | std::ranges::to<std::string>();
}
} // namespace

std::string SegmentedStringView::recombine() const {
    if (!name) {
        return recombineAny(data, 0, data.size());
    }
    return *this
        | std::views::join_with(' ')
        | std::ranges::to<std::string>();
}

std::string SegmentedStringView::recombineSubspan(std::size_t const startIndex) const {
    if (!name) {
        return recombineAny(data, startIndex, data.size());
    }
    return startIndex >= size() ? std::string{} : subspan(startIndex).recombine();
}

std::string SegmentedStringView::recombineSubspan(std::size_t const startIndex, std::size_t const count) const {
    if (!name) {
        return recombineAny(data, startIndex, count);
    }
    auto const length = size();
    return startIndex >= length
        ? std::string{}
        : subspan(startIndex, std::min(count, length - startIndex)).recombine();
}

//------------------------------------------
// Compare

bool SegmentedStringView::beginsWith(char const c) const {
    if (empty()) {
        return false;
    }
    return front().starts_with(c);
}

bool SegmentedStringView::beginsWith(std::string_view const other) const {
    if (other.size() > characterCount()) {
        return false;
    }
    return compareUntilOneEnds(SpanIterator{begin(), end()}, StringViewIterator{other});
}

bool SegmentedStringView::beginsWith(SegmentedStringView const& other) const {
    if (other.characterCount() > characterCount()) {
        return false;
    }
    return compareUntilOneEnds(SpanIterator{begin(), end()}, SpanIterator{other.begin(), other.end()});
}

bool SegmentedStringView::endsWith(char const c) const {
    if (empty()) {
        return false;
    }
    return back().ends_with(c);
}

bool SegmentedStringView::endsWith(std::string_view const other) const {
    if (other.size() > characterCount()) {
        return false;
    }
    auto itSelf = SpanIterator{begin(), end()};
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
    auto itSelf = SpanIterator{begin(), end()};
    auto const itOther = SpanIterator{other.begin(), other.end()};

    auto const sizeDiff = characterCount() - other.characterCount();
    for (std::size_t i = 0; i < sizeDiff; ++i) {
        ++itSelf;
    }
    return isEqual(itOther, itSelf);
}

bool SegmentedStringView::contains(char const c) const {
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
    auto itSelf = SpanIterator{begin(), end()};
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
    auto itSelf = SpanIterator{begin(), end()};
    auto const itOther = SpanIterator{other.begin(), other.end()};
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
