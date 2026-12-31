#include "ObjectVsBroadPhaseFilter.h"

#include <array>

#include "PhysicsLayers.h"

namespace Wonder
{
    bool ObjectVsBroadPhaseFilter::ShouldCollide([[maybe_unused]]JPH::ObjectLayer inLayer1, [[maybe_unused]]JPH::BroadPhaseLayer inLayer2) const
    {
        return PhysicsLayers::IsLayerStatic(inLayer1) ? (inLayer2 == BroadPhaseLayers::MOVING) : true;
        // return inLayer1 == Layers::MOVING || (inLayer2 == BroadPhaseLayers::MOVING);
    }
}
