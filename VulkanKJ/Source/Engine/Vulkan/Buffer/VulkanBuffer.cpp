#include "VulkanBuffer.h"

#include "Engine.h"

Vulkan::VulkanBuffer::~VulkanBuffer()
{
    if (myBuffers.empty() == false)
    {
        LOG_ERROR("Forgot to call VulkanBuffer::Destroy(), buffer with size %u, type %u",mySize,myUsageFlags);
    }
}

void Vulkan::VulkanBuffer::Init(const size_t aSize, const vk::BufferUsageFlagBits aBufferType,vk::MemoryPropertyFlags aMemoryFlags)
{
    Engine& engine = Engine::GetInstance();

    mySize       = static_cast<uint32_t>(aSize);
    myUsageFlags = aBufferType;
    
    for (uint32_t i = 0; i < engine.GetSwapchainFrames().size(); ++i)
    {
        Vulkan::BufferCreationInput input;
        input.logicalDevice = engine.GetLogicalDevice();
        input.physicalDevice = engine.GetPhysicalDevice();
        input.memortyProperties = aMemoryFlags;
        input.size = aSize;
        input.usage = aBufferType;
        
        myBuffers.push_back(Vulkan::CreateBuffer(input));
        myWriteLocations.push_back(engine.GetLogicalDevice().mapMemory(myBuffers.back().bufferMemory, 0, aSize));
        
        vk::DescriptorBufferInfo info{};
        info.buffer = myBuffers.back().buffer;
        info.offset = 0;
        info.range = aSize;
        myDescriptorBufferInfos.push_back(info);
    }
    
    myAccessFlags.resize(engine.GetSwapchainFrames().size(),vk::AccessFlagBits::eNoneKHR);
}

void Vulkan::VulkanBuffer::Destroy()
{
    Engine& engine = Engine::GetInstance();
    vk::Device logicalDevice = engine.GetLogicalDevice();
    for (uint32_t i = 0; i < engine.GetSwapchainFrames().size(); ++i)
    {
        logicalDevice.unmapMemory(myBuffers[i].bufferMemory);
        logicalDevice.freeMemory(myBuffers[i].bufferMemory);
        logicalDevice.destroyBuffer(myBuffers[i].buffer);
    }
    
    myBuffers.clear();
    myWriteLocations.clear();
    myDescriptorBufferInfos.clear();
}

void* Vulkan::VulkanBuffer::GetWriteLocation() const
{
    return myWriteLocations[Engine::GetInstance().GetCurrentSwapchainIndex()];
}

const Vulkan::Buffer& Vulkan::VulkanBuffer::GetBuffer() const
{
    return myBuffers[Engine::GetInstance().GetCurrentSwapchainIndex()];
}

vk::DescriptorBufferInfo Vulkan::VulkanBuffer::GetDescriptorBufferInfo() const
{
    return myDescriptorBufferInfos[Engine::GetInstance().GetCurrentSwapchainIndex()];
}

void Vulkan::VulkanBuffer::TransitionBuffer(vk::CommandBuffer aCommandBuffer,vk::AccessFlags aDstAccessFlags)
{
    uint32_t swapchainIndex = Engine::GetInstance().GetCurrentSwapchainIndex();
    
    vk::BufferMemoryBarrier bufferBarrier{};
    bufferBarrier.buffer = myBuffers[swapchainIndex].buffer;
    bufferBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bufferBarrier.dstAccessMask = aDstAccessFlags;
    bufferBarrier.srcAccessMask = myAccessFlags[swapchainIndex];
    bufferBarrier.offset = 0;
    bufferBarrier.size = VK_WHOLE_SIZE;
    
    vk::PipelineStageFlags stageFlags = vk::PipelineStageFlagBits::eFragmentShader | vk::PipelineStageFlagBits::eComputeShader;
    
    aCommandBuffer.pipelineBarrier(stageFlags,stageFlags,{},0,nullptr,1,&bufferBarrier,0,nullptr);
    
    myAccessFlags[swapchainIndex] = aDstAccessFlags;
}

const std::vector<vk::DescriptorBufferInfo>& Vulkan::VulkanBuffer::GetAllDescriptorBufferInfos() const
{
    return myDescriptorBufferInfos;
}
