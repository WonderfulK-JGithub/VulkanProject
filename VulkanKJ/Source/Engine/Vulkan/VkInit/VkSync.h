#pragma once
#include <vulkan/vulkan.hpp>

namespace Vulkan
{
	vk::Semaphore CreateSemaphore(vk::Device aDevice);

	vk::Fence CreateFence(vk::Device aDevice);
}