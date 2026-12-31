#pragma once
#include <bitset>
#include <cstdint>
#include <vector>

#include "Jolt/Jolt.h"
#include <Jolt/Physics/Collision/ObjectLayer.h>

namespace Tga
{
    class StringId;
}

namespace Wonder::PhysicsLayers
{
    constexpr uint32_t MAX_NUMBER_OF_PHYSICS_LAYERS = 32;
    constexpr uint32_t NUM_DEFAULT_LAYERS = 2;
    
    constexpr uint32_t DEFAULT_STATIC_LAYER = 0;
    constexpr uint32_t DEFAULT_DYNAMIC_LAYER = 1;
    
    constexpr const char* DEFAULT_STATIC_LAYER_NAME = "Default (Static)";
    constexpr const char* DEFAULT_DYNAMIC_LAYER_NAME = "Default (Dynamic)";
    
    using PhysicsLayer = uint32_t;
    using LayerCollisionMatrix = std::bitset<MAX_NUMBER_OF_PHYSICS_LAYERS * MAX_NUMBER_OF_PHYSICS_LAYERS>;
    using LayerIsStaticInfos = std::array<bool, MAX_NUMBER_OF_PHYSICS_LAYERS>;
    
    constexpr PhysicsLayer INVALID_PHYSICS_LAYER = static_cast<PhysicsLayer>(-1);
    
    std::vector<Tga::StringId>& AccessLayerNames();
    LayerCollisionMatrix& AccessCollisionMatrix();
    LayerIsStaticInfos& AccessIsStaticInfos();
    
    void LoadLayers();
    void SaveLayers();
    
    bool DoLayersCollide(PhysicsLayer aLayerA, PhysicsLayer aLayerB);
    void SetLayerCollision(PhysicsLayer aLayerA, PhysicsLayer aLayerB,bool aShouldCollide);
    bool IsLayerStatic(JPH::ObjectLayer aLayer);
    bool IsLayerStatic(PhysicsLayer aLayer);
    
    PhysicsLayer GetLayerFromName(const Tga::StringId& aStringId);
    PhysicsLayer GetLastLayer();
}
