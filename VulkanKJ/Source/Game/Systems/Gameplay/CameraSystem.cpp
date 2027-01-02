#include "CameraSystem.h"

#include <Engine.h>
#include <ECS/Entity.h>
#include <ECS/View.hpp>
#include <ECS/Components/Gameplay/CameraComponent.h>
#include <ECS/Components/Gameplay/PlayerComponent.h>
#include <Input/MouseInput.h>
#include <glm/gtx/compatibility.hpp>
#include <Input/KeyboardInput.h>
#include <Rendering/RenderSubmit.h>

void Wonder::CameraSystem::LateUpdate()
{
    ECS::Entity playerEntity;
    if (!ECS::FindEntity<PlayerComponent>(playerEntity))
    {
        return;
    }
    
    const Goose::TransformComponent& playerTransform = *playerEntity.GetComponent<Goose::TransformComponent>();
    
    ECS::View<Goose::TransformComponent,CameraComponent> view{};
    view.ForEach([&](Goose::TransformComponent& aTransform, CameraComponent& aCamera)
    {
        if (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Space))
        {
            aCamera.rotationEuler.x += MouseInput::GetDeltaY() * 0.01f;
            aCamera.rotationEuler.y -= MouseInput::GetDeltaX() * 0.01f;
        }
        
        aTransform.rotation = glm::quat(aCamera.rotationEuler);

        const glm::vec3 targetPosition = playerTransform.position + aTransform.rotation * (BACK_VEC_3 * aCamera.focusDistance * 10.f);
    
        aTransform.position = targetPosition;
    });
}

void Wonder::CameraSystem::SubmitCamera()
{
    ECS::Entity cameraEntity;
    if (!ECS::FindEntity<CameraComponent>(cameraEntity))
    {
        return;
    }
    
    const CameraComponent& camera = *cameraEntity.GetComponent<CameraComponent>();
    const glm::mat4x4 cameraTransform = *cameraEntity.GetTransform();
    
    vk::Extent2D resolution = Engine::GetInstance().GetSwapchainExtent();
    glm::vec2 resolutionFloat{static_cast<float>(resolution.width) , static_cast<float>(resolution.height)};
    
    Vulkan::CameraData cameraData;
    
    cameraData.projection = glm::perspective(
            glm::radians(camera.fov * 0.5f),
            resolutionFloat.x / resolutionFloat.y,
            camera.nearPlane,
            camera.farPlane);
    
    
    cameraData.view = glm::inverse(cameraTransform);
    cameraData.inverseProjection = glm::inverse(cameraData.projection);
    cameraData.viewProjection = cameraData.projection * cameraData.view;

    cameraData.right = cameraTransform[0];
    cameraData.up = cameraTransform[1];
    cameraData.forward = cameraTransform[2];
    cameraData.position = cameraTransform[3];
    
    cameraData.nearZ = camera.nearPlane;
    cameraData.farZ = camera.farPlane;
    cameraData.resolution = resolutionFloat;
    
    RenderSubmit::SetCamera(cameraData);
}
