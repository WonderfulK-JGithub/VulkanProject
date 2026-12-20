#pragma once
#include "IdTypes.h"

namespace Wonder
{
    TextureId GenerateTextureId();
    ModelId GenerateModelId();
    MaterialId GenerateMaterialId();
    
    PrefabId GeneratePrefabId();
    PrefabObjectId GeneratePrefabObjectId();
    
    SceneId GenerateSceneId();
    SceneGroupId GenerateSceneGroupId();
    SceneObjectId GenerateSceneObjectId();
    
    bool IdCountersNeedSaving();
    void SaveIdCounters();
    void LoadIdCounters();
}
