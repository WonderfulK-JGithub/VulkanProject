#pragma once
#include "ObjectLayerPairFilter.h"
#include "ECS/Defines.h"
#include "Jolt/Physics/Body/BodyFilter.h"
#include "Jolt/Physics/Body/BodyID.h"

namespace Wonder
{
    class ObjectLayerMaskFilter final : public JPH::ObjectLayerFilter
    {
    public:
        ObjectLayerMaskFilter(uint32_t aLayerMask);
        bool ShouldCollide(JPH::ObjectLayer inObject1) const override;
    private:
        uint32_t myLayerMask{};
    };

    class EntityFiler final : public JPH::BodyFilter
    {
    public:
        EntityFiler(ECS::EntityID aIgnoredEntity);
        bool ShouldCollide([[maybe_unused]] const JPH::BodyID& inBodyID) const override;

    private:
        ECS::EntityID myIgnoredEntity;
    };
}
