#include "PlayerSystem.h"

#include <Engine.h>
#include <ECS/View.hpp>
#include <ECS/Components/Gameplay/PlayerComponent.h>
#include <ECS/Components/Physics/CharacterBodyComponent.h>
#include <Input/KeyboardInput.h>
#include <Math/VectorUtil.h>

#include "WonderfulGame.h"

void Wonder::PlayerSystem::Update()
{
    ECS::View<PlayerComponent> view{};
    view.ForEach([](PlayerComponent& aPlayer)
    {
        aPlayer.moveDir.x = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::D) ? 1.f : 0.f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::A) ? 1.f : 0.f);
        aPlayer.moveDir.z = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::W) ? 1.f : 0.f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::S) ? 1.f : 0.f);
    });
    
}

void Wonder::PlayerSystem::FixedUpdate()
{
    ECS::View<PlayerComponent,CharacterBodyComponent> view{};
    view.ForEach([&](const PlayerComponent& aPlayer, CharacterBodyComponent& aCharacterBody)
    {
        SetXZ(aCharacterBody.linearVelocity,aPlayer.moveDir * aPlayer.moveSpeed);
        aCharacterBody.linearVelocity.y += FIXED_DELTA_TIME * aPlayer.gravityScale * PhysicsWorld::GRAVITY_FORCE.y;
    });
}
