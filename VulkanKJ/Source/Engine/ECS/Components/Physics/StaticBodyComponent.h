#pragma once

#include <glm/vec3.hpp>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"

struct StaticBodyComponent
{
};

template<>
inline void ECS::OnReflectComponent(StaticBodyComponent&)
{
}