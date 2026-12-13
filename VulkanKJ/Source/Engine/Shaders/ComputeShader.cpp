#include "ComputeShader.h"

#include "Engine.h"
#include "Shaders.h"
#include "Util/PostMaster/PostMaster.h"

Vulkan::ComputeShader::ComputeShader()
{
    PostMaster::Subscribe<Wonder::ShaderCompileEvent>({&ComputeShader::OnShaderRecompiled,this});
}

Vulkan::ComputeShader::~ComputeShader()
{
    PostMaster::UnSubscribe<Wonder::ShaderCompileEvent>({&ComputeShader::OnShaderRecompiled,this});
}

void Vulkan::ComputeShader::OnShaderRecompiled(const Wonder::ShaderCompileEvent aEvent)
{
    if (aEvent.shaderName == myShaderName)
    {
        LOG_DEBUG("Rebuilding compute shader %s", myShaderName.GetString());
        
        Engine::GetInstance().WaitForIdle();
        
        Destroy();
        Build();
    }
}

void Vulkan::ComputeShader::Initialize(const Tga::StringId aShader, const PipelineLayoutType aPipelineType)
{
    myShaderName = aShader;
    myPipelineLayoutType = aPipelineType;
    
    Build();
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

void Vulkan::ComputeShader::Build()
{
    Vulkan::ComputePipelineInBundle specification{};
    specification.device = Engine::GetInstance().GetLogicalDevice();
    specification.computeShaderFilePath = myShaderName.GetString();
    specification.layout = GetPipelineLayout(myPipelineLayoutType);
    
    myPipeline = Vulkan::MakeComputePipeline(specification);
    
    AdjustComputePushConstantsToReflection();
}

void Vulkan::ComputeShader::AdjustComputePushConstantsToReflection()
{
    if (myShaderName.IsEmpty())
    {
        return;
    }
    
    Goose::MappedVector<std::string,ShaderReflection::PushConstantInfo> actualPushConstants = 
        ShaderReflection::GetShaderReflectionInfo(Vulkan::GetAllComputeNamesAndPaths().at(myShaderName)).pushConstantsInfo;

    AdjustPushConstantsToReflection(actualPushConstants,myPushConstants);
}
