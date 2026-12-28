#pragma once
#include "LayersCommon.h"

namespace Wonder
{
    class ObjectVsBroadPhaseFilter : public JPH::ObjectVsBroadPhaseLayerFilter
    {
    public:
        virtual bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override;
    };
}
