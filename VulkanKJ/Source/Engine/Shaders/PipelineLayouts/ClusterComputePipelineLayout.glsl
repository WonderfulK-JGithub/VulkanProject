#include "DescriptorSetTypes/CameraDescriptorSet.glsl"

#include "DescriptorSetTypes/LightDescriptorSet.glsl"

layout(set = 0,binding = 0) uniform lightUBO
{
    LightUBOData data;
} lightData;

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
    float minX;
    float maxX;
    float minY;
    float maxY;
    float minZ;
    float maxZ;
};

layout(std430,set = 1, binding = 0) readonly buffer clusterCellBuffer
{
    ClusterCell clusterCells[];
} CluderCellData;

layout(std140,set = 2,binding = 0) uniform UBO
{
    CameraData cameraData;
};