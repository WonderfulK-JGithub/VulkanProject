#pragma once
#include "LayersCommon.h"

namespace Wonder
{
    class BroadPhaseLayerInterface : public JPH::BroadPhaseLayerInterface
    {
    public:
        BroadPhaseLayerInterface();

    public:
        virtual uint32_t GetNumBroadPhaseLayers() const override;

        virtual JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override;

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
        virtual const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override;
#endif 
    };
}

