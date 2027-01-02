#pragma once

#include <glm/vec3.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"
#include "Physics/PhysicsCommon.h"
#include "Property/CustomPropertyStructs.h"

struct RigidBodyComponent
{
    glm::vec3 linearVelocity{};
    glm::vec3 angularVelocity{};
    
    glm::vec3 previousPhysicsPosition{};
    glm::vec3 currentPhysicsPosition{};
    
    glm::quat previousPhysicsRotation{};
    glm::quat currentPhysicsRotation{};
    
    JPH::BodyID bodyID;
    Wonder::DynamicPhysicsLayerProperty layerProperty;
    Wonder::ContactFlags contactCallbackFlags{};
    
    float mass{};
    bool isKinematic{};
    bool hasGravity{};
};

template<>
inline void ECS::OnReflectComponent(RigidBodyComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.mass, "Mass");
    Wonder::Reflection::ReflectProperty(aComponent.isKinematic, "Is Kinematic");
    Wonder::Reflection::ReflectProperty(aComponent.hasGravity, "Has Gravity");
    Wonder::Reflection::ReflectProperty(aComponent.layerProperty, "Layer");
    Wonder::Reflection::ReflectProperty(aComponent.contactCallbackFlags, "Callback Flags");
}