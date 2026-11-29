#pragma once
#include "ModelInstanceContainer.h"
#include "RenderImage.h"
#include "RenderStage.h"
#include "Vulkan/Buffer/VulkanBuffer.h"
#include "Vulkan/VkInit/Descriptors.h"
#include "Vulkan/VkInit/PipelineLayout.h"

namespace SceneRenderer
{
    constexpr uint32_t MAX_LINE_COUNT = 50000;
    
    struct SceneImageInfo
    {
        RenderImage* finalRenderImage{};
        
        RenderImage intermediateImage;
        RenderImage depthImage;
        
        RenderImage idSelectionImage;
        
        RenderStage cubemapStage;
        RenderStage forwardStage;
        RenderStage idStage;
        RenderStage selectionStage;
        RenderStage copyStage;
        
        Vulkan::ResolutionId resolutionId{};
    };
    
    struct SceneObjectInfo
    {
        Wonder::ModelInstanceContainer instances;
        std::vector<Vulkan::LineVertex> linePoints;
        
        VkInit::CameraData cameraData;
        
        Wonder::MaterialId cubemapMaterial;
        
        Vulkan::VulkanBuffer cameraDataBuffer;
        Vulkan::VulkanBuffer instanceBuffer;
        Vulkan::VulkanBuffer lineVertexBuffer;
	
        Vulkan::DescriptorSetCollection descriptorSetCollection;
        VkInit::DescriptorWriter descriptorWriter;
        
        std::vector<ECS::EntityID> entityIDs;
    };
    
    void CreateSceneImageInfo(SceneImageInfo& aInfoOut,RenderImage& aFinalRenderImage,vk::Extent2D aSize);
    void CreateSceneObjectInfo(SceneObjectInfo& aInfoOut);
    
    void DestroySceneImageInfo(SceneImageInfo& aInfoOut);
    void DestroySceneObjectInfo(SceneObjectInfo& aInfoOut);
    
    void Init();
    void Destroy();
    
    void Render(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo, SceneObjectInfo& aObjectInfo);

    namespace Internal
    {
        void Prepare(vk::CommandBuffer aCommandBuffer,SceneObjectInfo& aObjectInfo);
        
        void RenderCubemap(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void RenderForward(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void RenderId(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void RenderSelection(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void CopyToFinalImage(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
    }
}
