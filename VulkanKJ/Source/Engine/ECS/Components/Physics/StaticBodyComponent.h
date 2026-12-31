#pragma once

#include <glm/vec3.hpp>


#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"
#include  <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>
#include "Property/CustomPropertyStructs.h"

struct StaticBodyComponent
{
    Wonder::StaticPhysicsLayerProperty layerProperty;
    JPH::BodyID bodyID;
};

template<>
inline void ECS::OnReflectComponent([[maybe_unused]] StaticBodyComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.layerProperty, "Layer");
}