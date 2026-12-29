#include "../Game/GameApp.h"

#include <stdlib.h>
#include <vector>

int main([[maybe_unused]] const int argc, [[maybe_unused]] const char* argv[]) {
	_putenv_s(
		"VK_DRIVER_FILES",
		R"(C:\WINDOWS\System32\DriverStore\FileRepository\nvhdci.inf_amd64_f92832a3cbda33f7\nv-vk64.json)"
	);
	
	std::vector<const char*> args;
	for (int i = 0; i < argc; i++)
	{
		args.push_back(argv[i]);
	}
	
	_putenv_s("VK_LOADER_LAYERS_DISABLE", "~all~");
	_putenv_s("VK_LOADER_LAYERS_ENABLE", "VK_LAYER_KHRONOS_validation");
	_putenv_s("VK_LOADER_DEBUG", "error,warn,driver");
	GameApp* app = new GameApp(1280,720,args);

	app->Run();

	delete app;

	return 0;
}
