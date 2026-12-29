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
    
    myPhysicsWorld = std::make_unique<PhysicsWorld>();
    
    myPhysicsWorld->Initialize();
    
    SceneId sceneToLoad = GetSceneRegistry().GetAnyId();
    
    if (aArgs.size() > 1)
    {
        if (GetSceneRegistry().AssetWithNameExists(aArgs[1]))
        {
            sceneToLoad = GetSceneRegistry().GetIDFromName(aArgs[1]);
        }
        else
        {
            LOG_WARNING("Scene %s was command line argument but could not be found",aArgs[1]);
        }
    }
    else
    {
        LOG_INFO("%s","No scene argument was found");
        sceneToLoad = GetSceneRegistry().GetIDFromName("Physics_Scene");
    }
    
    ECS::LoadSceneToECS(GetSceneRegistry().AccessAssetFromID(sceneToLoad));
    ECS::Entity::FlushFutures();
    myPhysicsWorld->RegisterNewPhysicsEntities();
}

void Wonder::WonderfulGame::Update()
{
    auto& engine = Engine::GetInstance();
    
    myCameraController.Update(true);
    myCameraController.SetSceneCameraInfo(mySceneObjectInfo);
    
    myFixedUpdateAccumulator += engine.GetDeltaTime();

    while (myFixedUpdateAccumulator >= FIXED_UPDATE_TIME_STEP)
    {
        myPhysicsWorld->Simulate(FIXED_UPDATE_TIME_STEP);
        myPhysicsWorld->PostSimulate();
        
        myFixedUpdateAccumulator -= FIXED_UPDATE_TIME_STEP;
    }
    
    const float alpha = myFixedUpdateAccumulator * 1.f / FIXED_UPDATE_TIME_STEP;
    myPhysicsWorld->Interpolate(alpha);
    
    ECS::Entity::FlushFutures();
    
    Render();
}

void Wonder::WonderfulGame::Destroy()
{
    Engine::GetInstance().WaitForIdle();
    
    SceneRenderer::DestroySceneImageInfo(mySceneImageInfo);
    SceneRenderer::DestroySceneObjectInfo(mySceneObjectInfo);
    
    myPhysicsWorld->ShutDown();
    myPhysicsWorld = nullptr;
    
    ECS::PopECS();
}

void Wonder::WonderfulGame::FixedUpdate()
{
}

void Wonder::WonderfulGame::Render()
{
    auto& engine = Engine::GetInstance();
    
    SceneRenderer::ClearObjectInfoContainers(mySceneObjectInfo);
    RenderSubmit::SetObjectInfo(mySceneObjectInfo);
    SubmitECSModels();
    
    SceneRenderer::Render(engine.GetCurrentCommandBuffer(),mySceneImageInfo,mySceneObjectInfo);
}
