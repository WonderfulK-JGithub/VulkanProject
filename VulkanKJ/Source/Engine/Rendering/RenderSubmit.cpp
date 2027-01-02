#include "RenderSubmit.h"

#include "SceneRenderer.h"

namespace RenderSubmit
{
    static SceneRenderer::SceneObjectInfo* localSceneObjectInfo;
}

void RenderSubmit::SetObjectInfo(SceneRenderer::SceneObjectInfo& aSceneObjectInfo)
{
    localSceneObjectInfo = &aSceneObjectInfo;
}

void RenderSubmit::SetCamera(const Vulkan::CameraData& aCameraData)
{
    localSceneObjectInfo->cameraData = aCameraData;
}

void RenderSubmit::SubmitMesh(const Wonder::MaterialId aMaterialId, const uint16_t aMeshIndex, const Vulkan::ModelInstance& aInstance, const ECS::EntityID aEntityID)
{
    localSceneObjectInfo->instances.AddInstance(aMaterialId,aMeshIndex,aInstance,aEntityID);
}
