#version 450

#extension GL_GOOGLE_include_directive : require

#include "defines.glsl"

#pragma region Dependencies
#include "VertexInputs/MeshVertex.glsl"
#include "VertexOutputs/RegularVertexOut.glsl"

#include "PipelineLayouts/DefaultPipelineLayout.glsl"
#pragma endregion

void main() {
	vec4 worldPosition = InstanceData.instances[gl_InstanceIndex].transform * vec4(vertexPosition, 1.0);
	gl_Position = cameraData.viewProjection * worldPosition;
	gl_Position.y = -gl_Position.y;
	fragColor = vertexColor;
	fragTexCoord = vertexTexCoord;
	fragNormal = normalize((InstanceData.instances[gl_InstanceIndex].transform * vec4(vertexNormal, 0.0)).xyz);
	fragPosition = worldPosition.xyz;
	instanceIndex = gl_InstanceIndex;

	vec4 viewPosition = cameraData.view * worldPosition;
	fragViewDepth = viewPosition.z;
}