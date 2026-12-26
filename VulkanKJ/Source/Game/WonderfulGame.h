#pragma once
#include <ECS/ECSInstance.h>
#include <Input/CameraController.h>
#include <Rendering/SceneRenderer.h>

namespace Wonder
{
    class WonderfulGame
    {
    public:
        void Init(const std::vector<const char*>& aArgs);
        void Update();
        
        void Destroy();
    private:
        void Render();
        
        SceneRenderer::SceneObjectInfo mySceneObjectInfo;
        SceneRenderer::SceneImageInfo mySceneImageInfo;
        
        CameraController myCameraController;
        ECS::ECSInstance myECS;
    };
}
