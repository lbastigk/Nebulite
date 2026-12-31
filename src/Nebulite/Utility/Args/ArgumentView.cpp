//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>

// Nebulite
#include "Nebulite/Utility/Args/ArgumentView.hpp"

//------------------------------------------
namespace Nebulite::Utility::Args {

ArgumentView::Iterator::Iterator(std::span<std::string_view const> const args, std::string_view const argumentName, std::size_t const startIndex)
    : data(args), name(argumentName), index(startIndex) {
    seek();
}

void ArgumentView::Iterator::seek() {
    while (index < data.size()) {
        if (data[index].starts_with("--")) {
            activeName = data[index].substr(2);
        } else if (activeName == name) {
            return;
        }
        ++index;
    }
}

ArgumentView::Iterator::reference ArgumentView::Iterator::operator*() const {
    return data[index];
}

ArgumentView::Iterator& ArgumentView::Iterator::operator++() {
    ++index;
    seek();
    return *this;
}

ArgumentView::Iterator ArgumentView::Iterator::operator++(int) {
    auto previous = *this;
    ++*this;
    return previous;
}

bool ArgumentView::Iterator::operator==(Iterator const& other) const {
    return data.data() == other.data.data()
        && data.size() == other.data.size()
        && name == other.name
        && index == other.index;
}

ArgumentView::ArgumentView(std::span<std::string_view const> const args, std::string_view const argumentName)
    : data(args), name(argumentName) {}

ArgumentView::Iterator ArgumentView::begin() const {
    return {data, name, 0};
}

ArgumentView::Iterator ArgumentView::end() const {
    return {data, name, data.size()};
}

bool ArgumentView::empty() const {
    return begin() == end();
}

std::size_t ArgumentView::size() const {
    return static_cast<std::size_t>(std::ranges::distance(begin(), end()));
}

std::optional<std::string_view> ArgumentView::single() const {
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

std::string ArgumentView::recombine() const {
    return *this
        | std::views::join_with(' ')
        | std::ranges::to<std::string>();
}

} // namespace Nebulite::Utility::Args
