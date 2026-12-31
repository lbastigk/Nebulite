#ifndef NEBULITE_DATA_DOCUMENT_PATHHASHER_HPP
#define NEBULITE_DATA_DOCUMENT_PATHHASHER_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

//------------------------------------------
namespace Nebulite::Data {

/**
 * @class PathHasher
 * @brief Encodes JSON paths as fixed-width, prefix-compatible signatures.
 * @details Signatures are conservative filters, not unique identifiers: matching signatures
 *          still require verification against the original paths. Member names are processed
 *          as bytes, so signatures may contain non-printable bytes.
 */
class PathHasher {
  public:
    static auto constexpr nodeSize = std::size_t{3};

    /**
     * @brief Encodes each member or array index into three bytes.
     * @details Members use their first byte, last byte, and base-62 byte length modulo 62.
     *          Array indices use two base-62 digits modulo 3844 followed by '~'.
     *          The alphabet is 0-9, a-z, A-Z. Dot separators are skipped, and an empty path
     *          represents the root with an empty signature. Indices must be nonempty unsigned
     *          decimal strings; their encoding does not overflow for arbitrarily long indices.
     *          This function does not select the parent path or validate transformation syntax.
     * @param path The dot/bracket notation path to encode.
     * @return The owning signature, with one fixed-width slot per path node.
     * @throws std::invalid_argument if brackets are unmatched or an array index is invalid.
     */
    [[nodiscard]] static std::string hash(std::string_view path);

    /**
     * @brief Attempts to encode a path without throwing for malformed path syntax.
     * @details An unavailable signature means that callers must use the original path check,
     *          not reject the path. Allocation failures are still propagated.
     * @param path The dot/bracket notation path to encode.
     * @return The signature, or std::nullopt for unmatched brackets or non-decimal array indices.
     */
    [[nodiscard]] static std::optional<std::string> tryHash(std::string_view path);
};

} // namespace Nebulite::Data
#endif // NEBULITE_DATA_DOCUMENT_PATHHASHER_HPP
