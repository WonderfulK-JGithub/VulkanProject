#pragma once
#include <imgui.h>
#include <ECS/Defines.h>
#include <Rendering/SceneRenderer.h>
#include <Util/Container/VectorSet.h>

namespace Wonder
{
    class EditorViewport
    {
    public:
        bool ResizeCheck();
        void RenderViewport(SceneRenderer::SceneObjectInfo& aSceneObjectInfo);
    
        void Destroy();
        
        ImVec2 GetViewportSize() const;
        ImVec2 GetViewportPosition() const;
        Vulkan::ResolutionId GetResolutionId() const;
        
        ECS::EntityID GetSelectedEntity(const SceneRenderer::SceneObjectInfo& aSceneObjectInfo,glm::ivec2 aMousePos);
        std::vector<ECS::EntityID> GetRectSelectedEntities(const SceneRenderer::SceneObjectInfo& aSceneObjectInfo,
            glm::ivec2 aRectStart,glm::ivec2 aRectEnd);
    private:
        void ResizeViewport(uint32_t aWidth, uint32_t aHeight);
        
        Goose::VectorSet<uint32_t> GetEntitiesInRegion(vk::Offset3D aRegionOffset, vk::Extent3D aRegionExtent);
    
        SceneRenderer::SceneImageInfo mySceneImageInfo;
        RenderImage myRenderImage;
        ImVec2 myViewportSize;
        ImVec2 myViewportPosition;
        Vulkan::ResolutionId myResolutionId{};
    };
}

