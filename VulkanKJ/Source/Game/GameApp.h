#pragma once
#include <vector>
#include <GLFW/glfw3.h>

namespace Wonder
{
	class WonderfulGame;
}

class Engine;

class GameApp
{
public:
	GameApp(int aWidth, int aHeight,const std::vector<const char*>& aArgs);
	~GameApp();

	void Run();

private:
	Engine* myVulkanEngine;
	GLFWwindow* myWindow;
	Wonder::WonderfulGame* myGame;

	void BuildGLFWWindow(int aWidth, int aHeight);
	
};

