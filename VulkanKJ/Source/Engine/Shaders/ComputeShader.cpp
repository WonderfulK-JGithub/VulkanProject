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

void Vulkan::ComputeShader::SetPushConstantProperty(const Wonder::PushConstantProperty& aPushConstantProperty)
{
    for (uint32_t i = 0; i < myPushConstants.size(); ++i)
    {
        if (myPushConstants[i].name == aPushConstantProperty.name)
        {
            if (myPushConstants[i].info.type == ShaderReflection::PushConstantType::RenderImageIndex)
            {
                myPushConstants[i] = aPushConstantProperty;
                return;
            }
            
            LOG_WARNING("Tried to set property %s with incorrect type",aPushConstantProperty.name.c_str());
            return;
        }
    }
    
    LOG_WARNING("Tried to set property with name %s that does not exist, available properties are:(%u)",aPushConstantProperty.name.c_str(),
        myPushConstants.size());
    for (uint32_t i = 0; i < myPushConstants.size(); ++i)
    {
        LOG_WARNING("%s",aPushConstantProperty.name.c_str());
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
