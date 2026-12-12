#include "ComputeShader.h"

#include "Engine.h"

void Vulkan::ComputeShader::Initialize(const Tga::StringId aShader, const PipelineLayoutType aPipelineType)
{
    myShaderName = aShader;
    
    Vulkan::ComputePipelineInBundle specification{};
    specification.device = Engine::GetInstance().GetLogicalDevice();
    specification.computeShaderFilePath = myShaderName.GetString();
    specification.layout = GetPipelineLayout(aPipelineType);
    
    myPipeline = Vulkan::MakeComputePipeline(specification);
}

void Vulkan::ComputeShader::Bind(const vk::CommandBuffer aCommandBuffer) const
{
    aCommandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute,myPipeline);
}

void Vulkan::ComputeShader::Destroy()
{
    vk::Device logicalDevice = Engine::GetInstance().GetLogicalDevice(); 
    logicalDevice.destroyPipeline(myPipeline);
    myPipeline = nullptr;
}
