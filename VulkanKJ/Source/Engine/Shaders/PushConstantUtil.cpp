#include "PushConstantUtil.h"

#include "Vulkan/Image/TextureDescriptor.h"
#include "Rendering/RenderImage.h"
#include "Rendering/SceneRenderer.h"

void Wonder::AssignPushConstantData(const std::vector<PushConstantProperty>& aPushConstantProperties,
    std::vector<char>& aOutPushConstantData)
{
    for (auto& pushConstant : aPushConstantProperties)
    {
        size_t currentSize = aOutPushConstantData.size();
        switch (pushConstant.info.type)
        {
            case ShaderReflection::PushConstantType::Padding:
            {
                uint32_t paddingAmount = *reinterpret_cast<const uint32_t*>(pushConstant.info.data.data());
                aOutPushConstantData.resize(currentSize + paddingAmount);
            }
            break;
            case ShaderReflection::PushConstantType::TextureIndex:
            {
                uint32_t textureIndex = Vulkan::TextureDescriptor::GetInstance().GetTextureIndex(pushConstant.GetData<TextureId>());
                aOutPushConstantData.resize(currentSize + sizeof(textureIndex));
                std::copy_n(reinterpret_cast<char*>(&textureIndex),sizeof(textureIndex),aOutPushConstantData.data() + currentSize);
            }
                break;
            case ShaderReflection::PushConstantType::CubemapIndex:
            {
                uint32_t cubemapIndex = Vulkan::TextureDescriptor::GetInstance().GetCubemapIndex(pushConstant.GetData<TextureId>());
                aOutPushConstantData.resize(currentSize + sizeof(cubemapIndex));
                std::copy_n(reinterpret_cast<char*>(&cubemapIndex),sizeof(cubemapIndex),aOutPushConstantData.data() + currentSize);
            }
            break;
            case ShaderReflection::PushConstantType::RenderImageIndex:
            {
                uint32_t renderImageIndex = Vulkan::TextureDescriptor::GetInstance().GetRenderImageTextureIndex(
                    SceneRenderer::GetSceneRenderImageId(pushConstant.GetData<SceneRenderer::SceneRenderImageType>()));
                aOutPushConstantData.resize(currentSize + sizeof(renderImageIndex));
                std::copy_n(reinterpret_cast<char*>(&renderImageIndex),sizeof(renderImageIndex),aOutPushConstantData.data() + currentSize);
            }
                break;
            case ShaderReflection::PushConstantType::Float:
            {
                aOutPushConstantData.resize(currentSize + sizeof(float));
                std::copy_n(pushConstant.info.data.data(),sizeof(float),aOutPushConstantData.data() + currentSize);
            }
            break;
            case ShaderReflection::PushConstantType::Vector2:
            {
                aOutPushConstantData.resize(currentSize + sizeof(glm::vec2));
                std::copy_n(pushConstant.info.data.data(),sizeof(glm::vec2),aOutPushConstantData.data() + currentSize);
            }
            break;
            case ShaderReflection::PushConstantType::Vector3:
            {
                aOutPushConstantData.resize(currentSize + sizeof(glm::vec3));
                std::copy_n(pushConstant.info.data.data(),sizeof(glm::vec3),aOutPushConstantData.data() + currentSize);
            }
            break;
            case ShaderReflection::PushConstantType::Color:
            {
                aOutPushConstantData.resize(currentSize + sizeof(glm::vec4));
                std::copy_n(pushConstant.info.data.data(),sizeof(glm::vec4),aOutPushConstantData.data() + currentSize);
            }
            break;
        }
    }
}

void Wonder::AdjustPushConstantsToReflection(Goose::MappedVector<std::string, ShaderReflection::PushConstantInfo>& aReflection,
    std::vector<PushConstantProperty>& aOutPushConstants)
{
    for (auto& pushConstant : aOutPushConstants)
    {
        if (aReflection.contains(pushConstant.name.c_str()))
        {
            ShaderReflection::PushConstantInfo& info = aReflection.at(pushConstant.name.c_str());
            if (info.type == pushConstant.info.type)
            {
                info = pushConstant.info;
            }
        }
    }
    
    aOutPushConstants.clear();

    for (uint32_t i = 0; i < aReflection.size(); ++i)
    {
        PushConstantProperty pushConstant;
        pushConstant.name = aReflection.dataKeys()[i];
        pushConstant.info = aReflection.data()[i];
        aOutPushConstants.emplace_back(pushConstant);
    }
}
