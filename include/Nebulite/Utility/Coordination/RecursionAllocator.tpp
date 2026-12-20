// IWYU pragma: private, include "Nebulite/Utility/Coordination/RecursionAllocator.hpp"
#ifndef NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_TPP
#define NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_TPP

//------------------------------------------
// Includes

// Standard library
#include <cassert>
#include <cstddef>
#include <functional>
#include <thread>
#include <utility>

//------------------------------------------
// Conditional include

#ifndef NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_HPP
#include "Nebulite/Utility/Coordination/RecursionAllocator.hpp"
#endif // NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_HPP

//------------------------------------------
namespace Nebulite::Utility::Coordination {

template<typename T, typename UsageReturn, std::size_t AllocatedRecursionDepth>
template<VoidFunctionOfT<T> PrepareF, FunctionOfTWithReturn<T, UsageReturn> F>
UsageReturn RecursionAllocator<T, UsageReturn, AllocatedRecursionDepth>::use(PrepareF&& prepare, F&& f) requires (!std::is_void_v<UsageReturn>){
    assert(
        std::this_thread::get_id() == constructionThreadId &&
        "RecursionAllocator must be used in the same thread it was constructed in! "
        "Did you forget to make the variable thread_local?"
    );
    DepthGuard const guard(recursionDepth); // NOLINT
    if (resourceStack.size() <= recursionDepth - 1) {
        // Fallback to manual allocation
        auto resource = T();
        std::invoke(std::forward<PrepareF>(prepare), resource);
        return std::invoke(std::forward<F>(f), resource);
    }
    auto& resource = resourceStack[recursionDepth - 1];
    std::invoke(std::forward<PrepareF>(prepare), resource);
    return std::invoke(std::forward<F>(f), resource);
}

template<typename T, typename UsageReturn, std::size_t AllocatedRecursionDepth>
template<VoidFunctionOfT<T> PrepareF, FunctionOfTWithReturn<T, UsageReturn> F>
void RecursionAllocator<T, UsageReturn, AllocatedRecursionDepth>::use(PrepareF&& prepare, F&& f) requires (std::is_void_v<UsageReturn>) {
    assert(
        std::this_thread::get_id() == constructionThreadId &&
        "RecursionAllocator must be used in the same thread it was constructed in! "
        "Did you forget to make the variable thread_local?"
    );
    DepthGuard const guard(recursionDepth); // NOLINT
    if (resourceStack.size() <= recursionDepth - 1) {
        // Fallback to manual allocation
        auto resource = T();
        std::invoke(std::forward<PrepareF>(prepare), resource);
        std::invoke(std::forward<F>(f), resource);
        return;
    }
    auto& resource = resourceStack[recursionDepth - 1];
    std::invoke(std::forward<PrepareF>(prepare), resource);
    std::invoke(std::forward<F>(f), resource);
}

} // namespace Nebulite::Utility::Coordination
#endif // NEBULITE_UTILITY_COORDINATION_RECURSIONSECURE_TPP
