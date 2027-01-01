//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Data/Document/PathHasher.hpp"

//------------------------------------------
namespace Nebulite::Data::PathHasher {

namespace {
void appendNode(std::string& signature, std::string_view const remaining, std::array<char, nodeSize> const& node) {
    if (signature.size() + node.size() > signature.capacity()) {
        auto const remainingNodes = remaining.empty() ? 0UZ : 1UZ + static_cast<std::size_t>(
            std::ranges::count_if(remaining, [](char const value) {
                return value == '.' || value == '[';
            })
        );
        signature.reserve(signature.size() + node.size() + remainingNodes * nodeSize);
    }
    signature.append(node.data(), node.size());
}
} // namespace

std::string hash(std::string_view path) {
    auto signature = tryHash(path);
    if (!signature) {
        throw std::invalid_argument("Invalid dot/bracket path passed to PathHasher: " + std::string(path));
    }
    return std::move(*signature);
}

std::optional<std::string> tryHash(std::string_view path) {
    auto constexpr alphabet = std::string_view{"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"};
    auto constexpr indexModulo = alphabet.size() * alphabet.size();
    std::string signature;

    while (!path.empty()) {
        if (path.front() == '.') {
            path.remove_prefix(1);
            continue;
        }
        if (path.front() == '[') {
            auto const close = path.find(']');
            if (close == std::string_view::npos || close == 1) {
                return std::nullopt;
            }
            std::size_t index = 0;
            for (char const digit : path.substr(1, close - 1)) {
                if (digit < '0' || digit > '9') {
                    return std::nullopt;
                }
                index = (index * 10 + static_cast<std::size_t>(digit - '0')) % indexModulo;
            }
            path.remove_prefix(close + 1);
            appendNode(signature, path, {alphabet[index / alphabet.size()], alphabet[index % alphabet.size()], '~'});
            continue;
        }
        if (path.front() == ']') {
            return std::nullopt;
        }

        auto const end = path.find_first_of(".[]");
        auto const member = path.substr(0, end);
        path.remove_prefix(member.size());
        appendNode(signature, path, {member.front(), member.back(), alphabet[member.size() % alphabet.size()]});
    }
    return signature;
}

} // namespace Nebulite::Data::PathHasher
