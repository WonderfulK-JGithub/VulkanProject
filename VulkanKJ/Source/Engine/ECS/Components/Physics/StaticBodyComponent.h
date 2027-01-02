#pragma once

#include <glm/vec3.hpp>


#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"
#include  <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include "Physics/PhysicsCommon.h"
#include "Property/CustomPropertyStructs.h"

struct StaticBodyComponent
{
    Wonder::StaticPhysicsLayerProperty layerProperty;
    JPH::BodyID bodyID;
    Wonder::ContactFlags contactCallbackFlags{};
};

template<>
inline void ECS::OnReflectComponent([[maybe_unused]] StaticBodyComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.layerProperty, "Layer");
    Wonder::Reflection::ReflectProperty(aComponent.contactCallbackFlags, "Callback Flags");
}