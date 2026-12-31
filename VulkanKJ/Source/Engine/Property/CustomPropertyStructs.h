#pragma once
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "Physics/Layers/PhysicsLayers.h"

namespace Wonder
{
    struct ColorAlphaProperty
    {
        glm::vec4 color;
    };
    struct ColorProperty
    {
        glm::vec3 color;
        
        inline glm::vec4 GetWithAlpha() const
        {
            return {color.r, color.g, color.b, 1.f};
        }
    };
    
    enum class PhysicsLayerEditType
    {
        StaticOnly,
        DynamicOnly,
    };
    
    struct StaticPhysicsLayerProperty
    {
        PhysicsLayers::PhysicsLayer layer{PhysicsLayers::DEFAULT_STATIC_LAYER};
    };
    struct DynamicPhysicsLayerProperty
    {
        PhysicsLayers::PhysicsLayer layer{PhysicsLayers::DEFAULT_DYNAMIC_LAYER};
    };
}
