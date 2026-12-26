#include "EditorViewport.h"

#include <Engine.h>
#include <Vulkan/SingleTimeCommands.h>

bool Wonder::EditorViewport::ResizeCheck()
{
    const ImVec2 imageSize = ImGui::GetContentRegionAvail();
    if (imageSize != myViewportSize)
    {
        ResizeViewport(static_cast<uint32_t>(imageSize.x),static_cast<uint32_t>(imageSize.y));
        return true;
    }
    return false;
}

void Wonder::EditorViewport::RenderViewport(SceneRenderer::SceneObjectInfo& aSceneObjectInfo)
{
    const Engine& engine = Engine::GetInstance();
    myRenderImage.TransitionToTarget(engine.GetCurrentCommandBuffer());
        
    SceneRenderer::Render(engine.GetCurrentCommandBuffer(),mySceneImageInfo,aSceneObjectInfo);
    myRenderImage.TransitionToResource(engine.GetCurrentCommandBuffer());
        
    ImGui::Image(myRenderImage.GetImGuiDescriptorSet(engine.GetCurrentSwapchainIndex()),myViewportSize);
    
    myViewportPosition = ImGui::GetItemRectMin();
}

void Wonder::EditorViewport::Destroy()
{
    if (myRenderImage.IsInitialized())
    {
        myRenderImage.Destroy();
        SceneRenderer::DestroySceneImageInfo(mySceneImageInfo);
        
        Vulkan::DiscardResolution(myResolutionId);
    }
    
}

ImVec2 Wonder::EditorViewport::GetViewportSize() const
{
    return myViewportSize;
}

ImVec2 Wonder::EditorViewport::GetViewportPosition() const//
{
    return myViewportPosition;
}

Vulkan::ResolutionId Wonder::EditorViewport::GetResolutionId() const
{
    return myResolutionId;
}

ECS::EntityID Wonder::EditorViewport::GetSelectedEntity(const SceneRenderer::SceneObjectInfo& aSceneObjectInfo, const glm::ivec2 aMousePos) 
{
    if (aMousePos.x < 1 || aMousePos.x >= myViewportSize.x - 1 || aMousePos.y < 1 || aMousePos.y >= myViewportSize.y - 1)
    {
        return {};
    }
    
    Goose::VectorSet<uint32_t> entityIndices = GetEntitiesInRegion(
        vk::Offset3D{ aMousePos.x, aMousePos.y, 0 },vk::Extent3D{1,1,1});

    if (entityIndices.empty() == false && entityIndices[0] < aSceneObjectInfo.entityIDs.size())
    {
        return aSceneObjectInfo.entityIDs[entityIndices[0]];
    }
    
    return {};
}

std::vector<ECS::EntityID> Wonder::EditorViewport::GetRectSelectedEntities(const SceneRenderer::SceneObjectInfo& aSceneObjectInfo, 
    const glm::ivec2 aRectStart, const glm::ivec2 aRectEnd)
{
    const glm::ivec2 regionStart = {std::max(std::min(aRectStart.x,aRectEnd.x),0),std::max(std::min(aRectStart.y,aRectEnd.y),0)};
    const glm::ivec2 regionEnd = {std::min(std::max(aRectStart.x,aRectEnd.x),static_cast<int>(myViewportSize.x) - 1),
        std::min(std::max(aRectStart.y,aRectEnd.y),static_cast<int>(myViewportSize.y) - 1)};
    
    Goose::VectorSet<uint32_t> entityIndices = GetEntitiesInRegion(
        vk::Offset3D{ regionStart.x, regionStart.y, 0 },
        vk::Extent3D{static_cast<uint32_t>(regionEnd.x - regionStart.x + 1) ,static_cast<uint32_t>(regionEnd.y - regionStart.y + 1),1});

    std::vector<ECS::EntityID> entityIds;

    for (uint32_t i = 0; i < entityIndices.size(); ++i)
    {
        if (entityIndices[i] < aSceneObjectInfo.entityIDs.size())
        {
            entityIds.push_back(aSceneObjectInfo.entityIDs[entityIndices[i]]);
        }
    }
    
    return entityIds;
}

void Wonder::EditorViewport::ResizeViewport(const uint32_t aWidth, const uint32_t aHeight)
{
    Engine::GetInstance().WaitForIdle();
    
    if (myResolutionId == Vulkan::INVALID_RESOLUTION_ID)
    {
        myResolutionId = Vulkan::GetOrCreateResolution();
    }
    Vulkan::SetResolution(myResolutionId,vk::Extent2D(aWidth,aHeight));
    
    if (myRenderImage.IsInitialized())
    {
        myRenderImage.Destroy();
        SceneRenderer::DestroySceneImageInfo(mySceneImageInfo);
    }
    
    myRenderImage.Init(aWidth, aHeight,vk::Format::eB8G8R8A8Unorm,false);
    myRenderImage.CreateImGuiDescriptorSets();
    SceneRenderer::CreateSceneImageInfo(mySceneImageInfo,myRenderImage,vk::Extent2D(aWidth,aHeight));
    mySceneImageInfo.resolution = vk::Extent2D(aWidth,aHeight);
    
    Vulkan::TextureDescriptor::GetInstance().UpdateDescriptorSet();
    
    myViewportSize.x = static_cast<float>(aWidth);
    myViewportSize.y = static_cast<float>(aHeight);
}

Goose::VectorSet<uint32_t> Wonder::EditorViewport::GetEntitiesInRegion(const vk::Offset3D aRegionOffset, const vk::Extent3D aRegionExtent)
{
    const auto& engine = Engine::GetInstance();
    
    Vulkan::StartSingleTimeCommand(engine.GetMainCommandBuffer());
    mySceneImageInfo.idSelectionImage.TransitionToSource(engine.GetMainCommandBuffer());
    
    vk::BufferImageCopy copyRegion;
    copyRegion.bufferOffset = 0;
    copyRegion.bufferRowLength = 0;
    copyRegion.bufferImageHeight = 0;

    copyRegion.imageSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
    copyRegion.imageSubresource.mipLevel = 0;
    copyRegion.imageSubresource.baseArrayLayer = 0;
    copyRegion.imageSubresource.layerCount = 1;

    copyRegion.imageOffset = aRegionOffset;
    copyRegion.imageExtent = aRegionExtent;

    const uint32_t pixelCount = copyRegion.imageExtent.width * copyRegion.imageExtent.height;
    
    Vulkan::BufferCreationInput input;
    input.logicalDevice = engine.GetLogicalDevice();
    input.physicalDevice = engine.GetPhysicalDevice();
    input.size = sizeof(uint32_t) * pixelCount;
    input.usage = vk::BufferUsageFlagBits::eTransferDst;
    input.memortyProperties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;

    const Vulkan::Buffer stagingBuffer =  Vulkan::CreateBuffer(input);
    
    engine.GetMainCommandBuffer().copyImageToBuffer(mySceneImageInfo.idSelectionImage.GetImage(engine.GetCurrentSwapchainIndex()),
        vk::ImageLayout::eTransferSrcOptimal,stagingBuffer.buffer,1,&copyRegion);
    
    Vulkan::EndSingleTimeCommand(engine.GetMainCommandBuffer(),engine.GetGraphicsQueue());
    
    void* mappedData = nullptr;

    vk::Result result = engine.GetLogicalDevice().mapMemory(stagingBuffer.bufferMemory,0,VK_WHOLE_SIZE,vk::MemoryMapFlags(),&mappedData);
    
    if (result != vk::Result::eSuccess)
    {
        LOG_ERROR("Epic failed to map memory, %d",static_cast<int>(result));
    }

    const uint32_t* pixels = static_cast<uint32_t*>(mappedData);
    
    Goose::VectorSet<uint32_t> entities;
    
    for (uint32_t i = 0; i < pixelCount; ++i)
    {
        uint32_t instanceIndex = ((pixels[i] << 8u) >> 8u) - 1;
        if (pixels[i] != 0 )
        {
            entities.insert(instanceIndex);
        }
    }
    
    engine.GetLogicalDevice().destroyBuffer(stagingBuffer.buffer);
    engine.GetLogicalDevice().freeMemory(stagingBuffer.bufferMemory);
    
    return entities;
}

