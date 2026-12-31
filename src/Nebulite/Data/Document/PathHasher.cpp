//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// Nebulite
#include "Nebulite/Data/Document/PathHasher.hpp"

//------------------------------------------
namespace Nebulite::Data {

std::string PathHasher::hash(std::string_view path) {
    auto signature = tryHash(path);
    if (!signature) {
        throw std::invalid_argument("Invalid dot/bracket path passed to PathHasher: " + std::string(path));
    }
    return std::move(*signature);
}

std::optional<std::string> PathHasher::tryHash(std::string_view path) {
    auto constexpr alphabet = std::string_view{"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"};
    auto constexpr indexModulo = alphabet.size() * alphabet.size();
    std::string signature;
    signature.reserve(path.size());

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
            signature += alphabet[index / alphabet.size()];
            signature += alphabet[index % alphabet.size()];
            signature += '~';
            path.remove_prefix(close + 1);
            continue;
        }
        if (path.front() == ']') {
            return std::nullopt;
        }

        auto const end = path.find_first_of(".[]");
        auto const member = path.substr(0, end);
        signature += member.front();
        signature += member.back();
        signature += alphabet[member.size() % alphabet.size()];
        path.remove_prefix(member.size());
    }
    return signature;
}

} // namespace Nebulite::Data
