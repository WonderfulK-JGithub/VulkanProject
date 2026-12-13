#pragma once
#include <vulkan/vulkan.hpp>
#include <string>
#include <nlohmann/json.hpp>

#include "Vulkan/VkMesh.h"
#include "ID/IdTypes.h"
#include "Rendering/RenderImage.h"
#include "Rendering/ResolutionData.h"
#include "Shaders/ShaderReflection.h"
#include "Util/StringRegistry.h"
#include "Util/Container/FixedString.h"
#include "Shaders/PushConstantUtil.h"
#include "Vulkan/VkInit/DepthStencil.h"
#include "Vulkan/VkInit/Descriptors.h"



namespace Wonder
{
	enum class MaterialType
	{
		Skybox,
		Mesh,
		Line,
		Fullscreen,
	};
	
	inline constexpr const char* globalMaterialTypeNames[]{"Skybox","Mesh","Line","Fullscreen"};
	
	
	
	class MaterialAsset
	{
	public:	
		void Init(const nlohmann::json& aJson);
		void SaveToJson(nlohmann::json& aJson);
		
		void CopyFromOther(const MaterialAsset& aOther);
		void AdjustMaterialPushConstantsToReflection();
		
		void InitEngine(MaterialId aId);
		
		void AddTexture(Wonder::TextureId aTextureId);
		void AddRenderImage(RenderImageId aImageId);
		void RemoveRenderImages();
		
		void SetPushConstantProperty(const PushConstantProperty& aPushConstantProperty);

		Tga::StringId& AccessVertexShaderName();
		Tga::StringId& AccessFragmentShaderName();
		std::vector<PushConstantProperty>& AccessPushConstants();
		Vulkan::DepthStencilType& AccessDepthStencilType();
		
		MaterialType GetMaterialType() const;
		
		void SetRenderStage(Vulkan::RenderStageType aRenderStage);
		void SetMaterialType(const MaterialType& aMaterialType);
		
		void Build();
		void Bind(vk::CommandBuffer aCommandBuffer) const;
		vk::Pipeline CreatePipeline(vk::Extent2D aResolution) const;
		
		void Destroy();
		
		vk::PipelineLayout GetPipelineLayout() const;
	private:
		
		Tga::StringId myVertexShaderName;
		Tga::StringId myFragmentShaderName;
		
		std::vector<PushConstantProperty> myPushConstants;

		vk::PipelineLayout myGraphicsPipelineLayout;
		vk::Pipeline myPipeline;
		
		Vulkan::RenderStageType myRenderStage{};
		MaterialType myMaterialType{};
		Vulkan::DepthStencilType myDepthStencilType = Vulkan::DepthStencilType::WriteLessOrEqual;
		
		MaterialId myId;
	};
}
