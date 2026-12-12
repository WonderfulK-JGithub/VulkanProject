#pragma once
#include "Util/StringRegistry.h"
#include "Vulkan/VkInit/PipelineLayout.h"

namespace Vulkan
{
    class ComputeShader
    {
    public:
        void Initialize(Tga::StringId aShader,PipelineLayoutType aPipelineType);
        void Bind(vk::CommandBuffer aCommandBuffer) const;
        
        void Destroy();
    private:
        vk::Pipeline myPipeline;
        Tga::StringId myShaderName;
    };
}


