#ifndef NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_HPP
#define NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <expected>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Nebulite
#include "Nebulite/Data/OptionalFixedString.hpp"
#include "Nebulite/Utility/Args/StringIterators.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"

//------------------------------------------
namespace Nebulite::Utility::Args {
/**
 * @brief The underlying type of the Nebulite Argument abstraction.
 */
using FoundationalType = std::span<std::string_view const>;

/**
 * @class SegmentedStringView
 * @brief Provides basic string functionality for a split string
 * @details The comparison functions offer a more complex functionality, as they ignore
 *          any quotes marks and just compare the content;
 *          `My name is "Bjarne Stroustrup"` is equal to `My name is Bjarne Stroustrup`
 *          Named selections combine repeated groups; anonymous selections include leading values
 *          and values following bare "--". All operations use the selected tokens.
 *          Source token storage and strings must outlive the view and its iterators.
 * @todo Using this class in any FuncTree related parsing could be more powerful, as we avoid recombining
 *       for simple string comparison checks.
 */
class SegmentedStringView : public std::ranges::view_base {
    FoundationalType data;
    std::optional<std::string_view> name;
    bool startsSelected = false;
    mutable std::optional<std::size_t> charCount;

    SegmentedStringView(FoundationalType args, std::optional<std::string_view> argumentName, bool startsInSelectedGroup);

public:
    /**
     * @class Iterator
     * @brief Forward iterator over raw tokens or all values matching a selected argument name.
     * @details Each iterator maintains its own active-name state.
     */
    class Iterator {
        FoundationalType::iterator it;
        FoundationalType::iterator last;
        std::optional<std::string_view> name;
        std::string_view activeName;

        friend class SegmentedStringView;
        Iterator(FoundationalType args, std::optional<std::string_view> argumentName, bool startsInSelectedGroup, bool atEnd);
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

    SegmentedStringView();

    // TODO: remove, only construct from string_view via algorithm defined in StringHandler::parseQuotedArguments
    //       but then we would need an external allocator like a vector of string_views!
    //       Inside FuncTree::parse, we could create the allocator and then pass the SegmentedStringView by const reference.
    explicit SegmentedStringView(FoundationalType args);

    template <typename Data, typename Size>
    explicit SegmentedStringView(Data d, Size s) : data(FoundationalType{d,s}){}

    explicit SegmentedStringView(std::vector<std::string_view> const& argsData) : data(argsData.data(), argsData.size()) {}

    ~SegmentedStringView() = default;

    SegmentedStringView(SegmentedStringView const& other) = default;
    SegmentedStringView(SegmentedStringView&& other) = default;
    SegmentedStringView& operator=(SegmentedStringView const& other) = default;
    SegmentedStringView& operator=(SegmentedStringView&& other) = default;

    //------------------------------------------
    // Operators

    bool operator==(SegmentedStringView const& other) const;
    bool operator!=(SegmentedStringView const& other) const;

    bool operator==(std::string_view other) const; // Passing a string_view with quotes will return false. Consider turning into a SegmentedStringView first!
    bool operator!=(std::string_view other) const; // Passing a string_view with quotes will return false. Consider turning into a SegmentedStringView first!

    [[nodiscard]] std::string_view operator[](std::size_t index) const ;

    //------------------------------------------
    // Range

    [[nodiscard]] std::string_view const& at(std::size_t index) const ;

    [[nodiscard]] Iterator begin() const ;

    [[nodiscard]] Iterator end() const ;

    [[nodiscard]] std::string_view const& front() const ;

    [[nodiscard]] std::string_view const& back() const ;

    //------------------------------------------
    // Size

    [[nodiscard]] bool empty() const ;

    /**
     * @brief Returns the token count in constant time for raw views, by traversal for named selections.
     */
    [[nodiscard]] std::size_t size() const ;

    [[nodiscard]] std::size_t characterCount() const ;

    //------------------------------------------
    // Span

    /**
     * @brief Slices logical tokens, preserving any name selection.
     */
    [[nodiscard]] SegmentedStringView subspan(std::size_t index) const ;
    [[nodiscard]] SegmentedStringView subspan(std::size_t startIndex, std::size_t count) const ;

    //------------------------------------------
    // Argument handling

    /**
     * @struct NamedArgument
     * @brief Specifies an accepted named argument and its presence/value requirements.
     */
    struct NamedArgument {
        /**
         * @brief Whether the argument must be present.
         */
        enum class Requirement : bool {
            optional = false,
            required = true,
        };

        std::string_view name;
        Requirement requirement = Requirement::required;
        bool allowEmpty = false;
    };

    /**
     * @brief Validates single-value named arguments against the given specifications.
     * @details Validate only argument tokens, excluding the command token, for example
     *          args.subspan(1).validateNamedArguments(specifications).
     *          Arguments may appear in any order, but unknown names, duplicates and
     *          positional tokens are rejected. Every present name requires one value token.
     *          Values starting with "--" are treated as names, not values.
     * @param specifications Unique accepted names starting with "--", with at least one following character.
     * @return Success without a value when all requirements are met, or an error diagnostic on failure.
     */
    [[nodiscard]] std::expected<void, std::string> validateNamedArguments(std::span<NamedArgument const> specifications) const;

    template<typename T>
    std::optional<T> tryGetAs(std::size_t const index) const {
        if (index >= size()) {
            return std::nullopt;
        }
        return Convert::Cast::String::to<T>((*this)[index]);
    }

    /**
     * @brief Returns all values belonging to the given name across repeated argument groups.
     * @details Use args.subspan(1) to exclude a FuncTree command token before selecting anonymous values.
     *          Bare "--" resets the active name to anonymous; later named groups are still recognized.
     *          Already selected values have no name markers: anonymous selection preserves them,
     *          while a further named selection is empty.
     * @tparam Name Argument name starting with "--". Omit it, or use "--", to select anonymous values.
     * @return A non-owning view of zero, one or multiple matching values.
     */
    template<Data::OptionalFixedString Name = Data::FixedStringState::noFixedStringProvided>
    [[nodiscard]] SegmentedStringView getNamedArgument() const {
        static_assert(!Name.requiresExternalValue(), "External argument names are not supported");
        std::string_view argumentName;
        if constexpr (Name.hasValue()) {
            static_assert(Name.startsWith("--"), "Name must start with \"--\"");
            argumentName = Name.view().substr(2);
        }
        if (name) {
            return argumentName.empty() ? *this : SegmentedStringView{};
        }
        return {data, argumentName, false};
    }

    /**
     * @brief Returns the value only when exactly one token is present, including an empty string.
     */
    [[nodiscard]] std::optional<std::string_view> single() const;

    //------------------------------------------
    // Substring

    std::string substring(std::size_t startIndex, std::size_t count) const ;

    //------------------------------------------
    // Copy

    void copy(std::vector<std::string_view>& other) const ;
    void copySubspan(std::vector<std::string_view>& other, std::size_t startIndex) const ;
    void copySubspan(std::vector<std::string_view>& other, std::size_t startIndex, std::size_t count) const ;

    void copy(std::vector<std::string>& other) const ;
    void copySubspan(std::vector<std::string>& other, std::size_t startIndex) const ;
    void copySubspan(std::vector<std::string>& other, std::size_t startIndex, std::size_t count) const ;

    //------------------------------------------
    // Generate

    [[nodiscard]] std::string recombine() const ;
    [[nodiscard]] std::string recombineSubspan(std::size_t startIndex) const ;
    [[nodiscard]] std::string recombineSubspan(std::size_t startIndex, std::size_t count) const ;

    //------------------------------------------
    // Compare

    bool beginsWith(char c) const ;
    bool beginsWith(std::string_view other) const;
    bool beginsWith(SegmentedStringView const& other) const;

    bool endsWith(char c) const ;
    bool endsWith(std::string_view other) const;
    bool endsWith(SegmentedStringView const& other) const;

    bool contains(char c) const;
    bool contains(std::string_view other) const;
    bool contains(SegmentedStringView const& other) const;

    //------------------------------------------
    // Iterate

    template<typename F>
    void forEachCharacter(F&& f) const { // NOLINT(cppcoreguidelines-missing-std-forward): The callback is invoked repeatedly.
        static_assert(std::is_invocable_v<F&, char>);
        auto it = SpanIterator{begin(), end()};
        while (!it.endReached()) {
            std::invoke(f, it.get());
            ++it;
        }
    }

    template<typename F>
    bool checkEachCharacter(F&& f) const { // NOLINT(cppcoreguidelines-missing-std-forward): The callback is invoked repeatedly.
        static_assert(std::is_invocable_v<F, char>);
        auto it = SpanIterator{begin(), end()};
        while (!it.endReached()) {
            if (std::invoke(f, it.get())) {
                return true;
            }
            ++it;
        }
        return false;
    }
};

} // namespace Nebulite::Utility::Args

template<>
inline bool constexpr std::ranges::enable_borrowed_range<Nebulite::Utility::Args::SegmentedStringView> = true;

template<>
inline bool constexpr std::ranges::disable_sized_range<Nebulite::Utility::Args::SegmentedStringView> = true;

#endif // NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_HPP
