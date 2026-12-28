#pragma once
#include "ECS/Defines.h"
#include <glm/vec3.hpp>

#include <cstdint>

namespace Wonder
{
    enum class ContactStage : uint8_t
    {
        Start, Persist, End
    };

    enum DirtyPhysicsTypes : uint8_t
    {
        DirtyPhysicsTypes_Position = 1,
        DirtyPhysicsTypes_Rotation = 2,
        DirtyPhysicsTypes_Velocity = 4,
        DirtyPhysicsTypes_Settings = 8
    };
    
    struct CollisionCallbackContext
    {
        ECS::EntityID self{};
        ECS::EntityID other{};
        glm::vec3 normal{};
        ContactStage stage{};
        bool isTrigger{ false };
    };
    
    typedef void(*CollisionCallbackFn)(const CollisionCallbackContext& aCallback);
}
