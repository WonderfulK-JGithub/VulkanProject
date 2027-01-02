#pragma once

#include "ECS/Entity.h"
#include "ECS/Reflection/ComponentReflectionUtil.h"

struct PlayerComponent
{
    float moveSpeed{};
    float gravityScale{0.5f};
    
    glm::vec3 moveDir{};
    
    std::vector<ECS::EntityID> groundContactEntities{};
};

template<>
inline void ECS::OnReflectComponent(PlayerComponent& aComponent)
{
    Wonder::Reflection::ReflectProperty(aComponent.moveSpeed, "Move Speed");
    Wonder::Reflection::ReflectProperty(aComponent.gravityScale, "Gravity Scale");
}