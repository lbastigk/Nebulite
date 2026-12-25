//------------------------------------------
// Includes

// Standard library
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

// Nebulite
#include "Nebulite/Core/RenderObject.hpp"
#include "Nebulite/Data/Batch.hpp"

//------------------------------------------
namespace Nebulite::Data {

void Batch::updateCost(){
    estimatedCost = 0;
    for (auto const& obj : objects) {
        estimatedCost += obj->estimateComputationalCost();
    }
}

std::unique_ptr<Core::RenderObject> Batch::pop() {
    if (objects.empty()) return nullptr;

    auto obj = std::move(objects.back());
    objects.pop_back(); // Remove from vector
    updateCost();
    return obj;
}

void Batch::push(std::unique_ptr<Core::RenderObject> obj) {
    auto const cost = obj->estimateComputationalCost();
    objects.push_back(std::move(obj));
    estimatedCost += cost;
}

std::unique_ptr<Core::RenderObject> Batch::removeObject(Core::RenderObject* obj) {
    if (auto const it = std::ranges::find(objects, obj, &std::unique_ptr<Core::RenderObject>::get); it != objects.end()) {
        estimatedCost -= obj->estimateComputationalCost();
        auto removed = std::move(*it);
        objects.erase(it);
        return removed;
    }
    return nullptr;
}

} // namespace Nebulite::Data
