#pragma once
#include <ECS/ECSInstance.h>
#include <Input/CameraController.h>
#include <Physics/PhysicsWorld.h>
#include <Rendering/SceneRenderer.h>

#include "SceneManager/SceneManager.h"

class PhysicsWorld;

namespace Wonder
{
    constexpr float FIXED_UPDATE_TIME_STEP = 1 / 20.f;
    constexpr float FIXED_DELTA_TIME = FIXED_UPDATE_TIME_STEP;
    
    class WonderfulGame
    {
    public:
        void Init(const std::vector<const char*>& aArgs);
        void Update();
        
        void Destroy();
        
        void GameFlushFutures();
    private:
        
        void Render();
        
        void DefineGameStates();
        
        SceneRenderer::SceneObjectInfo mySceneObjectInfo;
        SceneRenderer::SceneImageInfo mySceneImageInfo;
        
        SceneManager mySceneManager;
        
        CameraController myCameraController;
        ECS::ECSInstance myECS;
        
        std::unique_ptr<PhysicsWorld> myPhysicsWorld;
        float myFixedUpdateAccumulator{};
        bool myUseFlyingCamera{};
    };
}
