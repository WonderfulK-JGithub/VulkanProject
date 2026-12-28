#pragma once

#include <glm/vec3.hpp>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"

struct RigidBodyComponent
{
    glm::vec3 linearVelocity{};
    glm::vec3 angularVelocity{};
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
}