#pragma once
#include <glm/vec2.hpp>

#include "imgui.h"

namespace Wonder
{
    inline glm::vec2 ToGlm(const ImVec2 aVec2)
    {
        return {aVec2.x, aVec2.y};
    }
    
    inline glm::vec4 ToVec4Position(const glm::vec3 &aVec3)
    {
        return {aVec3.x, aVec3.y, aVec3.z,1.f};
    }
    
    inline glm::vec3& AccessPosition(glm::mat4x4 &aMat4)
    {
        return *reinterpret_cast<glm::vec3*>(&aMat4[3]);
    }
    
    inline glm::vec3& AccessVec3(glm::vec4 &aVec4)
    {
        return *reinterpret_cast<glm::vec3*>(&aVec4);
    }
}
