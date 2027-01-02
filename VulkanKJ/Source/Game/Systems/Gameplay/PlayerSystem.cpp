#include "PlayerSystem.h"

#include <Engine.h>
#include <ECS/View.hpp>
#include <ECS/Components/TagComponents.h>
#include <ECS/Components/Gameplay/CameraComponent.h>
#include <ECS/Components/Gameplay/PlayerComponent.h>
#include <ECS/Components/Physics/CharacterBodyComponent.h>
#include <Input/KeyboardInput.h>
#include <Math/VectorUtil.h>

#include "WonderfulGame.h"

namespace Wonder::PlayerSystem
{
    static void OnCollision(const Wonder::CollisionCallbackContext& aContext);

    void OnCollision(const Wonder::CollisionCallbackContext& aContext)
    {
        PlayerComponent& player = *ECS::Entity(aContext.self).GetComponent<PlayerComponent>();
        if (aContext.stage == ContactStage::Start)
        {
            if (glm::dot(aContext.normal,UP_VEC_3) > 0.f)
            {
                for (uint32_t i = 0; i < player.groundContactEntities.size(); ++i)
                {
                    if (player.groundContactEntities[i] == aContext.other)
                    {
                        return;
                    }
                }
                
                player.groundContactEntities.push_back(aContext.other);
            }
        }
        else
        {
            for (uint32_t i = 0; i < player.groundContactEntities.size(); ++i)
            {
                if (player.groundContactEntities[i] == aContext.other)
                {
                    player.groundContactEntities.erase(player.groundContactEntities.begin() + i);
                    break;
                }
            }
        }
    }
}

void Wonder::PlayerSystem::Awake()
{
    constexpr ECS::ViewWithAny<ECS::Awoken,PlayerComponent> filter{};
    ECS::View<> view{filter};
    view.ForEach([&](ECS::Entity aEntity)
    {
        PhysicsWorld::GetInstance().AddCallbackFunction(aEntity.GetID(),OnCollision);
    });
}

void Wonder::PlayerSystem::Destroy()
{
    constexpr ECS::ViewWithAny<ECS::Destroyed,PlayerComponent> filter{};
    ECS::View<> view{filter};
    view.ForEach([&](ECS::Entity aEntity)
    {
        PhysicsWorld::GetInstance().AddCallbackFunction(aEntity.GetID(),OnCollision);
    });
}

void Wonder::PlayerSystem::Update()
{
    ECS::Entity cameraEntity;
    ECS::FindEntity<CameraComponent>(cameraEntity);
    
    ECS::View<PlayerComponent> view{};
    view.ForEach([&](PlayerComponent& aPlayer)
    {
        glm::vec3 inputDir{};
        inputDir.x = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::D) ? 1.f : 0.f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::A) ? 1.f : 0.f);
        inputDir.z = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::W) ? 1.f : 0.f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::S) ? 1.f : 0.f);
        
        
        if (ECS::EntityExists(cameraEntity))
        {
            const Goose::TransformComponent& cameraTransform = *cameraEntity.GetTransform();
            
            glm::vec3 forward = glm::normalize(GetPlaneProjection(cameraTransform.rotation * FORWARD_VEC_3,UP_VEC_3));
            glm::vec3 right = glm::normalize(GetPlaneProjection(cameraTransform.rotation * RIGHT_VEC_3,UP_VEC_3));
            
            aPlayer.moveDir = inputDir.x * right + inputDir.z * forward;
        }
        else
        {
            aPlayer.moveDir = inputDir;
        }
    });
    
}

void Wonder::PlayerSystem::FixedUpdate()
{
    ECS::View<PlayerComponent,CharacterBodyComponent> view{};
    view.ForEach([&](const PlayerComponent& aPlayer, CharacterBodyComponent& aCharacterBody)
    {
        SetXZ(aCharacterBody.linearVelocity,aPlayer.moveDir * aPlayer.moveSpeed);
        
        if (aPlayer.groundContactEntities.empty())
        {
            aCharacterBody.linearVelocity.y += FIXED_DELTA_TIME * aPlayer.gravityScale * PhysicsWorld::GRAVITY_FORCE.y;
        }
        else
        {
            aCharacterBody.linearVelocity.y = 0.f;
        }
    });
}
