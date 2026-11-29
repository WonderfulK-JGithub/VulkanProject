#pragma once
#include <vulkan/vulkan.hpp>

namespace Vulkan
{
    enum class DepthStencilType
    {
        WriteLessOrEqual,
        ReadLessOrEqual,
    };
    
    vk::PipelineDepthStencilStateCreateInfo GetDepthStencilInfo(DepthStencilType aType);
}
