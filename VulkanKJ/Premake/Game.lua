include "common.lua"

project ("Game")
	location (dirs.temp)
	
	-- pchheader ("enginepch.h")
    -- pchsource ("Engine/enginepch.cpp")

	kind "StaticLib"
	language "C++"
	cppdialect "C++20"

	targetdir (dirs.temp)
	targetname("%{prj.name}_%{cfg.buildcfg}")
	objdir ("%{dirs.temp}/%{prj.name}/%{cfg.buildcfg}")
	dependson { "Engine" }

includedirs {
		dirs.engine,
		dirs.game,
		dirs.external,
		dirs.external .. "imgui/",
		dirs.external .. "ffmpeg-2.0/",
		dirs.external .. "spdlog/include/",
		dirs.external .. "magic_enum/include/",
		dirs.external .. "recastnavigation/DebugUtils/include",
		dirs.external .. "recastnavigation/Detour/include",
		dirs.external .. "recastnavigation/DetourCrowd/include",
		dirs.external .. "recastnavigation/DetourTileCache/include",
		dirs.external .. "recastnavigation/Recast/include",
	}

	defines {
			"GLM_FORCE_LEFT_HANDED",
	}

	links {
		"Engine",
		"glfw3.lib",
		"vulkan-1.lib",
	}

	libdirs { dirs.lib }
	files {
		dirs.game .. "**.h",
		dirs.game .. "**.hpp",
		dirs.game .. "**.cpp",
		dirs.game .. "**.natvis",
	}

	enableunitybuild "On"
