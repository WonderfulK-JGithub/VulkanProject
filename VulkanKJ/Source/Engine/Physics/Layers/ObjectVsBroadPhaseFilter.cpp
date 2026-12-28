#include "ObjectVsBroadPhaseFilter.h"

#include <array>

namespace Wonder
{
    bool ObjectVsBroadPhaseFilter::ShouldCollide([[maybe_unused]]JPH::ObjectLayer inLayer1, [[maybe_unused]]JPH::BroadPhaseLayer inLayer2) const
    {
        //return Wonder::EngineLayers::AccessIsMovable()[inLayer1] ? true : (inLayer2 == BroadPhaseLayers::MOVING);
        return inLayer1 == Layers::MOVING || (inLayer2 == BroadPhaseLayers::MOVING);

        /*switch (inLayer1)
        {
            case Layers::NON_MOVING:
                return inLayer2 == BroadPhaseLayers::MOVING;
            case Layers::MOVING:
                return true;
            default: JPH_ASSERT(false);
                return false;
        }*/

        
    }
}
