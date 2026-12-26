#include "WonderfulGame.h"

#include <Engine.h>
#include <ECS/ECSLoading.h>
#include <ECS/Entity.h>
#include <Rendering/RenderSubmit.h>
#include <Util/DebugUtilities.h>

#include "Systems/SubmitSystems.h"

void Wonder::WonderfulGame::Init(const std::vector<const char*>& aArgs)
{
    ECS::PushECS(&myECS);
    
    auto& engine = Engine::GetInstance();
    
    SceneRenderer::CreateSceneImageInfo(mySceneImageInfo,engine.AccessSwapchainRenderImage(),engine.GetSwapchainExtent());
    SceneRenderer::CreateSceneObjectInfo(mySceneObjectInfo);
    
    mySceneObjectInfo.lightSettings.skyboxMaterial = TEST_CUBEMAP_MATERIAL;
    myCameraController.SetPosition(glm::vec3(0.0f, 1.0f, -5.0f));
    myCameraController.SetProjection(engine.GetSwapchainExtent().width, engine.GetSwapchainExtent().height);
    
    SceneId sceneToLoad = GetSceneRegistry().GetAnyId();
    
    if (aArgs.size() > 1 && GetSceneRegistry().AssetWithNameExists(aArgs[1]))
    {
        sceneToLoad = GetSceneRegistry().GetIDFromName(aArgs[1]);
    }
    
    ECS::LoadSceneToECS(GetSceneRegistry().AccessAssetFromID(sceneToLoad));
    ECS::Entity::FlushFutures();
}

void Wonder::WonderfulGame::Update()
{
    myCameraController.Update(true);
    myCameraController.SetSceneCameraInfo(mySceneObjectInfo);
    
    ECS::Entity::FlushFutures();
    
    Render();
}

void Wonder::WonderfulGame::Destroy()
{
    Engine::GetInstance().WaitForIdle();
    
    SceneRenderer::DestroySceneImageInfo(mySceneImageInfo);
    SceneRenderer::DestroySceneObjectInfo(mySceneObjectInfo);
    
    ECS::PopECS();
}

void Wonder::WonderfulGame::Render()
{
    auto& engine = Engine::GetInstance();
    
    SceneRenderer::ClearObjectInfoContainers(mySceneObjectInfo);
    RenderSubmit::SetObjectInfo(mySceneObjectInfo);
    SubmitECSModels();
    
    SceneRenderer::Render(engine.GetCurrentCommandBuffer(),mySceneImageInfo,mySceneObjectInfo);
}
