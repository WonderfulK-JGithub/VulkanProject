layout(set = 0,binding = 0) uniform sampler2D textures[];
layout(set = 0,binding = 1) uniform samplerCube cubemaps[];

layout(set = 1,binding = 0) uniform UBO
{
    mat4 view;
    mat4 projection;
    mat4 viewProjection;
    vec4 right;
    vec4 up;
    vec4 forward;
    vec4 position;
} cameraData;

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

layout(set = 3,binding = 0) uniform lightUBO
{
    vec4 directionalLightVector;
    vec4 directionalLightColor;
    uint numPointLights;
    uint numSpotLights;
} lightData;

struct PointLightInstance
{
    vec3 pointLightPosition;
    float pointLightRange;
    vec3 pointLightColor;
    float pointLightIntensity;
};

layout(std430,set = 3, binding = 1) readonly buffer pointLightBuffer
{
    PointLightInstance instances[];
} PointLightData;