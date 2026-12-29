#pragma once

#include <glm/vec3.hpp>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"

struct BoxColliderComponent
{
    glm::vec3 offset{};
    glm::vec3 scale{1.f,1.f,1.f};
};

template<>
inline void ECS::OnReflectComponent(BoxColliderComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.scale, "Scale");
    Wonder::Reflection::ReflectProperty(aComponent.offset, "Offset");
}