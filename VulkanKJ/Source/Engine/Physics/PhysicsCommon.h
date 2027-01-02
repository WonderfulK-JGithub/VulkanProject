#pragma once
#include "ECS/Defines.h"
#include <glm/vec3.hpp>

#include <cstdint>

namespace Wonder
{
    enum class ContactStage : uint8_t
    {
        Start = BIT(0), 
        Persist = BIT(1), 
        End = BIT(2)
    };
    
    using ContactFlags = Flags<ContactStage>;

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
    
    struct alignas(sizeof(uint64_t)) BodyUserData
    {
        BodyUserData() = default;
        BodyUserData(ContactFlags aFlags) : contactFlags(aFlags){}
        
        operator uint64_t();
        
        ContactFlags contactFlags{};
    };

    inline BodyUserData::operator uint64_t()
    {
        return *reinterpret_cast<uint64_t*>(this);
    }

    inline JPH::Vec3 GlmToJolt(const glm::vec3& aVec)
    {
        return { aVec.x, aVec.y, aVec.z };
    }
    inline JPH::Quat GlmToJolt(const glm::quat& aQuat)
    {
        return { aQuat.x, aQuat.y, aQuat.z,aQuat.w };
    }
    
    inline glm::vec3 JoltToGlm(const JPH::Vec3& aVec)
    {
        return { aVec.GetX(), aVec.GetY(), aVec.GetZ() };
    }
    inline glm::quat JoltToGlm(const JPH::Quat& aQuat)
    {
        return { aQuat.GetW(), aQuat.GetX(), aQuat.GetY(),aQuat.GetZ() };
    }
}
