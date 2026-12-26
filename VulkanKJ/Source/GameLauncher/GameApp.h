#pragma once

#include "Engine.h"
#include "../Game/WonderfulGame.h"
#include "Vulkan/VkScene.h"

class GameApp
{
public:
	GameApp(int aWidth, int aHeight,const std::vector<const char*>& aArgs);
	~GameApp();

	void Run();

private:
	Engine* myVulkanEngine;
	GLFWwindow* myWindow;
	Wonder::WonderfulGame myGame;

	void BuildGLFWWindow(int aWidth, int aHeight);
	
};

