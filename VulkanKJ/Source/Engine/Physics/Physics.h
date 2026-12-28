#pragma once
#include "ECS/Entity.h"
#include <glm/vec3.hpp>

namespace JPH
{
    class Shape;
    class CharacterVirtual;
}
namespace Goose::Physics
{
    constexpr float TIME_STEP = 1.0f / 60.0f;
    
    struct Ray
    {
        glm::vec3 origin;
        glm::vec3 direction;
    };
    
    struct Hit
    {
        glm::vec3 hitPos;
        ECS::Entity entity;
        
        bool operator==(const Hit& rhs) const
        {
            return entity == rhs.entity;
        }
    };
    
    struct HitResults
    {
        std::vector<Hit> hits;
        
        bool operator==(const HitResults& rhs) const
        {
            return hits == rhs.hits;
        }
    };
    
    
}
