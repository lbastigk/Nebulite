#ifndef NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_HPP
#define NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstddef>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Nebulite
#include "Nebulite/Data/OptionalFixedString.hpp"
#include "Nebulite/Utility/Args/ArgumentView.hpp"
#include "Nebulite/Utility/Args/StringIterators.hpp"
#include "Nebulite/Utility/Convert/Cast.hpp"
#include "Nebulite/Utility/Coordination/LazyInit.hpp"

//------------------------------------------
namespace Nebulite::Utility::Args {
/**
 * @brief The underlying type of the Nebulite Argument abstraction.
 */
using FoundationalType = std::span<std::string_view const>;

/**
 * @brief Helper wrapper for LazyInit of CharacterCount
 * @details Instead of expanding LazyInit with get()-overloads that accept lambdas for custom initialization,
 *          We just use a wrapper type with constructors.
 */
struct CharacterCount {
    std::size_t count;

    /**
     * @brief Gets size from the given foundational arguments
     * @param args The arguments
     */
    explicit CharacterCount(FoundationalType args);

    /**
     * @brief Forces a character count
     * @param c The count to set
     */
    explicit CharacterCount(std::size_t c);
};

class ArgsTransitionCompatibilityLayer;

/**
 * @class SegmentedStringView
 * @brief Provides basic string functionality for a split string
 * @details The comparison functions offer a more complex functionality, as they ignore
 *          any quotes marks and just compare the content;
 *          `My name is "Bjarne Stroustrup"` is equal to `My name is Bjarne Stroustrup`
 * @todo Using this class in any FuncTree related parsing could be more powerful, as we avoid recombining
 *       for simple string comparison checks.
 */
class SegmentedStringView {
    FoundationalType data;

    mutable Coordination::LazyInitOptional<CharacterCount, FoundationalType> charCount;

    friend class ArgsTransitionCompatibilityLayer;

public:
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

    [[nodiscard]] decltype(data.at(0)) at(std::size_t index) const ;

    [[nodiscard]] decltype(data.begin()) begin() const ;

    [[nodiscard]] decltype(data.end()) end() const ;

    [[nodiscard]] decltype(data.front()) front() const ;

    [[nodiscard]] decltype(data.back()) back() const ;

    //------------------------------------------
    // Size

    [[nodiscard]] bool empty() const ;

    [[nodiscard]] std::size_t size() const ;

    [[nodiscard]] std::size_t characterCount() const ;

    //------------------------------------------
    // Span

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
        return Convert::Cast::String::to<T>(data[index]);
    }

    /**
     * @brief Returns all values belonging to the given name across repeated argument groups.
     * @details Use args.subspan(1) to exclude a FuncTree command token before selecting anonymous values.
     *          Bare "--" resets the active name to anonymous; later named groups are still recognized.
     * @tparam Name Argument name starting with "--". Omit it, or use "--", to select anonymous values.
     * @return A non-owning view of zero, one or multiple matching values.
     */
    template<Data::OptionalFixedString Name = Data::FixedStringState::noFixedStringProvided>
    [[nodiscard]] ArgumentView getNamedArgument() const {
        static_assert(!Name.requiresExternalValue(), "External argument names are not supported");
        if constexpr (Name.hasValue()) {
            static_assert(Name.startsWith("--"), "Name must start with \"--\"");
            return {data, Name.view().substr(2)};
        } else {
            return {data, {}};
        }
    }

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
    void forEachCharacter(F&& f) const {
        static_assert(std::is_invocable_v<F, char>);
        auto it = SpanIterator{data};
        while (!it.endReached()) {
            std::invoke(std::forward<F>(f), it.get());
            ++it;
        }
    }

    template<typename F>
    bool checkEachCharacter(F&& f) const { // NOLINT
        static_assert(std::is_invocable_v<F, char>);
        auto it = SpanIterator{data};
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

#endif // NEBULITE_UTILITY_ARGS_SEGMENTEDSTRINGVIEW_HPP
