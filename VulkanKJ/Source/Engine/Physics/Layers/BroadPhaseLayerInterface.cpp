#include "BroadPhaseLayerInterface.h"

#include <array>

namespace Wonder
{
    BroadPhaseLayerInterface::BroadPhaseLayerInterface()
    {
        // Create a mapping table from object to broad phase layer
        // NOT
    }

    uint32_t BroadPhaseLayerInterface::GetNumBroadPhaseLayers() const
    {
        return BroadPhaseLayers::NUM_LAYERS;
    }

    JPH::BroadPhaseLayer BroadPhaseLayerInterface::GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const
    {
        return inLayer == Layers::MOVING ? BroadPhaseLayers::MOVING : BroadPhaseLayers::NON_MOVING;
        //return Goose::EngineLayers::AccessIsMovable()[inLayer] ? BroadPhaseLayers::MOVING : BroadPhaseLayers::NON_MOVING;
    }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* BroadPhaseLayerInterface::GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const
    {
        switch (static_cast<JPH::BroadPhaseLayer::Type>(inLayer))
        {
            case static_cast<JPH::BroadPhaseLayer::Type>(BroadPhaseLayers::NON_MOVING):	return "NON_MOVING";
            case static_cast<JPH::BroadPhaseLayer::Type>(BroadPhaseLayers::MOVING):		return "MOVING";
            default:													JPH_ASSERT(false); return "INVALID";
        }
    }
#endif
}
