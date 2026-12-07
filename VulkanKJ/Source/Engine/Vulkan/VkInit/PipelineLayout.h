#pragma once
#include <vulkan/vulkan.hpp>

#include "Descriptors.h"
#include "Vulkan/RenderStructs.h"

namespace Vulkan
{
    enum class PipelineLayoutType
    {
        DefaultPipeline,
        Invalid,
    };
    
    void CreatePipelineLayouts();
    void DestroyPipelineLayouts();
    
    vk::PipelineLayout GetPipelineLayout(PipelineLayoutType aPipelineLayoutType);
    
    struct DescriptorSetCollection
    {
        Vulkan::VulkanDescriptorSet globalDescriptorSet;
        Vulkan::VulkanDescriptorSet modelInstanceDescriptorSet;
        Vulkan::VulkanDescriptorSet lightDataDescriptorSet;
    };
	
    void BindPipelineLayout(vk::CommandBuffer aCommandBuffer, const DescriptorSetCollection& aDescriptorSets, PipelineLayoutType aType);
}
