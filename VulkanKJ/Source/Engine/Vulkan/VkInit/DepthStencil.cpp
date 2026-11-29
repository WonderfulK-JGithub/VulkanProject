#include "DepthStencil.h"

vk::PipelineDepthStencilStateCreateInfo Vulkan::GetDepthStencilInfo(DepthStencilType aType)
{
    vk::PipelineDepthStencilStateCreateInfo depthInfo{};
    
    switch (aType)
    {
        case DepthStencilType::WriteLessOrEqual:
        {
            depthInfo.flags = vk::PipelineDepthStencilStateCreateFlags();
            depthInfo.depthTestEnable = true;
            depthInfo.depthWriteEnable = true;
            depthInfo.depthCompareOp = vk::CompareOp::eLessOrEqual;
            depthInfo.depthBoundsTestEnable = false;
            depthInfo.stencilTestEnable = false;
        }
        break;
        case DepthStencilType::ReadLessOrEqual:
        {
            depthInfo.flags = vk::PipelineDepthStencilStateCreateFlags();
            depthInfo.depthTestEnable = true;
            depthInfo.depthWriteEnable = false;
            depthInfo.depthCompareOp = vk::CompareOp::eLessOrEqual;
            depthInfo.depthBoundsTestEnable = false;
            depthInfo.stencilTestEnable = false;
        }
            break;
    }
    
    return depthInfo;
}
