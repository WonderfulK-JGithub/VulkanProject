#pragma once
#include <glm/vec3.hpp>

namespace Wonder
{
    constexpr uint32_t FUNNY_NUMBER_UINT = 69420;
    
    constexpr glm::vec3 RIGHT_VEC_3{ 1.0f, 0.0f, 0.0f };
    constexpr glm::vec3 UP_VEC_3{ 0.0f, 1.0f, 0.0f };
    constexpr glm::vec3 FORWARD_VEC_3{ 0.0f, 0.0f, 1.0f };
    
    constexpr glm::vec3 BACK_VEC_3{ 0.0f, 0.0f, -1.0f };
    constexpr glm::vec3 LEFT_VEC_3{ -1.0f, 0.0f, 0.0f };
    constexpr glm::vec3 DOWN_VEC_3{ 0.f , -1.0f, 0.0f };
    
    constexpr glm::quat IDENTITY_QUAT{ glm::quat(1.0f, 0.0f, 0.0f, 0.0f) };
}
