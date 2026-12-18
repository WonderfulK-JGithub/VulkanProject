#include "DescriptorSetTypes/CameraDescriptorSet.glsl"

#include "DescriptorSetTypes/LightDescriptorSet.glsl"

layout (local_size_x = 4, local_size_y = 3, local_size_z = 6) in;

layout(set = 0,binding = 0) uniform lightUBO
{
    LightUBOData lightData;
};

layout(std430,set = 0, binding = 1) readonly buffer pointLightBuffer
{
    PointLightInstance instances[];
} PointLightData;

layout(std430,set = 0, binding = 2) buffer lightGridBuffer
{
    LightGridCell cells[];
} lightGridData;

layout(std430,set = 0, binding = 3) buffer pointLightIndexBuffer
{
    uint indices[];
} PointLightIndexData;

struct ClusterCell
{
    vec4 min;
    vec4 max;
};

layout(std430,set = 1, binding = 0) buffer clusterCellBuffer
{
    ClusterCell clusterCells[];
} ClusterCellData;

layout(std140,set = 2,binding = 0) uniform UBO
{
    CameraData cameraData;
};

layout(set = 3,binding = 0) uniform sampler2D textures[];
layout(set = 3,binding = 1) uniform samplerCube cubemaps[];