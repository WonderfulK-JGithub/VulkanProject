#pragma once

#include <glm/vec3.hpp>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"

struct SphereColliderComponent
{
    glm::vec3 offset{};
    float radius{};
};

template<>
inline void ECS::OnReflectComponent(SphereColliderComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.radius, "Radius");
    Wonder::Reflection::ReflectProperty(aComponent.offset, "Offset");
}