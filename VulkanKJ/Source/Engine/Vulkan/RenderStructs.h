#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#pragma warning(disable : 4324)
namespace Vulkan
{
	struct ObjectData
	{
		glm::mat4 model;
	};

	enum class RenderStageType
	{
		Cubemap = 0,
		Prepass = 6,
		Forward = 1,
		IdSelection = 2,
		FullscreenSwapchain = 3,
		FullscreenOffscreen = 4,
		ImGui = 5,
	};
	
	struct CameraData
	{
		glm::mat4 view;
		glm::mat4 projection;
		glm::mat4 viewProjection;
		glm::vec4 right;
		glm::vec4 up;
		glm::vec4 forward;
		glm::vec4 position;
	};

	struct alignas(16) ModelInstance
	{
		glm::mat4 transform;
		uint32_t selected{};
		uint32_t padding[3];
	};
	
	static_assert(sizeof(glm::mat4) == 64);
	static_assert(sizeof(ModelInstance) == 80);
	static_assert(alignof(ModelInstance) == 16);
	static_assert(offsetof(ModelInstance, selected) == 64);
	
	struct alignas(16) LightData
	{
		glm::vec4 directionalLightDirection;
		glm::vec4 directionalLightColor;
		uint32_t numPointLights;
		uint32_t numSpotLights;
	};
	
	struct alignas(16) PointLightInstance
	{
		glm::vec3 pointLightPosition;
		float pointLightRange;
		glm::vec3 pointLightColor;
		float pointLightIntensity;
		
	};
}