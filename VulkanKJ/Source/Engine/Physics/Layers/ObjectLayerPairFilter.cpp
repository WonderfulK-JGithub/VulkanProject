#include "ObjectLayerPairFilter.h"

#include <iostream>

namespace Wonder
{
    bool ObjectLayerPairFilter::ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const
    {
	    // [[maybe_unused]] bool result = Goose::EngineLayers::AccessCollisionMask()[Goose::EngineLayers::GetCollisionBitIndex(inObject1, inObject2)];
	    //
    	// return result;

        switch (inObject1)
        {
            case Layers::NON_MOVING:
                return inObject2 == Layers::MOVING; // Non moving only collides with moving
            case Layers::MOVING:
                return true; // Moving collides with everything
            default: JPH_ASSERT(false);
                return false;
        }
    }
}
