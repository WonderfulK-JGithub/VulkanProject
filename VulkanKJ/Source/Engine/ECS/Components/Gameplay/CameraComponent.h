#pragma once
#include <glm/vec3.hpp>

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"

struct CameraComponent
{
    float fov{90.f};
    float nearPlane{0.01f};
    float farPlane{100.f};
    
    float focusDistance{2.f};
    glm::vec3 rotationEuler{};
};

template<>
inline void ECS::OnReflectComponent(CameraComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.fov, "FOV");
    Wonder::Reflection::ReflectProperty(aComponent.nearPlane, "Near Plane");
    Wonder::Reflection::ReflectProperty(aComponent.farPlane, "Far Plane");
    Wonder::Reflection::ReflectProperty(aComponent.focusDistance, "Focus Distance");
}
