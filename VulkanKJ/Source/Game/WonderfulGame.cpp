#include "WonderfulGame.h"

#include <Engine.h>
#include <ECS/ECSLoading.h>
#include <ECS/ECSUtil.h>
#include <ECS/Entity.h>
#include <ECS/Components/TagComponents.h>
#include <Input/KeyboardInput.h>
#include <Rendering/RenderSubmit.h>
#include <StateStack/StateData.h>
#include <StateStack/StateStack.h>
#include <Util/DebugUtilities.h>

#include "Systems/SubmitSystems.h"
#include "Systems/Gameplay/CameraSystem.h"
#include "Systems/Gameplay/PlayerSystem.h"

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
    
    DefineGameStates();
    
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
    
    StateStack::GetInstance().PushState(StateID::Gameplay);
    StateStack::GetInstance().StackUpdate();
    
    mySceneManager.LoadScene(sceneToLoad);
}

void Wonder::WonderfulGame::Update()
{
    mySceneManager.AddDebugTab();
    mySceneManager.AwakeCheck();
    
    auto& engine = Engine::GetInstance();
    
    myCameraController.Update(true);
    myCameraController.SetSceneCameraInfo(mySceneObjectInfo);
    
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::Update);
    
    myFixedUpdateAccumulator += engine.GetDeltaTime();
    
    while (myFixedUpdateAccumulator >= FIXED_UPDATE_TIME_STEP)
    {
        myPhysicsWorld->Simulate(FIXED_UPDATE_TIME_STEP);
        myPhysicsWorld->PostSimulate();
        
        myFixedUpdateAccumulator -= FIXED_UPDATE_TIME_STEP;
        StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::FixedUpdate);
    }
    
    const float alpha = myFixedUpdateAccumulator * 1.f / FIXED_UPDATE_TIME_STEP;
    myPhysicsWorld->Interpolate(alpha);
    
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::LateUpdate);
    
    Render();
    
    GameFlushFutures();
}

void Wonder::WonderfulGame::Destroy()
{
    mySceneManager.ClearScene();
    
    Engine::GetInstance().WaitForIdle();
    
    SceneRenderer::DestroySceneImageInfo(mySceneImageInfo);
    SceneRenderer::DestroySceneObjectInfo(mySceneObjectInfo);
    
    myPhysicsWorld->ShutDown();
    myPhysicsWorld = nullptr;
    
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::Shutdown);
    
    ECS::DeleteAllEntities();
    
    ECS::PopECS();
}

void Wonder::WonderfulGame::GameFlushFutures()
{
    ECS::Entity::FlushFuturesAdd();
    
    mySceneManager.DestroyCheck();
    
    ECS::Entity::FlushFutureRemove();
}

void Wonder::WonderfulGame::Render()
{
    auto& engine = Engine::GetInstance();
    
    SceneRenderer::ClearObjectInfoContainers(mySceneObjectInfo);
    RenderSubmit::SetObjectInfo(mySceneObjectInfo);
    StateStack::GetInstance().PhaseUpdate(GameLoop::GameLoopPhase::RenderSubmit);
    
    if (myUseFlyingCamera)
    {
        myCameraController.SetSceneCameraInfo(mySceneObjectInfo);
    }
    if (KeyboardInput::IsKeyPressed(KeyboardInput::Keycode::P))
    {
        myUseFlyingCamera = !myUseFlyingCamera;
    }
    
    SceneRenderer::Render(engine.GetCurrentCommandBuffer(),mySceneImageInfo,mySceneObjectInfo);
}

void Wonder::WonderfulGame::DefineGameStates()
{
    StateData& gameplayState = StateStack::GetInstance().AccessStateData(StateID::Gameplay);
    
    gameplayState.AddFunction(GameLoop::GameLoopPhase::AwakeCheck,PlayerSystem::Awake);
    
    gameplayState.AddFunction(GameLoop::GameLoopPhase::Update,PlayerSystem::Update);
    
    gameplayState.AddFunction(GameLoop::GameLoopPhase::FixedUpdate,PlayerSystem::FixedUpdate);
    
    gameplayState.AddFunction(GameLoop::GameLoopPhase::LateUpdate,CameraSystem::LateUpdate);
    
    gameplayState.AddFunction(GameLoop::GameLoopPhase::DestroyCheck,PlayerSystem::Destroy);
    
    gameplayState.AddFunction(GameLoop::GameLoopPhase::RenderSubmit,SubmitECSModels);
    gameplayState.AddFunction(GameLoop::GameLoopPhase::RenderSubmit,CameraSystem::SubmitCamera);
}
