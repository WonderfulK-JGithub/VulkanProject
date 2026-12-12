#pragma once
#include <vulkan/vulkan.hpp>

#include "DepthStencil.h"
#include "../RenderStructs.h"
#include "../VkMesh.h"
#include "Util/ImGuiUtil.h"

namespace Vulkan
{
	struct GraphicsPipelineInBundle
	{
		vk::Device device;
		vk::PipelineLayout layout;
		std::string vertexShaderfilePath;
		std::string fragmentShaderfilePath;
		
		vk::Extent2D renderSize;
		vk::Format colorFormat;
		vk::Format depthFormat;

		Vulkan::RenderStageType stage;
		Vulkan::VertexLayoutType vertexType;
		Vulkan::DepthStencilType depthStencilType;
	};
	
	struct ComputePipelineInBundle
	{
		vk::Device device;
		vk::PipelineLayout layout;
		std::string computeShaderFilePath;
	};

	vk::Pipeline MakeGraphicsPipeline(const GraphicsPipelineInBundle& aSpecification);
	vk::Pipeline MakeComputePipeline(const ComputePipelineInBundle& aSpecification);

	namespace Internal
	{
		vk::PipelineInputAssemblyStateCreateInfo MakeDefaultInputAssemblyInfo();
		vk::PipelineInputAssemblyStateCreateInfo MakeLineInputAssemblyInfo();

		vk::Viewport MakeViewport(const GraphicsPipelineInBundle& aSpecification);

		vk::Rect2D MakeScissor(const GraphicsPipelineInBundle& aSpecification);

		vk::PipelineViewportStateCreateInfo MakeViewportStateInfo(const vk::Viewport& aViewport, const vk::Rect2D& aScissor);

		vk::PipelineRasterizationStateCreateInfo MakeRasterizerInfo();

		vk::PipelineShaderStageCreateInfo MakeShaderInfo(const vk::ShaderModule& aShaderModule,const vk::ShaderStageFlagBits& aStage);

		vk::PipelineMultisampleStateCreateInfo MakeMultisampleInfo();

		vk::PipelineColorBlendStateCreateInfo MakeColorBlendStateInfo(const vk::PipelineColorBlendAttachmentState& aColorBlendAttachment);
	}
	
}
