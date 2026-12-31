#include "ObjectLayerPairFilter.h"

#include <iostream>

#include "PhysicsLayers.h"

namespace Wonder
{
    bool ObjectLayerPairFilter::ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const
    {
	    bool result = PhysicsLayers::DoLayersCollide(inObject1, inObject2);
	    
    	return result;
        //
        // switch (inObject1)
        // {
        //     case Layers::NON_MOVING:
        //         return inObject2 == Layers::MOVING; // Non moving only collides with moving
        //     case Layers::MOVING:
        //         return true; // Moving collides with everything
        //     default: JPH_ASSERT(false);
        //         return false;
        // }
    }
}
