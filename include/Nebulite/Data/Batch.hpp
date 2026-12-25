#ifndef NEBULITE_DATA_BATCH_HPP
#define NEBULITE_DATA_BATCH_HPP

//------------------------------------------
// Includes

// Standard library
#include <cstdint> // NOLINT
#include <memory>
#include <vector>

//------------------------------------------
// Nebulite
#include "Nebulite/Core/RenderObject.hpp"

//------------------------------------------
namespace Nebulite::Data {
/**
 * @struct Nebulite::Data::Batch
 * @brief Represents a batch of RenderObject instances in a given tile.
 *        `Batch -> vector<unique_ptr<RenderObject>>`
 *        Used for threading and parallel processing of render objects.
 *        Basically a custom std::vector wrapper for easier cost management.
 */
struct Batch {
    // Collection of RenderObjects
    std::vector<std::unique_ptr<Core::RenderObject>> objects;

    // Full estimated cost of the batch
    std::uint64_t estimatedCost = 0;

    void updateCost();

    /**
     * @brief Pops the last RenderObject from the batch.
     * @return Ownership of the popped RenderObject, or nullptr if batch is already empty.
     */
    std::unique_ptr<Core::RenderObject> pop();

    /**
     * @brief Pushes a RenderObject into the batch.
     * @param obj Ownership of the RenderObject to push.
     */
    void push(std::unique_ptr<Core::RenderObject> obj);

    /**
     * @brief Removes a RenderObject from the batch.
     * @param obj Pointer to the RenderObject to remove.
     * @return Ownership of the removed object, or nullptr if it was not found.
     */
    std::unique_ptr<Core::RenderObject> removeObject(Core::RenderObject* obj);
};

} // namespace Nebulite::Data
#endif // NEBULITE_DATA_BATCH_HPP
