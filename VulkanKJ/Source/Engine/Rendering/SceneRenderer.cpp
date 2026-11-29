#include "SceneRenderer.h"

#include "Engine.h"
#include "Vulkan/Buffer/VulkanBuffer.h"
#include "Vulkan/VkInit/Descriptors.h"
#include "AssetManagement/AssetRegistry.h"
#include "AssetManagement/ModelAsset.h"
#include "Vulkan/VkInit/PipelineLayout.h"

namespace SceneRenderer
{
    static vk::DescriptorPool localGlobalDescriptorPool;
	static vk::DescriptorPool localModelInstanceDescriptorPool;
}

void SceneRenderer::CreateSceneImageInfo(SceneImageInfo& aInfoOut,RenderImage& aFinalRenderImage, const vk::Extent2D aSize)
{
	aInfoOut.finalRenderImage = &aFinalRenderImage;
	aInfoOut.depthImage.Init(aSize.width,aSize.height,vk::Format::eD32Sfloat,true);
	aInfoOut.intermediateImage.Init(aSize.width,aSize.height,vk::Format::eB8G8R8A8Unorm,false);
	
	aInfoOut.idSelectionImage.Init(aSize.width,aSize.height,vk::Format::eR32Uint,false);
	
	aInfoOut.cubemapStage.AddRenderImage(aInfoOut.intermediateImage);
	aInfoOut.cubemapStage.CreateFrameBuffers(Vulkan::RenderStageType::Cubemap,aSize);
	
	aInfoOut.forwardStage.AddRenderImage(aInfoOut.intermediateImage);
	aInfoOut.forwardStage.AddRenderImage(aInfoOut.depthImage);
	aInfoOut.forwardStage.CreateFrameBuffers(Vulkan::RenderStageType::Forward,aSize);
	
	aInfoOut.idStage.AddRenderImage(aInfoOut.idSelectionImage);
	aInfoOut.idStage.AddRenderImage(aInfoOut.depthImage);
	aInfoOut.idStage.CreateFrameBuffers(Vulkan::RenderStageType::IdSelection,aSize);
	
	aInfoOut.selectionStage.AddRenderImage(aInfoOut.intermediateImage);
	aInfoOut.selectionStage.CreateFrameBuffers(Vulkan::RenderStageType::FullscreenOffscreen,aSize);
	
	aInfoOut.copyStage.AddRenderImage(aFinalRenderImage);
	aInfoOut.copyStage.CreateFrameBuffers(aFinalRenderImage.IsSwapchainImage() ? Vulkan::RenderStageType::FullscreenSwapchain :
		Vulkan::RenderStageType::FullscreenOffscreen,aSize);
}

void SceneRenderer::CreateSceneObjectInfo(SceneObjectInfo& aInfoOut)
{
	aInfoOut.cameraDataBuffer.Init(sizeof(VkInit::CameraData),vk::BufferUsageFlagBits::eUniformBuffer);
	aInfoOut.instanceBuffer.Init(sizeof(VkInit::ModelInstance) * 1024,vk::BufferUsageFlagBits::eStorageBuffer);
	aInfoOut.lineVertexBuffer.Init(sizeof(Vulkan::LineVertex) * MAX_LINE_COUNT * 2,vk::BufferUsageFlagBits::eVertexBuffer);
	
	aInfoOut.descriptorSetCollection.globalDescriptorSet.Init(localGlobalDescriptorPool,
		VkInit::GetDescriptorSetLayout(VkInit::DescriptorLayoutType::Camera));
	aInfoOut.descriptorSetCollection.modelInstanceDescriptorSet.Init(localModelInstanceDescriptorPool,
		VkInit::GetDescriptorSetLayout(VkInit::DescriptorLayoutType::ModelInstance));
	
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.globalDescriptorSet,aInfoOut.cameraDataBuffer,
		vk::DescriptorType::eUniformBuffer,0);
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.modelInstanceDescriptorSet,aInfoOut.instanceBuffer,
		vk::DescriptorType::eStorageBuffer,0);
}

void SceneRenderer::DestroySceneImageInfo(SceneImageInfo& aInfoOut)
{
	aInfoOut.cubemapStage.Destroy();
	aInfoOut.forwardStage.Destroy();
	aInfoOut.copyStage.Destroy();
	aInfoOut.idStage.Destroy();
	aInfoOut.selectionStage.Destroy();
	
	aInfoOut.intermediateImage.Destroy();
	aInfoOut.idSelectionImage.Destroy();
	aInfoOut.depthImage.Destroy();
}

void SceneRenderer::DestroySceneObjectInfo(SceneObjectInfo& aInfoOut)
{
	aInfoOut.descriptorWriter.Reset();
	
	aInfoOut.cameraDataBuffer.Destroy();
	aInfoOut.instanceBuffer.Destroy();
	aInfoOut.lineVertexBuffer.Destroy();
}

void SceneRenderer::Init()
{
	Engine& engine = Engine::GetInstance();
	
	{
		VkInit::DescriptorSetLayoutData input;
		input.count = 1;
		input.types.push_back(vk::DescriptorType::eUniformBuffer);
		localGlobalDescriptorPool = VkInit::MakeDescriptorPool(engine.GetLogicalDevice(), 100, input);
	}
	
	{
		VkInit::DescriptorSetLayoutData input;
		input.count = 1;
		input.types.push_back(vk::DescriptorType::eStorageBuffer);
		localModelInstanceDescriptorPool = VkInit::MakeDescriptorPool(engine.GetLogicalDevice(), 100, input);
	}
}

void SceneRenderer::Destroy()
{
	Engine::GetInstance().GetLogicalDevice().destroyDescriptorPool(localGlobalDescriptorPool);
	Engine::GetInstance().GetLogicalDevice().destroyDescriptorPool(localModelInstanceDescriptorPool);
}

void SceneRenderer::Render(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,SceneObjectInfo& aObjectInfo)
{
	Internal::Prepare(aCommandBuffer,aObjectInfo);
	Internal::RenderId(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::RenderCubemap(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::RenderForward(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::RenderSelection(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::CopyToFinalImage(aCommandBuffer,aImageInfo,aObjectInfo);
}

void SceneRenderer::Internal::Prepare(vk::CommandBuffer aCommandBuffer,SceneObjectInfo& aObjectInfo)
{
	{
		memcpy(aObjectInfo.cameraDataBuffer.GetWriteLocation(), &aObjectInfo.cameraData, sizeof(aObjectInfo.cameraData));
	}
	
	memcpy(aObjectInfo.lineVertexBuffer.GetWriteLocation(), aObjectInfo.linePoints.data(), sizeof(Vulkan::LineVertex) * aObjectInfo.linePoints.size());
	
	const vk::Buffer vertexBuffer[]{ aObjectInfo.lineVertexBuffer.GetBuffer().buffer };
	vk::DeviceSize offsets[]{ 0 };
	aCommandBuffer.bindVertexBuffers(1, 1, vertexBuffer, offsets);
	
	auto& instanceMap = aObjectInfo.instances.GetInstances();
	
	aObjectInfo.entityIDs.clear();
	
	size_t startInstance = 0;
	for (uint32_t i = 0; i < instanceMap.size(); ++i)
	{
		const size_t batchSize = instanceMap.data()[i].instances.size();
		
		if (batchSize > 0)
		{
			void* dst = static_cast<char*>(aObjectInfo.instanceBuffer.GetWriteLocation()) + startInstance * sizeof(VkInit::ModelInstance);
			memcpy(dst, instanceMap.data()[i].instances.data(), 
				batchSize * sizeof(VkInit::ModelInstance));
			startInstance += batchSize;
			
			auto& entities = instanceMap.data()[i].entities;
			
			aObjectInfo.entityIDs.insert(aObjectInfo.entityIDs.end(),entities.begin(), entities.end());
		}
		
	}
	
	aObjectInfo.descriptorWriter.UpdateDescriptorSets();
}

void SceneRenderer::Internal::RenderCubemap(const vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,
	const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.intermediateImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.cubemapStage.StartRenderPass(aCommandBuffer,VkInit::GetRenderPass(Vulkan::RenderStageType::Cubemap),
		Vulkan::GetAllResolutions().at(aImageInfo.resolutionId));
	
	Wonder::MaterialAsset& cubemapMaterial = Wonder::GetMaterialRegistry().AccessAssetFromID(aObjectInfo.cubemapMaterial);
	
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);

	cubemapMaterial.Bind(aCommandBuffer,aImageInfo.resolutionId);
	aCommandBuffer.draw(6, 1, 0, 0);

	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::RenderForward(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo,
	const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.depthImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.forwardStage.StartRenderPass(aCommandBuffer,VkInit::GetRenderPass(Vulkan::RenderStageType::Forward),
		Vulkan::GetAllResolutions().at(aImageInfo.resolutionId));

	auto& instanceMap = aObjectInfo.instances.GetInstances();
	
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);

	uint32_t startInstance = 0;
	
	auto& materials = Wonder::GetMaterialRegistry().AccessAssetMap();
	for (uint32_t i = 0; i < instanceMap.size(); ++i)
	{
		const uint32_t instanceCount = static_cast<uint32_t>(instanceMap.data()[i].instances.size());
		
		if (instanceCount == 0)
		{
			continue;
		}

		Vulkan::MeshId meshId = instanceMap.dataKeys()[i].meshId;

		auto drawInfo = Vulkan::MeshPool::GetInstance().GetVertexDrawInfo(meshId);

		Wonder::MaterialAsset& material = materials.data()[instanceMap.dataKeys()[i].materialIndex];
		material.Bind(aCommandBuffer,aImageInfo.resolutionId);

		aCommandBuffer.drawIndexed(drawInfo.indexCount, instanceCount, drawInfo.firstIndex, drawInfo.vertexOffset, startInstance);
	
		startInstance += instanceCount;
	}
	
	if (aObjectInfo.linePoints.empty() == false)
	{
		Wonder::GetMaterialRegistry().AccessAssetFromID(Wonder::LINE_MATERIAL).Bind(aCommandBuffer,aImageInfo.resolutionId);
		aCommandBuffer.draw(static_cast<uint32_t>(aObjectInfo.linePoints.size()),1,0,0);
	}
	

	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::RenderId(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo, const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.depthImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.idSelectionImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.idStage.StartRenderPass(aCommandBuffer,VkInit::GetRenderPass(Vulkan::RenderStageType::IdSelection),
		Vulkan::GetAllResolutions().at(aImageInfo.resolutionId));

	auto& instanceMap = aObjectInfo.instances.GetInstances();
	
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);

	uint32_t startInstance = 0;
	
	auto& materials = Wonder::GetMaterialRegistry().AccessAssetMap();
	Wonder::MaterialAsset& idMaterial = materials.at(Wonder::ID_MODEL_MATERIAL);
	idMaterial.Bind(aCommandBuffer,aImageInfo.resolutionId);
	for (uint32_t i = 0; i < instanceMap.size(); ++i)
	{
		const uint32_t instanceCount = static_cast<uint32_t>(instanceMap.data()[i].instances.size());
		
		if (instanceCount == 0)
		{
			continue;
		}

		Vulkan::MeshId meshId = instanceMap.dataKeys()[i].meshId;

		auto drawInfo = Vulkan::MeshPool::GetInstance().GetVertexDrawInfo(meshId);

		aCommandBuffer.drawIndexed(drawInfo.indexCount, instanceCount, drawInfo.firstIndex, drawInfo.vertexOffset, startInstance);
	
		startInstance += instanceCount;
	}

	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::RenderSelection(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo,
	const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.idSelectionImage.TransitionToResource(aCommandBuffer);
	aImageInfo.intermediateImage.TransitionToTarget(aCommandBuffer);
	
	aImageInfo.selectionStage.StartRenderPass(aCommandBuffer,VkInit::GetRenderPass(Vulkan::RenderStageType::FullscreenOffscreen),
		Vulkan::GetAllResolutions().at(aImageInfo.resolutionId));
	
	auto& materials = Wonder::GetMaterialRegistry().AccessAssetMap();
	Wonder::MaterialAsset& selectionMaterial = materials.at(Wonder::SELECTION_FULLSCREEN_MATERIAL);
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);
		
	selectionMaterial.RemoveRenderImages();
	selectionMaterial.AddRenderImage(aImageInfo.idSelectionImage.GetRenderImageId(Engine::GetInstance().GetCurrentSwapchainIndex()));
	
	selectionMaterial.Bind(aCommandBuffer,aImageInfo.resolutionId);
	
	aCommandBuffer.draw(6, 1, 0, 0);
	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::CopyToFinalImage(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.intermediateImage.TransitionToResource(aCommandBuffer);
	
	auto& engine = Engine::GetInstance();
	if (aImageInfo.finalRenderImage->IsSwapchainImage())
	{
		aImageInfo.copyStage.StartRenderPass(aCommandBuffer,VkInit::GetRenderPass(Vulkan::RenderStageType::FullscreenSwapchain),
			Vulkan::GetAllResolutions().at(aImageInfo.resolutionId));
		
		auto& material = Wonder::GetMaterialRegistry().AccessAssetFromID(Wonder::FULLSCREEN_COPY_SWAPCHAIN);
		
		Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);
		
		material.RemoveRenderImages();
		material.AddRenderImage(aImageInfo.intermediateImage.GetRenderImageId(engine.GetCurrentSwapchainIndex()));
		material.Bind(aCommandBuffer,aImageInfo.resolutionId);
	}
	else
	{
		aImageInfo.copyStage.StartRenderPass(aCommandBuffer,VkInit::GetRenderPass(Vulkan::RenderStageType::FullscreenOffscreen),
			Vulkan::GetAllResolutions().at(aImageInfo.resolutionId));
		
		auto& material = Wonder::GetMaterialRegistry().AccessAssetFromID(Wonder::FULLSCREEN_COPY_OFFSCREEN);
		
		Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);
		
		material.RemoveRenderImages();
		material.AddRenderImage(aImageInfo.intermediateImage.GetRenderImageId(engine.GetCurrentSwapchainIndex()));
		material.Bind(aCommandBuffer,aImageInfo.resolutionId);
	}
	
	aCommandBuffer.draw(6, 1, 0, 0);
	aCommandBuffer.endRenderPass();
}

