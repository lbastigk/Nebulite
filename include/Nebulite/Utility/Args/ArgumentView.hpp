#ifndef NEBULITE_UTILITY_ARGS_ARGUMENTVIEW_HPP
#define NEBULITE_UTILITY_ARGS_ARGUMENTVIEW_HPP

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

//------------------------------------------
namespace Nebulite::Utility::Args {
/**
 * @class ArgumentView
 * @brief Non-owning view of all values belonging to one argument name.
 * @details A "--name" token selects a name; "--" selects the anonymous name.
 *          Values before the first name are anonymous. Repeated groups are combined
 *          in input order without copying tokens. The source token storage and strings
 *          must outlive the view and its iterators.
 */
class ArgumentView : public std::ranges::view_base {
    std::span<std::string_view const> data;
    std::string_view name;

public:
    /**
     * @class Iterator
     * @brief Forward iterator tracking the active argument name independently.
     */
    class Iterator {
        std::span<std::string_view const> data;
        std::string_view name;
        std::string_view activeName;
        std::size_t index = 0;

        friend class ArgumentView;

        Iterator(std::span<std::string_view const> args, std::string_view argumentName, std::size_t startIndex);
        void seek();

    public:
        using iterator_concept = std::forward_iterator_tag;
        using iterator_category = std::forward_iterator_tag;
        using value_type = std::string_view;
        using difference_type = std::ptrdiff_t;
        using reference = std::string_view const&;

        Iterator() = default;
        [[nodiscard]] reference operator*() const;
        Iterator& operator++();
        Iterator operator++(int);
        [[nodiscard]] bool operator==(Iterator const& other) const;
    };

    ArgumentView() = default;

    /**
     * @brief Selects values using an argument name without its "--" prefix.
     * @param args Argument tokens, excluding any command token.
     * @param argumentName Name to select, or an empty name for anonymous values; its storage must outlive the view.
     */
    ArgumentView(std::span<std::string_view const> args, std::string_view argumentName);

    [[nodiscard]] Iterator begin() const;
    [[nodiscard]] Iterator end() const;
    [[nodiscard]] bool empty() const;

    /**
     * @brief Counts matching values by traversing the view.
     */
    [[nodiscard]] std::size_t size() const;

    /**
     * @brief Returns the value only when exactly one value is present, including an empty string.
     */
    [[nodiscard]] std::optional<std::string_view> single() const;

    /**
     * @brief Joins values into an owning string with one space between tokens, without restoring quotes.
     */
    [[nodiscard]] std::string recombine() const;
};
} // namespace Nebulite::Utility::Args

template<>
inline constexpr bool std::ranges::enable_borrowed_range<Nebulite::Utility::Args::ArgumentView> = true;

template<>
inline constexpr bool std::ranges::disable_sized_range<Nebulite::Utility::Args::ArgumentView> = true;

#endif // NEBULITE_UTILITY_ARGS_ARGUMENTVIEW_HPP
