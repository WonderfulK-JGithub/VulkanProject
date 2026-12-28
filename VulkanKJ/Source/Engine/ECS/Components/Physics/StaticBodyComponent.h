#pragma once

#include <glm/vec3.hpp>


#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"
#include  <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

struct StaticBodyComponent
{
    JPH::BodyID bodyID;
};

template<>
inline void ECS::OnReflectComponent(StaticBodyComponent&)
{
}