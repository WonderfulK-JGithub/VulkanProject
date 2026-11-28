#pragma once
#include <imgui.h>
#include <ECS/Defines.h>
#include <Rendering/SceneRenderer.h>

namespace Wonder
{
    class EditorViewport
    {
    public:
        void ResizeCheck();
        void RenderViewport(SceneRenderer::SceneObjectInfo& aSceneObjectInfo);
    
        void Destroy();
        
        ImVec2 GetViewportSize() const;
        ImVec2 GetViewportPosition() const;
        Vulkan::ResolutionId GetResolutionId() const;
        
        ECS::EntityID GetSelectedEntity(const SceneRenderer::SceneObjectInfo& aSceneObjectInfo);
    private:
        void ResizeViewport(uint32_t aWidth, uint32_t aHeight);
    
        SceneRenderer::SceneImageInfo mySceneImageInfo;
        RenderImage myRenderImage;
        ImVec2 myViewportSize;
        ImVec2 myViewportPosition;
        Vulkan::ResolutionId myResolutionId{};
    };
}

