#pragma once
#include "Vulkan/VkMemory.h"

namespace Vulkan
{
    class VulkanBuffer
    {
    public:
        ~VulkanBuffer();
        
        void Init(size_t aSize,vk::BufferUsageFlagBits aBufferType,
            vk::MemoryPropertyFlags aMemoryFlags = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        void Destroy();
        
        void* GetWriteLocation() const;
        const Buffer& GetBuffer() const;
        vk::DescriptorBufferInfo GetDescriptorBufferInfo() const;
        
        void TransitionBuffer(vk::CommandBuffer aCommandBuffer,vk::AccessFlags aDstAccessFlags);
        
        const std::vector<vk::DescriptorBufferInfo>& GetAllDescriptorBufferInfos() const;
    private:
        
        uint32_t mySize{};
        vk::BufferUsageFlags myUsageFlags{};
        
        std::vector<Vulkan::Buffer> myBuffers;
        std::vector<void*> myWriteLocations;
        std::vector<vk::DescriptorBufferInfo> myDescriptorBufferInfos;
        std::vector<vk::AccessFlags> myAccessFlags;
    };
}
