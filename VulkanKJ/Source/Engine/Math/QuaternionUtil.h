#pragma once
#include <glm/fwd.hpp>
#include <glm/vec3.hpp>
#include <glm/gtx/quaternion.hpp>

namespace Wonder
{
    inline glm::vec3 GetYawPitchRoll(glm::quat aRotation)
    {
        // based on https://gamemath.com/book/orient.html
        // but x and y are switched

        // Output Euler angles (radians)
        float yaw, pitch, roll;

        // Extract sin(pitch)
        float sp = -2.0f * (aRotation.x * aRotation.z - aRotation.w * aRotation.y);

        // Check for Gimbal lock, giving slight tolerance
        // for numerical imprecision
        if (fabs(sp) > 0.9999f) {

            // Looking straight up or down
            pitch = 1.570796f * sp; // pi/2

            // Compute heading, slam bank to zero
            yaw = atan2(-aRotation.y * aRotation.z + aRotation.w * aRotation.x, 0.5f - aRotation.x * aRotation.x - aRotation.z * aRotation.z);
            roll = 0.0f;

        }
        else {

            // Compute angles
            pitch = asin(sp);
            yaw = atan2(aRotation.y * aRotation.z + aRotation.w * aRotation.x, 0.5f - aRotation.y * aRotation.y  - aRotation.x * aRotation.x);
            roll = atan2(aRotation.y * aRotation.x + aRotation.w * aRotation.z, 0.5f - aRotation.y * aRotation.y - aRotation.z * aRotation.z);
        }

        return glm::degrees(glm::vec3{yaw, pitch, roll});

    }
    
    inline glm::vec3 GetYawPitchRollMirrored(glm::quat aRotation)
    {
        // Output Euler angles (radians)
        float yaw, pitch, roll;

        // Extract sin(pitch)
        float sp = -2.0f * (aRotation.x * aRotation.z - aRotation.w * aRotation.y);

        // Check for Gimbal lock, giving slight tolerance
        // for numerical imprecision
        if (fabs(sp) > 0.9999f)
        {
            // Looking straight up or down
            pitch = 1.570796f * sp; // pi/2

            // Compute heading, slam bank to zero
            yaw  = atan2(-aRotation.y * aRotation.z + aRotation.w * aRotation.x, 0.5f - aRotation.x * aRotation.x - aRotation.z * aRotation.z);
            roll = 0.0f;
        }
        else
        {
            // Compute angles
            pitch = glm::pi<float>() - asin(sp);
            yaw   = atan2(-(aRotation.y * aRotation.z + aRotation.w * aRotation.x), -(0.5f - aRotation.y * aRotation.y - aRotation.x * aRotation.x));
            roll  = atan2(-(aRotation.y * aRotation.x + aRotation.w * aRotation.z), -(0.5f - aRotation.y * aRotation.y - aRotation.z * aRotation.z));
        }

        return glm::degrees(glm::vec3{yaw, pitch, roll});
    }
    
    inline void NormalizeAngles(glm::vec3& aAngles)
    {
        float* values = &aAngles.x;
        for (int i = 0; i < 3; ++i)
        {
            if (values[i] < -180.f)
            {
                float timesToAdd = std::ceilf((180.f - values[i]) / 360.f);
                values[i] += timesToAdd * 360.f;
            }
            else if (values[i] > 180.f)
            {
                float timesToRemove = std::ceilf((values[i] - 180.f) / 360.f);
                values[i] -= timesToRemove * 360.f;
            }
        }
    }
    
    inline glm::vec3 GetAppropriateEulerAngles(const glm::quat aRotation, glm::vec3 aPreviousEulerAngles)
    {
        glm::vec3 regular  = GetYawPitchRoll(aRotation);
        NormalizeAngles(regular);
        glm::vec3 mirrored = GetYawPitchRollMirrored(aRotation);
        NormalizeAngles(mirrored);

        NormalizeAngles(aPreviousEulerAngles);
        
        float regularDiff  = 0.f;
        float mirroredDiff = 0.f;
        
        regularDiff += std::abs(regular.x - aPreviousEulerAngles.x);
        mirroredDiff += std::abs(mirrored.x - aPreviousEulerAngles.x);
        regularDiff += std::abs(regular.y - aPreviousEulerAngles.y);
        mirroredDiff += std::abs(mirrored.y - aPreviousEulerAngles.y);
        regularDiff += std::abs(regular.z - aPreviousEulerAngles.z);
        mirroredDiff += std::abs(mirrored.z - aPreviousEulerAngles.z);

        if (regularDiff < mirroredDiff)
        {
            return regular;
        }
        return mirrored;
    }
}
