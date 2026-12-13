#ifndef LIGHT_DESCRIPTOR_TYPE_GLSL
#define LIGHT_DESCRIPTOR_TYPE_GLSL

#define MAX_LIGHTS_PER_CLUSTER 16

struct LightUBOData
{
    vec4 directionalLightVector;
    vec4 directionalLightColor;
    uint numPointLights;
    uint numSpotLights;
    uint numClustersX;
    uint numClustersY;
    uint numClustersZ;
};

struct PointLightInstance
{
    vec3 pointLightPosition;
    float pointLightRange;
    vec3 pointLightColor;
    float pointLightIntensity;
};

struct LightGridCell
{
    uint offset;
    uint size;
};

#endif