#pragma once
#include <ECS/Defines.h>
#include <Id/IdTypes.h>

namespace SceneRenderer
{
    struct SceneObjectInfo;
}

namespace Vulkan
{
    struct ModelInstance;
}

namespace RenderSubmit
{
    void SetObjectInfo(SceneRenderer::SceneObjectInfo& aSceneObjectInfo);
    
    void SubmitMesh(Wonder::MaterialId aMaterialId,uint16_t aMeshIndex, 
    const Vulkan::ModelInstance& aInstance,ECS::EntityID aEntityID);
}
