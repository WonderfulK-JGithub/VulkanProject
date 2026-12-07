#include "RenderImage.h"

#include "Engine.h"
#include "imgui_impl_vulkan.h"
#include "Vulkan/Image/Image.h"
#include "Util/Logging/Logging.h"
#include "Vulkan/Image/Sampler.h"

namespace 
{
    RenderImageId localIdCounter = 0;
}

void RenderImage::Init(const uint32_t aWidth, const uint32_t aHeight, const vk::Format aImageFormat, const bool aIsDepthImage)
{
    mySize = {aWidth, aHeight};
    
    Engine& engine = Engine::GetInstance();
    Vulkan::ImageInput imageInput;
    imageInput.logicalDevice    = engine.GetLogicalDevice();
    imageInput.physicalDevice   = engine.GetPhysicalDevice();
    imageInput.width            = aWidth;
    imageInput.height           = aHeight;
    imageInput.format           = aImageFormat;
    imageInput.arrayCount       = 1;
    imageInput.tiling           = vk::ImageTiling::eOptimal;
    imageInput.usage            = (aIsDepthImage ? vk::ImageUsageFlagBits::eDepthStencilAttachment : vk::ImageUsageFlagBits::eColorAttachment) 
    | vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferSrc;
    imageInput.memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
    imageInput.flags            = vk::ImageCreateFlags();
    
    for (uint32_t i = 0; i < engine.GetSwapchainFrames().size(); i++)
    {
        myImages.push_back(MakeImage(imageInput));
        myImageMemories.push_back(MakeImageMemory(imageInput, myImages.back()));
        myImageViews.push_back(Vulkan::MakeImageView(engine.GetLogicalDevice(), myImages.back(), aImageFormat, 
            aIsDepthImage ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor, 
        vk::ImageViewType::e2D, 1));
        
        myIds.push_back(++localIdCounter);
        Vulkan::TextureDescriptor::GetInstance().AddRenderImage(myIds.back(),myImageViews.back());
    }
    
    if (aImageFormat == vk::Format::eR32Uint)
    {
        myClearValue.color.int32[0] = 0x00000000;
    }
    else
    {
        myClearValue = { std::array<float,4>{1.f,0.5f,0.25f,1.f} };
    }
    
    myImageLayouts.resize(engine.GetSwapchainFrames().size(),vk::ImageLayout::eUndefined);
    
    myIsDepthImage = aIsDepthImage;
    myIsInitialized = true;
}

void RenderImage::InitFromSwapchainImages(const std::vector<vk::Image>& aSwapchainImages)
{
    Engine& engine = Engine::GetInstance();
    mySize = engine.GetWindowSize();
    for (uint32_t i = 0; i < aSwapchainImages.size(); i++)
    {
        myImages.push_back(aSwapchainImages[i]);
        myImageViews.push_back(Vulkan::MakeImageView(engine.GetLogicalDevice(), myImages.back(), engine.GetSwapchainColorFormat(), vk::ImageAspectFlagBits::eColor, 
        vk::ImageViewType::e2D, 1));
    }
    
    myImageLayouts.resize(engine.GetSwapchainFrames().size(),vk::ImageLayout::ePresentSrcKHR);// this should never be changed i think
    
    myClearValue = { std::array<float,4>{1.f,0.5f,0.25f,1.f} };
    
    myIsSwapchainImage = true;
    myIsInitialized = true;
}

void RenderImage::Destroy()
{
    auto& engine = Engine::GetInstance();
    auto logicalDevice = engine.GetLogicalDevice();
    for (uint32_t i = 0; i < engine.GetSwapchainFrames().size(); ++i)
    {
        if (myIsSwapchainImage == false)
        {
            logicalDevice.freeMemory(myImageMemories[i]);
            logicalDevice.destroyImage(myImages[i]);
        }
        
        logicalDevice.destroyImageView(myImageViews[i]);
        
        if (myIds.empty() == false)
        {
            Vulkan::TextureDescriptor::GetInstance().RemoveRenderImage(myIds[i]);
        }
    }

    for (auto& imGuiDS : myImGuiDescriptorSets)
    {
        ImGui_ImplVulkan_RemoveTexture(imGuiDS);
    }
    
    myImages.clear();
    myImageMemories.clear();
    myImageViews.clear();
    myIds.clear();
    myImageLayouts.clear();
    
    myIsInitialized = false;
}

void RenderImage::TransitionToTarget(const vk::CommandBuffer aCommandBuffer)
{
    vk::ImageLayout targetImageLayout = myIsDepthImage ? vk::ImageLayout::eDepthStencilAttachmentOptimal : vk::ImageLayout::eColorAttachmentOptimal;
    uint32_t currentFrameIndex = Engine::GetInstance().GetCurrentSwapchainIndex();
    
    if (myImageLayouts[currentFrameIndex] != targetImageLayout)
    {
        Vulkan::TransitionImageLayout(aCommandBuffer,myImages[currentFrameIndex],
            myImageLayouts[currentFrameIndex],targetImageLayout,myIsDepthImage ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor,1);
    }
    else
    {
        //LOG_WARNING("%s","Render image was already transitioned to target!");
    }
    
    myImageLayouts[currentFrameIndex] = targetImageLayout;
}

void RenderImage::TransitionToResource(const vk::CommandBuffer aCommandBuffer)
{
    uint32_t currentFrameIndex = Engine::GetInstance().GetCurrentSwapchainIndex();
    
    if (myImageLayouts[currentFrameIndex] != vk::ImageLayout::eShaderReadOnlyOptimal)
    {
        Vulkan::TransitionImageLayout(aCommandBuffer,myImages[currentFrameIndex],
            myImageLayouts[currentFrameIndex],vk::ImageLayout::eShaderReadOnlyOptimal,myIsDepthImage ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor, 1);
    }
    else
    {
        //LOG_WARNING("%s","Render image was already transitioned to resource!");
    }
    
    myImageLayouts[currentFrameIndex] = vk::ImageLayout::eShaderReadOnlyOptimal;
}

void RenderImage::TransitionToSource(vk::CommandBuffer aCommandBuffer)
{
    uint32_t currentFrameIndex = Engine::GetInstance().GetCurrentSwapchainIndex();
    
    if (myImageLayouts[currentFrameIndex] != vk::ImageLayout::eTransferSrcOptimal)
    {
        Vulkan::TransitionImageLayout(aCommandBuffer,myImages[currentFrameIndex],
            myImageLayouts[currentFrameIndex],vk::ImageLayout::eTransferSrcOptimal,myIsDepthImage ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor, 1);
    }
    
    myImageLayouts[currentFrameIndex] = vk::ImageLayout::eTransferSrcOptimal;
}

void RenderImage::CreateImGuiDescriptorSets()
{
    auto& engine = Engine::GetInstance();
    myImGuiDescriptorSets.resize(engine.GetSwapchainFrames().size());
    for (uint32_t i = 0; i < engine.GetSwapchainFrames().size(); ++i)
    {
        myImGuiDescriptorSets[i] = ImGui_ImplVulkan_AddTexture(
                    Vulkan::GetSampler(Vulkan::SamplerType::BilinearRepeat),
                    myImageViews[i],
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                );
    }
}

VkDescriptorSet RenderImage::GetImGuiDescriptorSet(const uint32_t aFrameNumber) const
{
    return myImGuiDescriptorSets[aFrameNumber];
}

uint32_t RenderImage::GetRenderImageId(const uint32_t aFrameNumber) const
{
    return myIds[aFrameNumber];
}

vk::Image RenderImage::GetImage(const uint32_t aFrameNumber) const
{
    return myImages[aFrameNumber];
}

vk::ClearValue RenderImage::GetClearValue() const
{
    return myClearValue;
}

glm::uvec2 RenderImage::GetSize() const
{
    return mySize;
}

vk::ImageView RenderImage::GetImageView(const uint32_t aFrameNumber) const
{
    return myImageViews[aFrameNumber];
}

bool RenderImage::IsDepthImage() const
{
    return myIsDepthImage;
}

bool RenderImage::IsInitialized() const
{
    return myIsInitialized;
}

bool RenderImage::IsSwapchainImage() const
{
    return myIsSwapchainImage;
}
