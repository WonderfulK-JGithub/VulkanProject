#include "MaterialAsset.h"

#include "AssetRegistry.h"
#include "Engine.h"
#include "ID/IdFunctions.h"
#include "Property/PropertySaveAndLoadFunctions.h"
#include "Shaders/Shaders.h"
#include "Util/FileManagement/Settings.h"
#include "Vulkan/VkInit/PipelineLayout.h"

void Wonder::MaterialAsset::Init(const nlohmann::json& aJson)
{
    myId.id = aJson[ID_JSON_KEY];
    
    myVertexShaderName = Tga::StringRegistry::RegisterOrGetString(aJson["myVertexShaderName"]);
    myFragmentShaderName = Tga::StringRegistry::RegisterOrGetString(aJson["myFragmentShaderName"]);

    if (aJson.contains("myPushConstants"))
    {
        for (auto& pushConstantJson : aJson["myPushConstants"])
        {
            PushConstantProperty pushConstant;
            pushConstant.name = pushConstantJson["name"];
            pushConstant.info.type = pushConstantJson["type"].get<ShaderReflection::PushConstantType>();

            switch (pushConstant.info.type)
            {
                case ShaderReflection::PushConstantType::TextureIndex:
                {
                    TextureId textureId{pushConstantJson["data"]};
                    std::copy_n(reinterpret_cast<char*>(&textureId),sizeof(textureId),pushConstant.info.data.data());
                }
                    break;
                case ShaderReflection::PushConstantType::RenderImageIndex:
                {
                    RenderImageId renderImageId{pushConstantJson["data"]};
                    std::copy_n(reinterpret_cast<char*>(&renderImageId),sizeof(renderImageId),pushConstant.info.data.data());
                }
                    break;
                case ShaderReflection::PushConstantType::Float:
                {
                    float value{pushConstantJson["data"]};
                    std::copy_n(reinterpret_cast<char*>(&value),sizeof(float),pushConstant.info.data.data());
                }
                break;
                case ShaderReflection::PushConstantType::Vector2:
                {
                    glm::vec2 value{};
                    LoadProperty(value,pushConstantJson,"data");
                    std::copy_n(reinterpret_cast<char*>(&value),sizeof(glm::vec2),pushConstant.info.data.data());
                }
                break;
                case ShaderReflection::PushConstantType::Vector3:
                {
                    glm::vec3 value{};
                    LoadProperty(value,pushConstantJson,"data");
                    std::copy_n(reinterpret_cast<char*>(&value),sizeof(glm::vec3),pushConstant.info.data.data());
                }
                break;
                case ShaderReflection::PushConstantType::Color:
                {
                    glm::vec4 value{};
                    LoadProperty(value,pushConstantJson,"data");
                    std::copy_n(reinterpret_cast<char*>(&value),sizeof(glm::vec4),pushConstant.info.data.data());
                }
                break;
            }
            
            myPushConstants.emplace_back(pushConstant);
        }
    }
    
    AdjustMaterialPushConstantsToReflection();
    
    SetRenderStage(aJson["myRenderStage"].get<Vulkan::RenderStageType>());
    myMaterialType = aJson["myMaterialType"].get<MaterialType>();
    
    Build();
}

void Wonder::MaterialAsset::SaveToJson(nlohmann::json& aJson)
{
    aJson[ID_JSON_KEY] = myId.id;
    aJson[NAME_JSON_KEY] = GetMaterialRegistry().GetNameFromID(myId);
    
    aJson["myVertexShaderName"] = myVertexShaderName.GetString();
    aJson["myFragmentShaderName"] = myFragmentShaderName.GetString();

    aJson["myPushConstants"] = nlohmann::json::array();
    
    if (myPushConstants.empty() == false)
    {
        aJson["myPushConstants"] = nlohmann::json::array();
        for (auto& pushConstant : myPushConstants)
        {
            nlohmann::json pushConstantJson;
            pushConstantJson["name"] = pushConstant.name.c_str();
            pushConstantJson["type"] = pushConstant.info.type;

            switch (pushConstant.info.type)
            {
                case ShaderReflection::PushConstantType::TextureIndex:
                {
                    pushConstantJson["data"] = 
                        reinterpret_cast<TextureId*>(pushConstant.info.data.data())->id;
                }
                break;
                case ShaderReflection::PushConstantType::RenderImageIndex:
                {
                    pushConstantJson["data"] = 
                        *reinterpret_cast<RenderImageId*>(pushConstant.info.data.data());
                }
                break;
                case ShaderReflection::PushConstantType::Float:
                {
                    pushConstantJson["data"] = 
                        *reinterpret_cast<float*>(pushConstant.info.data.data());
                }
                break;
                case ShaderReflection::PushConstantType::Vector2:
                {
                    SaveProperty(*reinterpret_cast<glm::vec2*>(pushConstant.info.data.data()),pushConstantJson,"data");
                }
                break;
                case ShaderReflection::PushConstantType::Vector3:
                {
                    SaveProperty(*reinterpret_cast<glm::vec3*>(pushConstant.info.data.data()),pushConstantJson,"data");
                }
                break;
                case ShaderReflection::PushConstantType::Color:
                {
                    SaveProperty(*reinterpret_cast<glm::vec4*>(pushConstant.info.data.data()),pushConstantJson,"data");
                }
                break;
            }
            
            aJson["myPushConstants"].emplace_back(pushConstantJson);
        }
    }
    
    aJson["myRenderStage"] = myRenderStage;
    aJson["myMaterialType"] = myMaterialType;
}

void Wonder::MaterialAsset::CopyFromOther(const MaterialAsset& aOther)
{
    myVertexShaderName = aOther.myVertexShaderName;
    myFragmentShaderName = aOther.myFragmentShaderName;
    myPushConstants = aOther.myPushConstants;
    myMaterialType = aOther.myMaterialType;
    SetRenderStage(aOther.myRenderStage);
}

void Wonder::MaterialAsset::AdjustMaterialPushConstantsToReflection()
{
    if (myFragmentShaderName.IsEmpty())
    {
        return;
    }
    
    Goose::MappedVector<std::string,ShaderReflection::PushConstantInfo> actualPushConstants = 
        ShaderReflection::GetShaderReflectionInfo(Vulkan::GetAllFragmentNamesAndPaths().at(myFragmentShaderName)).pushConstantsInfo;

    AdjustPushConstantsToReflection(actualPushConstants,myPushConstants);
}

void Wonder::MaterialAsset::InitEngine(const MaterialId aId)
{
    myId = aId;
}

void Wonder::MaterialAsset::AddTexture(const Wonder::TextureId aTextureId)
{
    PushConstantProperty pushConstant;
    pushConstant.info.type = ShaderReflection::PushConstantType::TextureIndex;
    pushConstant.SetData(aTextureId);
    myPushConstants.emplace_back(pushConstant);
}

void Wonder::MaterialAsset::AddRenderImage(const RenderImageId aImageId)
{
    PushConstantProperty pushConstant;
    pushConstant.info.type = ShaderReflection::PushConstantType::RenderImageIndex;
    pushConstant.SetData(aImageId);
    myPushConstants.emplace_back(pushConstant);
}

void Wonder::MaterialAsset::RemoveRenderImages()
{
    for (uint32_t i = 0; i < myPushConstants.size(); ++i)
    {
        if (myPushConstants[i].info.type == ShaderReflection::PushConstantType::RenderImageIndex)
        {
            myPushConstants.erase(myPushConstants.begin() + i);
            i--;
        }
    }
}

void Wonder::MaterialAsset::SetPushConstantProperty(const PushConstantProperty& aPushConstantProperty)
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
    
    LOG_WARNING("Tried to set property with name %s that does not exist, available properties are:",aPushConstantProperty.name.c_str());
    for (uint32_t i = 0; i < myPushConstants.size(); ++i)
    {
        LOG_WARNING("%s",aPushConstantProperty.name.c_str());
    }
}

Tga::StringId& Wonder::MaterialAsset::AccessVertexShaderName()
{
    return myVertexShaderName;
}

Tga::StringId& Wonder::MaterialAsset::AccessFragmentShaderName()
{
    return myFragmentShaderName;
}

std::vector<Wonder::PushConstantProperty>& Wonder::MaterialAsset::AccessPushConstants()
{
    return myPushConstants;
}

Vulkan::DepthStencilType& Wonder::MaterialAsset::AccessDepthStencilType()
{
    return myDepthStencilType;
}

Wonder::MaterialType Wonder::MaterialAsset::GetMaterialType() const
{
    return myMaterialType;
}

void Wonder::MaterialAsset::SetRenderStage(const Vulkan::RenderStageType aRenderStage)
{
    myRenderStage = aRenderStage;
    myGraphicsPipelineLayout = Vulkan::GetPipelineLayout(Vulkan::PipelineLayoutType::DefaultPipeline);
}

void Wonder::MaterialAsset::SetMaterialType(const MaterialType& aMaterialType)
{
    myMaterialType = aMaterialType;
}

void Wonder::MaterialAsset::Build()
{
    myPipeline = CreatePipeline({});
}

void Wonder::MaterialAsset::Bind(const vk::CommandBuffer aCommandBuffer) const
{
    aCommandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics,myPipeline);

    std::vector<char> uploadPushConstantData;
    AssignPushConstantData(myPushConstants, uploadPushConstantData);
    
    if (uploadPushConstantData.empty() == false)
    {
        aCommandBuffer.pushConstants(myGraphicsPipelineLayout,vk::ShaderStageFlagBits::eFragment,0,
        static_cast<uint32_t>(uploadPushConstantData.size()),uploadPushConstantData.data());//
    }
}

vk::Pipeline Wonder::MaterialAsset::CreatePipeline(const vk::Extent2D aResolution) const
{
    Vulkan::GraphicsPipelineInBundle specification{};
    specification.device = Engine::GetInstance().GetLogicalDevice();
    specification.vertexShaderfilePath = myVertexShaderName.GetString();
    specification.fragmentShaderfilePath = myFragmentShaderName.GetString();

    specification.renderSize = aResolution;
    specification.colorFormat = Engine::GetInstance().GetSwapchainColorFormat();
    specification.depthFormat = Engine::GetInstance().GetSwapchainDepthFormat();
    specification.stage = myRenderStage;
    specification.depthStencilType = myDepthStencilType;

    switch (myMaterialType)
    {
        case MaterialType::Skybox:
        case MaterialType::Fullscreen:
            specification.vertexType = Vulkan::VertexLayoutType::Empty;
            break;
        case MaterialType::Mesh:
            specification.vertexType = Vulkan::VertexLayoutType::PosColor;
            break;
        case MaterialType::Line:
            specification.vertexType = Vulkan::VertexLayoutType::Line;
            break;
    }
    
    specification.layout = myGraphicsPipelineLayout;
    
    return Vulkan::MakeGraphicsPipeline(specification);
}

void Wonder::MaterialAsset::Destroy()
{
    vk::Device logicalDevice = Engine::GetInstance().GetLogicalDevice(); 
    logicalDevice.destroyPipeline(myPipeline);
    myPipeline = nullptr;
    
    myPushConstants.clear();
}

vk::PipelineLayout Wonder::MaterialAsset::GetPipelineLayout() const
{
    return myGraphicsPipelineLayout;
}
