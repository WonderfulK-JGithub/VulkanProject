#include "CameraController.h"

#include <glm/gtx/euler_angles.hpp>

#include "Engine.h"
#include "KeyboardInput.h"
#include "MouseInput.h"
#include "Math/MatrixUtil.h"

void CameraController::SetPosition(const glm::vec3& position)
{
    myPosition = position;
}

void CameraController::SetProjection(const float aWidth,const float aHeight)
{
    myResolution.x = aWidth;
    myResolution.y = aHeight;
    myProjection = glm::perspective(
            glm::radians(myFov),
            static_cast<float>(aWidth) / static_cast<float>(aHeight),
            myNearPlane,
            myFarPlane);
    //myProjection[1][1] *= -1.f;
}

void CameraController::Update(const bool aHovered)
{
    constexpr float moveSpeed = 5.0f;
    constexpr float speedMultiplier = 3.0f;
    
    float deltaTime = Engine::GetInstance().GetDeltaTime();
    if (MouseInput::IsButtonDown(MouseInput::MouseButton::Right))
    {
        myRotation.x += MouseInput::GetDeltaY() * 0.01f;
        myRotation.y += MouseInput::GetDeltaX() * 0.01f;
        
        float right = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::D) ? 1.0f : 0.0f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::A) ? 1.0f : 0.0f);
        
        float up = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::E) ? 1.0f : 0.0f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Q) ? 1.0f : 0.0f);
        
        float forward = (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::W) ? 1.0f : 0.0f) - 
            (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::S) ? 1.0f : 0.0f);
        
        float speed = deltaTime * moveSpeed;
        
        if (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Shift))
        {
            speed *= speedMultiplier;
        }
        if (KeyboardInput::IsKeyDown(KeyboardInput::Keycode::Control))
        {
            speed /= speedMultiplier * 3.f;
        }
        
        Wonder::CopyMatrixRotation(myTransform,glm::yawPitchRoll(myRotation.y,myRotation.x,myRotation.z));
        
        myPosition += right * myTransform[0] * speed;
        myPosition += up * myTransform[1] * speed;
        myPosition += forward * myTransform[2] * speed;
    }
    
    if (aHovered)
    {
        if (MouseInput::GetScrollDelta() != 0.0f)
        {
            const glm::vec3 focusPoint = myPosition + make_vec3(myTransform[2] * myFocusDistance);
            
            myFocusDistance -= MouseInput::GetScrollDelta();
            myFocusDistance = std::clamp(myFocusDistance, 0.0f, 1000.0f);
            
            SetFocusPoint(focusPoint);
        }
    }
    
    
    float lerpTime = std::min(deltaTime * 5.f,1.f);
    
    myTransform[3] = glm::vec4(glm::lerp(xyz(myTransform[3]),myPosition,lerpTime),1.f);
    
    const glm::mat4 viewMatrix = GetView();
    
    myCameraData.view = glm::inverse(myTransform);
    myCameraData.projection = myProjection;
    myCameraData.viewProjection = myProjection * viewMatrix;

    myCameraData.right = myTransform[0];
    myCameraData.up = myTransform[1];
    myCameraData.forward = myTransform[2];
}

void CameraController::SetFocusPoint(const glm::vec3 aPoint)
{
    myPosition = aPoint - make_vec3(myTransform[2] * myFocusDistance);
}

void CameraController::SetSceneCameraInfo(SceneRenderer::SceneObjectInfo& aSceneObjectInfo) const
{
    glm::mat4x4 bruh = myTransform;
    //bruh[3].z *= -1.f;
    aSceneObjectInfo.cameraData.view = glm::inverse(bruh);
    aSceneObjectInfo.cameraData.projection = myProjection;
    aSceneObjectInfo.cameraData.inverseProjection = glm::inverse(myProjection);
    aSceneObjectInfo.cameraData.viewProjection = myProjection * aSceneObjectInfo.cameraData.view;

    aSceneObjectInfo.cameraData.right = myTransform[0];
    aSceneObjectInfo.cameraData.up = myTransform[1];
    aSceneObjectInfo.cameraData.forward = myTransform[2];
    aSceneObjectInfo.cameraData.position = myTransform[3];
    
    aSceneObjectInfo.cameraData.nearZ = myNearPlane;
    aSceneObjectInfo.cameraData.farZ = myFarPlane;
    aSceneObjectInfo.cameraData.resolution = myResolution;
}

glm::mat4x4 CameraController::GetView() const
{
    return glm::inverse(myTransform);
}

const glm::mat4x4& CameraController::GetProjection() const
{
    return myProjection;
}

const glm::mat4x4& CameraController::GetTransform() const
{
    return myTransform;
}

Vulkan::CameraData& CameraController::GetCameraData()
{
    return myCameraData;
}
