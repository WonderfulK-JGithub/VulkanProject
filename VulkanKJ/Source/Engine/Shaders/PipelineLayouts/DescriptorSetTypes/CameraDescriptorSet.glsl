struct CameraData
{
    mat4 view;
    mat4 projection;
    mat4 inverseProjection;
    mat4 viewProjection;
    vec4 right;
    vec4 up;
    vec4 forward;
    vec4 position;
    vec2 resolution;
    float nearZ;
    float farZ;
};
    