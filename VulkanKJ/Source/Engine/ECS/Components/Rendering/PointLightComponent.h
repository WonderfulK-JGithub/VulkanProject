#pragma once

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"
#include <glm/vec4.hpp>

#include "AssetManagement/AssetRegistry.h"

struct PointLightComponent
{
    Wonder::ColorProperty lightColor{{1.f,1.f,1.f}};
    float intensity{1.f};
    float range{1.f};
};

template<>
inline void ECS::OnReflectComponent(PointLightComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.lightColor, "Color");
    Wonder::Reflection::ReflectProperty(aComponent.intensity, "Intensity");
    Wonder::Reflection::ReflectProperty(aComponent.range, "Range");
}
