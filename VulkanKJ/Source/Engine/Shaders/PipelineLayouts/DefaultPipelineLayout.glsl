#ifndef DEFAULT_PIPELINE_LAYOUT_UINT_TEXTURES_GLSL
#define DEFAULT_PIPELINE_LAYOUT_UINT_TEXTURES_GLSL

layout(set = 0,binding = 0) uniform sampler2D textures[];
layout(set = 0,binding = 1) uniform samplerCube cubemaps[];

#include "DescriptorSetTypes/CameraDescriptorSet.glsl"

layout(std140,set = 1,binding = 0) uniform UBO
{
    mat4 view;
    mat4 projection;
    mat4 viewProjection;
    vec4 right;
    vec4 up;
    vec4 forward;
    vec4 position;
    vec2 resolution;
    float nearZ;
    float farZ;
}cameraData;

struct ModelInstance
{
    mat4 transform;
    uint selected;
    uint padding[3];
};

layout(std430,set = 2, binding = 0) readonly buffer storageBuffer
{
    ModelInstance instances[];
} InstanceData;

#include "DescriptorSetTypes/LightDescriptorSet.glsl"

layout(set = 3,binding = 0) uniform lightUBO
{
    LightUBOData lightData;
};

layout(std430,set = 3, binding = 1) readonly buffer pointLightBuffer
{
    PointLightInstance instances[];
} PointLightData;

// Clustered rendering

layout(std430,set = 3, binding = 2) buffer lightGridBuffer
{
    LightGridCell cells[];
} lightGridData;

layout(std430,set = 3, binding = 3) buffer pointLightIndexBuffer
{
    uint indices[];
} PointLightIndexData;

#endif