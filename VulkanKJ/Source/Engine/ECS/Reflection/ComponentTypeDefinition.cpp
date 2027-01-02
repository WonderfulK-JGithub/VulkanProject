#include "ComponentType.h"
#include "ECS/Components/Gameplay/CameraComponent.h"
#include "ECS/Components/Gameplay/PlayerComponent.h"
#include "ECS/Components/Physics/BoxColliderComponent.h"
#include "ECS/Components/Physics/CharacterBodyComponent.h"
#include "ECS/Components/Physics/RigidBodyComponent.h"
#include "ECS/Components/Physics/SphereColliderComponent.h"
#include "ECS/Components/Physics/StaticBodyComponent.h"
#include "ECS/Components/Rendering/ModelComponent.h"
#include "ECS/Components/Rendering/PointLightComponent.h"

// Declaration
namespace Wonder
{
	// DECLARE_COMPONENT_TYPE(SpriteComponent)
	DECLARE_COMPONENT_TYPE(ModelComponent)
	DECLARE_COMPONENT_TYPE(PointLightComponent)
	
	DECLARE_COMPONENT_TYPE(SphereColliderComponent)
	DECLARE_COMPONENT_TYPE(BoxColliderComponent)
	DECLARE_COMPONENT_TYPE(StaticBodyComponent)
	DECLARE_COMPONENT_TYPE(RigidBodyComponent)
	DECLARE_COMPONENT_TYPE(CharacterBodyComponent)
	
	DECLARE_COMPONENT_TYPE(PlayerComponent)
	DECLARE_COMPONENT_TYPE(CameraComponent)
}

//Definition
namespace Wonder
{
	// Same workaround as the old editor
	void EnsureComponentTypesAreLoaded() // NOLINT(misc-use-internal-linkage)
	{
		LOG_INFO("Component types loaded!");
	}

	IMPLEMENT_COMPONENT_TYPE(ModelComponent, "Model", nullptr)
	IMPLEMENT_COMPONENT_TYPE(PointLightComponent, "Point Light", nullptr)
	
	IMPLEMENT_COMPONENT_TYPE(SphereColliderComponent, "Sphere Collider", nullptr)
	IMPLEMENT_COMPONENT_TYPE(BoxColliderComponent, "Box Collider", nullptr)
	IMPLEMENT_COMPONENT_TYPE(StaticBodyComponent, "Static Body", nullptr)
	IMPLEMENT_COMPONENT_TYPE(RigidBodyComponent, "Rigid Body", nullptr)
	IMPLEMENT_COMPONENT_TYPE(CharacterBodyComponent, "Character Body", nullptr)
	
	IMPLEMENT_COMPONENT_TYPE(PlayerComponent, "Player", nullptr)
	IMPLEMENT_COMPONENT_TYPE(CameraComponent, "Camera", nullptr)
}
