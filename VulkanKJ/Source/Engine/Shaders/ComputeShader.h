#pragma once
#include "PushConstantUtil.h"
#include "Util/StringRegistry.h"
#include "Util/PostMaster/EventTypes.h"
#include "Vulkan/VkInit/PipelineLayout.h"

namespace Vulkan
{
    class ComputeShader
    {
    public:
        ComputeShader();
        ~ComputeShader();
        
        void Initialize(Tga::StringId aShader,PipelineLayoutType aPipelineType);
        void Bind(vk::CommandBuffer aCommandBuffer) const;
        
        void OnShaderRecompiled(Wonder::ShaderCompileEvent aEvent);
        void SetPushConstantProperty(const Wonder::PushConstantProperty& aPushConstantProperty);
        
        void Destroy();
    private:
        void Build();
        
        void AdjustComputePushConstantsToReflection();
        
        std::vector<Wonder::PushConstantProperty> myPushConstants;
        
        vk::Pipeline myPipeline;
        Tga::StringId myShaderName;
        PipelineLayoutType myPipelineLayoutType;
    };
}


