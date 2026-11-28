#include "EditorViewport.h"

#include <Engine.h>
#include <Vulkan/SingleTimeCommands.h>

void Wonder::EditorViewport::ResizeCheck()
{
    ImVec2 imageSize = ImGui::GetContentRegionAvail();
    if (imageSize != myViewportSize)
    {
        ResizeViewport(static_cast<uint32_t>(imageSize.x),static_cast<uint32_t>(imageSize.y));
    }
}

void Wonder::EditorViewport::RenderViewport(SceneRenderer::SceneObjectInfo& aSceneObjectInfo)
{
    Engine& engine = Engine::GetInstance();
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

ECS::EntityID Wonder::EditorViewport::GetSelectedEntity(const SceneRenderer::SceneObjectInfo& aSceneObjectInfo) 
{
    const ImVec2 mousePosScreen = ImGui::GetMousePos();
    const glm::uvec2 mousePos(static_cast<int>(mousePosScreen.x) - myViewportPosition.x,
                                 static_cast<int>(mousePosScreen.y) - myViewportPosition.y);
    
    if (mousePos.x < 1 || mousePos.x >= myViewportSize.x - 1 || mousePos.y < 1 || mousePos.y >= myViewportSize.y - 1)
    {
        return {};
    }
    
    auto& engine = Engine::GetInstance();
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

    copyRegion.imageOffset = vk::Offset3D{ static_cast<int>(mousePos.x), static_cast<int>(mousePos.y), 0 };
    copyRegion.imageExtent = vk::Extent3D{1 , 1, 1 };
    
    uint32_t pixelCount = copyRegion.imageExtent.width * copyRegion.imageExtent.height;
    
    Vulkan::BufferCreationInput input;
    input.logicalDevice = engine.GetLogicalDevice();
    input.physicalDevice = engine.GetPhysicalDevice();
    input.size = sizeof(uint32_t) * pixelCount;
    input.usage = vk::BufferUsageFlagBits::eTransferDst;
    input.memortyProperties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
    
    Vulkan::Buffer stagingBuffer =  Vulkan::CreateBuffer(input);
    
    engine.GetMainCommandBuffer().copyImageToBuffer(mySceneImageInfo.idSelectionImage.GetImage(engine.GetCurrentSwapchainIndex()),
        vk::ImageLayout::eTransferSrcOptimal,stagingBuffer.buffer,1,&copyRegion);
    
    Vulkan::EndSingleTimeCommand(engine.GetMainCommandBuffer(),engine.GetGraphicsQueue());
    
    void* mappedData = nullptr;

    vk::Result result = engine.GetLogicalDevice().mapMemory(stagingBuffer.bufferMemory,0,VK_WHOLE_SIZE,vk::MemoryMapFlags(),&mappedData);
    
    if (result != vk::Result::eSuccess)
    {
        LOG_ERROR("Epic failed to map memory, %d",static_cast<int>(result));
    }
    
    uint32_t* pixels = static_cast<uint32_t*>(mappedData);

    ECS::EntityID entity{};
    
    for (uint32_t i = 0; i < pixelCount; ++i)
    {
        uint32_t instanceIndex = (pixels[i] << 8u) >> 8u;
        if (instanceIndex != 0xFFFFFFFF && aSceneObjectInfo.entityIDs.size() > instanceIndex)
        {
            LOG_INFO("pixel info %u",instanceIndex);
            entity = aSceneObjectInfo.entityIDs[instanceIndex];
        }
    }
    
    engine.GetLogicalDevice().destroyBuffer(stagingBuffer.buffer);
    engine.GetLogicalDevice().freeMemory(stagingBuffer.bufferMemory);
    
    return entity;
}

void Wonder::EditorViewport::ResizeViewport(uint32_t aWidth, uint32_t aHeight)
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
    mySceneImageInfo.resolutionId = myResolutionId;
    
    Vulkan::TextureDescriptor::GetInstance().UpdateDescriptorSet();
    
    myViewportSize.x = static_cast<float>(aWidth);
    myViewportSize.y = static_cast<float>(aHeight);
}
