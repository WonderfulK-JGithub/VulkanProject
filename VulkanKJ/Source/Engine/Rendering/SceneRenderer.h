#pragma once
#include "ModelInstanceContainer.h"
#include "RenderImage.h"
#include "RenderStage.h"
#include "Vulkan/Buffer/VulkanBuffer.h"
#include "Vulkan/VkInit/Descriptors.h"
#include "Vulkan/VkInit/PipelineLayout.h"
#include "Vulkan/RenderStructs.h"

namespace SceneRenderer
{
    constexpr uint32_t MAX_LINE_COUNT = 50000;
    
    enum class SceneRenderImageType
    {
        DepthBuffer,
        IntermediateTarget,
        IdImage,
    };
    
    struct LightSettings
    {
        Wonder::MaterialId skyboxMaterial = Wonder::TEST_CUBEMAP_MATERIAL;
        glm::vec3 directionalLightDirection{1.f, 0.f, 0.f};
        glm::vec3 directionalLightColor{1.f,1.f,1.f};
    };
    
    struct SceneImageInfo
    {
        RenderImage* finalRenderImage{};
        
        RenderImage intermediateImage;
        RenderImage depthImage;
        
        RenderImage idSelectionImage;
        
        RenderStage cubemapStage;
        RenderStage prePassStage;
        RenderStage forwardStage;
        RenderStage idStage;
        RenderStage selectionStage;
        RenderStage copyStage;
        
        vk::Extent2D resolution{};
    };
    
    struct SceneObjectInfo
    {
        Wonder::ModelInstanceContainer instances;
        std::vector<Vulkan::LineVertex> linePoints;
        std::vector<Vulkan::PointLightInstance> pointLights;
        
        Vulkan::CameraData cameraData;
        std::vector<bool> needsClusterGeneration;
        
        LightSettings lightSettings;
        
        Vulkan::VulkanBuffer cameraDataBuffer;
        Vulkan::VulkanBuffer instanceBuffer;
        Vulkan::VulkanBuffer lineVertexBuffer;
        
        Vulkan::VulkanBuffer lightDataBuffer;
        Vulkan::VulkanBuffer pointLightBuffer;
        
        Vulkan::VulkanBuffer clusterBuffer;
        Vulkan::VulkanBuffer pointLightIndexBuffer;
        Vulkan::VulkanBuffer lightGrid;
	
        Vulkan::DescriptorSetCollection descriptorSetCollection;
        Vulkan::DescriptorWriter descriptorWriter;
        
        std::vector<ECS::EntityID> entityIDs;
    };
    
    void CreateSceneImageInfo(SceneImageInfo& aInfoOut,RenderImage& aFinalRenderImage,vk::Extent2D aSize);
    void CreateSceneObjectInfo(SceneObjectInfo& aInfoOut);
    
    void DestroySceneImageInfo(SceneImageInfo& aInfoOut);
    void DestroySceneObjectInfo(SceneObjectInfo& aInfoOut);
    
    void ClearObjectInfoContainers(SceneObjectInfo& aObjectInfo);
    
    RenderImageId GetSceneRenderImageId(SceneRenderImageType aType);
    
    void Init();
    void Destroy();
    
    void Render(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo, SceneObjectInfo& aObjectInfo);

    namespace Internal
    {
        void Prepare(vk::CommandBuffer aCommandBuffer,SceneObjectInfo& aObjectInfo);
        void SetUpViewportAndScissor(vk::CommandBuffer aCommandBuffer,const SceneImageInfo& aImageInfo);
        
        void RenderCubemap(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void RenderPrePass(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void RenderForward(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void GenerateCluster(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,SceneObjectInfo& aObjectInfo);
        void RenderId(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void RenderSelection(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
        void CopyToFinalImage(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo);
    }
}
