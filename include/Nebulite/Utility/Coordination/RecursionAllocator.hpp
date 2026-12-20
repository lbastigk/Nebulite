#ifndef NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_HPP
#define NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_HPP

//------------------------------------------
// Includes

// Standard library
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <thread>

//------------------------------------------
// Concepts

template<typename F, typename T>
concept VoidFunctionOfT = requires(F f, T& t) {
    { f(t) } noexcept -> std::same_as<void>;
};

template<typename F, typename T, typename R>
concept FunctionOfTWithReturn = requires(F f, T& t) {
    { f(t) } -> std::same_as<R>;
};

//------------------------------------------
namespace Nebulite::Utility::Coordination {
/**
 * @class RecursionAllocator
 * @brief Intended to be used as a thread_local variable to allow recursion-safe access to a resource.
 * @details Solves the constant resource allocation issue.
 * @tparam T The type of the resource to use
 * @tparam UsageReturn The return type of the usage function.
 * @tparam AllocatedRecursionDepth The maximum depth without temporary resource allocation
 */
template <typename T, typename UsageReturn, std::size_t AllocatedRecursionDepth = 16>
class RecursionAllocator {
    // A vector resize would invalidate the resource, so we use a fixed size array
    std::array<T, AllocatedRecursionDepth> resourceStack{};

    // Current depth
    std::size_t recursionDepth = 0;

    struct DepthGuard {
        std::size_t& depth;

        explicit DepthGuard(std::size_t& value) noexcept : depth(value) { ++depth; }
        ~DepthGuard() { --depth; }
        DepthGuard(DepthGuard const&) = delete;
        DepthGuard& operator=(DepthGuard const&) = delete;
        DepthGuard(DepthGuard&&) = delete;
        DepthGuard& operator=(DepthGuard&&) = delete;
    };

    // The thread ID of the thread that constructed this object
    // Used for assertions
    std::thread::id const constructionThreadId = std::this_thread::get_id();

public:
    RecursionAllocator() = default;
    ~RecursionAllocator() = default;

    RecursionAllocator(RecursionAllocator const&) = delete;
    RecursionAllocator& operator=(RecursionAllocator const&) = delete;
    RecursionAllocator(RecursionAllocator&&) = delete;
    RecursionAllocator& operator=(RecursionAllocator&&) = delete;

    /**
     * @brief Use the resource in a recursion-safe manner.
     * @details The resource is prepared before use; recursion depth is restored even if f throws.
     * @tparam PrepareF The type of the function to prepare the resource. Function signature: void(T&)
     * @tparam F The type of the function to use the resource. Function signature: UsageReturn(T&)
     * @param prepare The function to prepare the resource before use.
     * @param f The function to use the resource
     * @return The return value of the function f.
     * @throws Any exception from resource construction or f, without changing its type.
     */
    template<VoidFunctionOfT<T> PrepareF, FunctionOfTWithReturn<T, UsageReturn> F>
    UsageReturn use(PrepareF&& prepare, F&& f) requires (!std::is_void_v<UsageReturn>);

    /**
     * @brief Use the resource in a recursion-safe manner.
     * @details The resource is prepared before use; recursion depth is restored even if f throws.
     * @tparam PrepareF The type of the function to prepare the resource. Function signature: void(T&)
     * @tparam F The type of the function to use the resource. Function signature: UsageReturn(T&)
     * @param prepare The function to prepare the resource before use.
     * @param f The function to use the resource
     * @throws Any exception from resource construction or f, without changing its type.
     */
    template<VoidFunctionOfT<T> PrepareF, FunctionOfTWithReturn<T, UsageReturn> F>
    void use(PrepareF&& prepare, F&& f) requires (std::is_void_v<UsageReturn>);
};
} // namespace Nebulite::Utility::Coordination
#include "Nebulite/Utility/Coordination/RecursionAllocator.tpp" // NOLINT(misc-include-cleaner)
#endif // NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_HPP
