#pragma once
#include <glm/fwd.hpp>
#include <glm/vec3.hpp>
#include <glm/detail/type_quat.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"
#include "Physics/PhysicsCommon.h"
#include "Property/CustomPropertyStructs.h"

struct CharacterBodyComponent
{
    glm::vec3 linearVelocity{};
    
    glm::vec3 previousPhysicsPosition{};
    glm::vec3 currentPhysicsPosition{};
    
    glm::quat previousPhysicsRotation{};
    glm::quat currentPhysicsRotation{};
    
    JPH::BodyID bodyID;
    Wonder::DynamicPhysicsLayerProperty layerProperty;
    Wonder::ContactFlags contactCallbackFlags{};
    
    std::shared_ptr<JPH::CharacterVirtual> character;
};

template<>
inline void ECS::OnReflectComponent(CharacterBodyComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.layerProperty, "Layer");
    Wonder::Reflection::ReflectProperty(aComponent.contactCallbackFlags, "Callback Flags");
}