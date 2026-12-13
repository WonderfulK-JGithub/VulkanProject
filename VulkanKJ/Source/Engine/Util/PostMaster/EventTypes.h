#pragma once
#include <vector>

#include "Events.h"

#include <array>
#include <string>

#include "ID/IdTypes.h"

#include "Util/StringRegistry.h"

namespace Wonder
{
	struct PrefabAssetUpdateEvent
	{
		PrefabId prefabId;
	};
	
	struct ShaderCompileEvent
	{
		Tga::StringId shaderName;
	};
}

DECLARE_EVENT_TYPE(Wonder::PrefabAssetUpdateEvent);
DECLARE_EVENT_TYPE(Wonder::ShaderCompileEvent);