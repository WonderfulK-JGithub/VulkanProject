#pragma once
#include <glm/mat4x4.hpp>

#include "Vulkan/VkInit/Swapchain.h"

namespace SceneRenderer
{
    struct SceneObjectInfo;
}

class CameraController
{
public:
    void SetPosition(const glm::vec3& position);
    void SetProjection(float aWidth, float aHeight);
    void Update(bool aHovered);
    
    void SetFocusPoint(glm::vec3 aPoint);
    
    void SetSceneCameraInfo(SceneRenderer::SceneObjectInfo& aSceneObjectInfo) const;
    
    glm::mat4x4 GetView() const;
    const glm::mat4x4& GetProjection() const;
    const glm::mat4x4& GetTransform() const;
    
    Vulkan::CameraData& GetCameraData();
    
private:
    glm::mat4x4 myProjection;
    glm::mat4x4 myTransform = glm::mat4x4(1.f);
    
    float myFov = 45.f;
    float myNearPlane = 0.001f;
    float myFarPlane = 100.f;
    
    glm::vec2 myResolution;
    
    float myFocusDistance = 5.f;
    
    Vulkan::CameraData myCameraData;
    
    glm::vec3 myPosition;
    glm::vec3 myRotation;
};
