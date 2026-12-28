#pragma once
#include <Jolt/Jolt.h>

#include "ECS/Components/Physics/SphereColliderComponent.h"
#include "Jolt/Physics/Collision/Shape/Shape.h"

namespace PhysicsWorld
{
    void Initialize();
    void RegisterNewPhysicsEntities();

    namespace Internal
    {
        JPH::ShapeRefC CreateShapeOfCollider(const SphereColliderComponent& aSphereCollider);
        JPH::Body* CreateStaticBody(const Goose::TransformComponent& aTransform,const JPH::ShapeRefC& aShape);
        
    }
    
}
