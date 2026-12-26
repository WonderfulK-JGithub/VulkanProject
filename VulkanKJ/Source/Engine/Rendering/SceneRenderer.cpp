#include "SceneRenderer.h"

#include "Engine.h"
#include "Vulkan/Buffer/VulkanBuffer.h"
#include "Vulkan/VkInit/Descriptors.h"
#include "AssetManagement/AssetRegistry.h"
#include "AssetManagement/ModelAsset.h"
#include "Math/Conversions.h"
#include "Shaders/ComputeShader.h"
#include "Vulkan/VkInit/PipelineLayout.h"

namespace SceneRenderer
{
    static vk::DescriptorPool localGlobalDescriptorPool;
	static vk::DescriptorPool localModelInstanceDescriptorPool;
	static vk::DescriptorPool localLightDataDescriptorPool;
	
	static Vulkan::ComputeShader localClusterCreationShader;
	static Vulkan::ComputeShader localClusterLightAssignShader;
	static SceneImageInfo* localCurrentSceneImageInfo = nullptr;
}

void SceneRenderer::CreateSceneImageInfo(SceneImageInfo& aInfoOut,RenderImage& aFinalRenderImage, const vk::Extent2D aSize)
{
	aInfoOut.finalRenderImage = &aFinalRenderImage;
	aInfoOut.depthImage.Init(aSize.width,aSize.height,vk::Format::eD32Sfloat,true);
	aInfoOut.intermediateImage.Init(aSize.width,aSize.height,vk::Format::eB8G8R8A8Unorm,false);
	
	aInfoOut.idSelectionImage.Init(aSize.width,aSize.height,vk::Format::eR32Uint,false);
	
	aInfoOut.prePassStage.AddRenderImage(aInfoOut.depthImage);
	aInfoOut.prePassStage.CreateFrameBuffers(Vulkan::RenderStageType::Prepass,aSize);
	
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
	
	aInfoOut.resolution = aSize;
}

void SceneRenderer::CreateSceneObjectInfo(SceneObjectInfo& aInfoOut)
{
	aInfoOut.cameraDataBuffer.Init(sizeof(Vulkan::CameraData),vk::BufferUsageFlagBits::eUniformBuffer);
	aInfoOut.instanceBuffer.Init(sizeof(Vulkan::ModelInstance) * 1024,vk::BufferUsageFlagBits::eStorageBuffer);
	aInfoOut.lineVertexBuffer.Init(sizeof(Vulkan::LineVertex) * MAX_LINE_COUNT * 2,vk::BufferUsageFlagBits::eVertexBuffer);
	
	aInfoOut.lightDataBuffer.Init(sizeof(Vulkan::LightData),vk::BufferUsageFlagBits::eUniformBuffer);
	aInfoOut.pointLightBuffer.Init(sizeof(Vulkan::PointLightInstance) * 512,vk::BufferUsageFlagBits::eStorageBuffer);
	
	vk::MemoryPropertyFlags clusterFlags = vk::MemoryPropertyFlagBits::eDeviceLocal | vk::MemoryPropertyFlagBits::eHostVisible;
	aInfoOut.clusterBuffer.Init(sizeof(Vulkan::ClusterCell) * Vulkan::NUMBER_OF_CLUSTERS,vk::BufferUsageFlagBits::eStorageBuffer,clusterFlags);
	aInfoOut.pointLightIndexBuffer.Init(sizeof(uint32_t) * Vulkan::MAX_LIGHTS_PER_CLUSTER * Vulkan::NUMBER_OF_CLUSTERS,
		vk::BufferUsageFlagBits::eStorageBuffer,clusterFlags);
	aInfoOut.lightGrid.Init(sizeof(Vulkan::LightGridCell) * Vulkan::NUMBER_OF_CLUSTERS,vk::BufferUsageFlagBits::eStorageBuffer,clusterFlags);
	
	aInfoOut.descriptorSetCollection.cameraDescriptorSet.Init(localGlobalDescriptorPool,
		Vulkan::GetDescriptorSetLayout(Vulkan::DescriptorLayoutType::Camera));
	aInfoOut.descriptorSetCollection.modelInstanceDescriptorSet.Init(localModelInstanceDescriptorPool,
		Vulkan::GetDescriptorSetLayout(Vulkan::DescriptorLayoutType::ModelInstance));
	aInfoOut.descriptorSetCollection.lightDataDescriptorSet.Init(localLightDataDescriptorPool,
		Vulkan::GetDescriptorSetLayout(Vulkan::DescriptorLayoutType::Light));
	aInfoOut.descriptorSetCollection.clusterDescriptorSet.Init(localLightDataDescriptorPool,
		Vulkan::GetDescriptorSetLayout(Vulkan::DescriptorLayoutType::Cluster));
	
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.cameraDescriptorSet,aInfoOut.cameraDataBuffer,
		vk::DescriptorType::eUniformBuffer,0);
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.modelInstanceDescriptorSet,aInfoOut.instanceBuffer,
		vk::DescriptorType::eStorageBuffer,0);
	
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.lightDataDescriptorSet,aInfoOut.lightDataBuffer,
		vk::DescriptorType::eUniformBuffer,0);
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.lightDataDescriptorSet,aInfoOut.pointLightBuffer,
		vk::DescriptorType::eStorageBuffer,1);
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.lightDataDescriptorSet,aInfoOut.lightGrid,
		vk::DescriptorType::eStorageBuffer,2);
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.lightDataDescriptorSet,aInfoOut.pointLightIndexBuffer,
		vk::DescriptorType::eStorageBuffer,3);
	
	aInfoOut.descriptorWriter.AddDescriptorInfo(aInfoOut.descriptorSetCollection.clusterDescriptorSet,aInfoOut.clusterBuffer,
		vk::DescriptorType::eStorageBuffer,0);
	
	aInfoOut.needsClusterGeneration.resize(Engine::GetInstance().GetSwapchainFrames().size(),true);
}

void SceneRenderer::DestroySceneImageInfo(SceneImageInfo& aInfoOut)
{
	aInfoOut.cubemapStage.Destroy();
	aInfoOut.prePassStage.Destroy();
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
	
	aInfoOut.lightDataBuffer.Destroy();
	aInfoOut.pointLightBuffer.Destroy();
	
	aInfoOut.clusterBuffer.Destroy();
	aInfoOut.pointLightIndexBuffer.Destroy();
	aInfoOut.lightGrid.Destroy();
}

void SceneRenderer::ClearObjectInfoContainers(SceneObjectInfo& aObjectInfo)
{
	aObjectInfo.instances.ClearInstances();
	aObjectInfo.pointLights.clear();
	aObjectInfo.linePoints.clear();
}

RenderImageId SceneRenderer::GetSceneRenderImageId(const SceneRenderImageType aType)
{
	switch (aType)
	{
		case SceneRenderImageType::DepthBuffer:
			return localCurrentSceneImageInfo->depthImage.GetRenderImageId(Engine::GetInstance().GetCurrentSwapchainIndex());
		case SceneRenderImageType::IntermediateTarget:
			return localCurrentSceneImageInfo->intermediateImage.GetRenderImageId(Engine::GetInstance().GetCurrentSwapchainIndex());
		case SceneRenderImageType::IdImage:
			return localCurrentSceneImageInfo->idSelectionImage.GetRenderImageId(Engine::GetInstance().GetCurrentSwapchainIndex());
	}
	
	return {};
}

void SceneRenderer::Init()
{
	Engine& engine = Engine::GetInstance();
	
	{
		Vulkan::DescriptorSetLayoutData input;
		input.count = 1;
		input.types.push_back(vk::DescriptorType::eUniformBuffer);
		localGlobalDescriptorPool = Vulkan::MakeDescriptorPool(engine.GetLogicalDevice(), 100, input);
	}
	
	{
		Vulkan::DescriptorSetLayoutData input;
		input.count = 1;
		input.types.push_back(vk::DescriptorType::eStorageBuffer);
		localModelInstanceDescriptorPool = Vulkan::MakeDescriptorPool(engine.GetLogicalDevice(), 100, input);
	}
	
	{
		Vulkan::DescriptorSetLayoutData input;
		input.count = 2;
		input.types.push_back(vk::DescriptorType::eUniformBuffer);
		input.types.push_back(vk::DescriptorType::eStorageBuffer);
		localLightDataDescriptorPool = Vulkan::MakeDescriptorPool(engine.GetLogicalDevice(), 100, input);
	}
	
	localClusterCreationShader.Initialize("ClusterCreation.comp"_tgaid,Vulkan::PipelineLayoutType::ClusterComputePipeline);
	localClusterLightAssignShader.Initialize("ClusterLightAssign.comp"_tgaid,Vulkan::PipelineLayoutType::ClusterComputePipeline);
	
	localClusterLightAssignShader.SetPushConstantProperty(Wonder::PushConstantProperty("depthBufferIndex",
		ShaderReflection::PushConstantType::RenderImageIndex,SceneRenderImageType::DepthBuffer));
}

void SceneRenderer::Destroy()
{
	Engine::GetInstance().GetLogicalDevice().destroyDescriptorPool(localGlobalDescriptorPool);
	Engine::GetInstance().GetLogicalDevice().destroyDescriptorPool(localModelInstanceDescriptorPool);
	Engine::GetInstance().GetLogicalDevice().destroyDescriptorPool(localLightDataDescriptorPool);
	
	localClusterCreationShader.Destroy();
	localClusterLightAssignShader.Destroy();
}

void SceneRenderer::Render(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,SceneObjectInfo& aObjectInfo)
{
	localCurrentSceneImageInfo = &aImageInfo;
	
	Internal::SetUpViewportAndScissor(aCommandBuffer,aImageInfo);
	
	Internal::Prepare(aCommandBuffer,aObjectInfo);
	Internal::RenderPrePass(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::RenderId(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::RenderCubemap(aCommandBuffer,aImageInfo,aObjectInfo);
	Internal::GenerateCluster(aCommandBuffer,aImageInfo,aObjectInfo);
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
	
	Vulkan::LightData lightData{};
	Wonder::AccessVec3(lightData.directionalLightColor) = aObjectInfo.lightSettings.directionalLightColor;
	Wonder::AccessVec3(lightData.directionalLightDirection) = glm::normalize(aObjectInfo.lightSettings.directionalLightDirection);
	lightData.numPointLights = static_cast<uint32_t>(aObjectInfo.pointLights.size());
	
	memcpy(aObjectInfo.lightDataBuffer.GetWriteLocation(), &lightData, sizeof(lightData));
	
	memcpy(aObjectInfo.pointLightBuffer.GetWriteLocation(), aObjectInfo.pointLights.data(), sizeof(Vulkan::PointLightInstance) * aObjectInfo.pointLights.size());
	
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
			void* dst = static_cast<char*>(aObjectInfo.instanceBuffer.GetWriteLocation()) + startInstance * sizeof(Vulkan::ModelInstance);
			memcpy(dst, instanceMap.data()[i].instances.data(), 
				batchSize * sizeof(Vulkan::ModelInstance));
			startInstance += batchSize;
			
			auto& entities = instanceMap.data()[i].entities;
			
			aObjectInfo.entityIDs.insert(aObjectInfo.entityIDs.end(),entities.begin(), entities.end());
		}
		
	}
	
	aObjectInfo.descriptorWriter.UpdateDescriptorSets();
}

void SceneRenderer::Internal::SetUpViewportAndScissor(const vk::CommandBuffer aCommandBuffer, const SceneImageInfo& aImageInfo)
{
	glm::uvec2 size = aImageInfo.intermediateImage.GetSize();
	
	vk::Viewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = static_cast<float>(size.x);
	viewport.height = static_cast<float>(size.y);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;

	vk::Rect2D scissor{};
	scissor.offset = vk::Offset2D{ 0, 0 };
	scissor.extent = vk::Extent2D{size.x,size.y};
	
	aCommandBuffer.setViewport(0,viewport);
	aCommandBuffer.setScissor(0,scissor);
}

void SceneRenderer::Internal::RenderCubemap(const vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,
	const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.intermediateImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.cubemapStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::Cubemap),
		aImageInfo.resolution);
	
	Wonder::MaterialAsset& cubemapMaterial = Wonder::GetMaterialRegistry().AccessAssetFromID(aObjectInfo.lightSettings.skyboxMaterial);
	
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);

	cubemapMaterial.Bind(aCommandBuffer);
	aCommandBuffer.draw(6, 1, 0, 0);

	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::RenderPrePass(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo,
	const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.depthImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.prePassStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::Prepass),
		aImageInfo.resolution);

	auto& instanceMap = aObjectInfo.instances.GetInstances();
	
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);

	uint32_t startInstance = 0;
	
	auto& materials = Wonder::GetMaterialRegistry().AccessAssetMap();
	const Wonder::MaterialAsset& prepassMaterial = materials.at(Wonder::PREPASS_MODEL_MATERIAL);
	prepassMaterial.Bind(aCommandBuffer);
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

void SceneRenderer::Internal::RenderForward(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo,
	const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.depthImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.intermediateImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.forwardStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::Forward),
		aImageInfo.resolution);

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
		material.Bind(aCommandBuffer);

		aCommandBuffer.drawIndexed(drawInfo.indexCount, instanceCount, drawInfo.firstIndex, drawInfo.vertexOffset, startInstance);
	
		startInstance += instanceCount;
	}
	
	if (aObjectInfo.linePoints.empty() == false)
	{
		Wonder::GetMaterialRegistry().AccessAssetFromID(Wonder::LINE_MATERIAL).Bind(aCommandBuffer);
		aCommandBuffer.draw(static_cast<uint32_t>(aObjectInfo.linePoints.size()),1,0,0);
	}
	

	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::GenerateCluster(vk::CommandBuffer aCommandBuffer, [[maybe_unused]] SceneImageInfo& aImageInfo, 
	[[maybe_unused]] SceneObjectInfo& aObjectInfo)
{
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::ClusterComputePipeline);
	localClusterCreationShader.Bind(aCommandBuffer);
	
	if (aObjectInfo.needsClusterGeneration[Engine::GetInstance().GetCurrentSwapchainIndex()])
	{
		aObjectInfo.clusterBuffer.TransitionBuffer(aCommandBuffer,vk::AccessFlagBits::eShaderWrite);
	
		aCommandBuffer.dispatch(
			Vulkan::LIGHT_CLUSTER_DIMENSIONS.x / Vulkan::CLUSTER_LOCAL_DIMENSIONS.x,
			Vulkan::LIGHT_CLUSTER_DIMENSIONS.y / Vulkan::CLUSTER_LOCAL_DIMENSIONS.y,
			Vulkan::LIGHT_CLUSTER_DIMENSIONS.z / Vulkan::CLUSTER_LOCAL_DIMENSIONS.z);
		
		aObjectInfo.needsClusterGeneration[Engine::GetInstance().GetCurrentSwapchainIndex()] = false;
	}
	
	aObjectInfo.clusterBuffer.TransitionBuffer(aCommandBuffer,vk::AccessFlagBits::eShaderRead);
	aObjectInfo.lightGrid.TransitionBuffer(aCommandBuffer,vk::AccessFlagBits::eShaderWrite);
	aObjectInfo.pointLightIndexBuffer.TransitionBuffer(aCommandBuffer,vk::AccessFlagBits::eShaderWrite);
	
	localClusterLightAssignShader.Bind(aCommandBuffer);
	aImageInfo.depthImage.TransitionToResource(aCommandBuffer);
	
	aCommandBuffer.dispatch(
		Vulkan::LIGHT_CLUSTER_DIMENSIONS.x / Vulkan::CLUSTER_LOCAL_DIMENSIONS.x,
		Vulkan::LIGHT_CLUSTER_DIMENSIONS.y / Vulkan::CLUSTER_LOCAL_DIMENSIONS.y,
		Vulkan::LIGHT_CLUSTER_DIMENSIONS.z / Vulkan::CLUSTER_LOCAL_DIMENSIONS.z);
	
	aObjectInfo.lightGrid.TransitionBuffer(aCommandBuffer,vk::AccessFlagBits::eShaderRead);
	aObjectInfo.pointLightIndexBuffer.TransitionBuffer(aCommandBuffer,vk::AccessFlagBits::eShaderRead);
}

void SceneRenderer::Internal::RenderId(vk::CommandBuffer aCommandBuffer, SceneImageInfo& aImageInfo, const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.depthImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.idSelectionImage.TransitionToTarget(aCommandBuffer);
	aImageInfo.idStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::IdSelection),
		aImageInfo.resolution);

	auto& instanceMap = aObjectInfo.instances.GetInstances();
	
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);

	uint32_t startInstance = 0;
	
	auto& materials = Wonder::GetMaterialRegistry().AccessAssetMap();
	Wonder::MaterialAsset& idMaterial = materials.at(Wonder::ID_MODEL_MATERIAL);
	idMaterial.Bind(aCommandBuffer);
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
	
	aImageInfo.selectionStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::FullscreenOffscreen),
		aImageInfo.resolution);
	
	auto& materials = Wonder::GetMaterialRegistry().AccessAssetMap();
	Wonder::MaterialAsset& selectionMaterial = materials.at(Wonder::SELECTION_FULLSCREEN_MATERIAL);
	Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);
	
	selectionMaterial.Bind(aCommandBuffer);
	
	aCommandBuffer.draw(6, 1, 0, 0);
	aCommandBuffer.endRenderPass();
}

void SceneRenderer::Internal::CopyToFinalImage(vk::CommandBuffer aCommandBuffer,SceneImageInfo& aImageInfo,const SceneObjectInfo& aObjectInfo)
{
	aImageInfo.intermediateImage.TransitionToResource(aCommandBuffer);
	
	auto& engine = Engine::GetInstance();
	if (aImageInfo.finalRenderImage->IsSwapchainImage())
	{
		aImageInfo.copyStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::FullscreenSwapchain),
			aImageInfo.resolution);
		
		auto& material = Wonder::GetMaterialRegistry().AccessAssetFromID(Wonder::FULLSCREEN_COPY_SWAPCHAIN);
		
		Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);
		
		material.Bind(aCommandBuffer);
	}
	else
	{
		aImageInfo.copyStage.StartRenderPass(aCommandBuffer,Vulkan::GetRenderPass(Vulkan::RenderStageType::FullscreenOffscreen),
			aImageInfo.resolution);
		
		auto& material = Wonder::GetMaterialRegistry().AccessAssetFromID(Wonder::FULLSCREEN_COPY_OFFSCREEN);
		
		Vulkan::BindPipelineLayout(aCommandBuffer,aObjectInfo.descriptorSetCollection,Vulkan::PipelineLayoutType::DefaultPipeline);
		
		material.Bind(aCommandBuffer);
	}
	
	aCommandBuffer.draw(6, 1, 0, 0);
	aCommandBuffer.endRenderPass();
}

