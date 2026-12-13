#version 450

#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_nonuniform_qualifier : require 

#include "defines.glsl"
#include "LightFunctions.glsl"

#pragma region Dependencies
#include "FragmentInputs/RegularFragmentIn.glsl"
#include "PipelineLayouts/DefaultPipelineLayout.glsl"
#pragma endregion

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Constants {
	float aRandomValue2;
	TextureIndex albedoTextureIndex;
	float roughtness;
	float metalness;
}push;

void main() {
	vec2 texCoords = fragTexCoord;
	texCoords.x += push.aRandomValue2 * 0.1f;
	
	float roughness = push.roughtness;
	float metalness = push.metalness;
	
	vec3 albedo = texture(textures[push.albedoTextureIndex],texCoords).rgb;

	vec3 specularColor = lerp(vec3(0.04f), albedo, roughness);
	vec3 diffuseColor = lerp(vec3(0.00f), albedo, 1 - metalness);

	vec3 toEye = normalize(cameraData.position.xyz - fragPosition);
	
	vec3 directionalLightColor = EvaluateDirectionalLight(diffuseColor,specularColor,fragNormal,roughness,lightData.directionalLightColor.rgb,
	lightData.directionalLightVector.xyz,toEye);
	
	vec3 pointLightColor = vec3(0.f);

	uint zTile = uint((log(abs(fragViewDepth) / cameraData.nearZ) * lightData.numClustersZ) / log(cameraData.farZ / cameraData.nearZ));
	vec2 tileSize = cameraData.resolution / vec2(lightData.numClustersX,lightData.numClustersY);
	uvec3 tile = uvec3(gl_FragCoord.xy / tileSize, zTile);
	tile.y = lightData.numClustersY - 1 - tile.y;
	uint tileIndex = tile.x + (tile.y * lightData.numClustersX) + (tile.z * lightData.numClustersX * lightData.numClustersY);
	
	LightGridCell lightCell = lightGridData.cells[tileIndex];

	for(int i = 0; i < lightCell.size; i++)
	{
		PointLightInstance pointLight = PointLightData.instances[PointLightIndexData.indices[lightCell.offset + i]];
		pointLightColor += EvaluatePointLight(diffuseColor,specularColor,fragNormal,roughness,
				pointLight.pointLightColor * pointLight.pointLightIntensity,
				pointLight.pointLightRange,pointLight.pointLightPosition,
				toEye,fragPosition);
	}
	
	outColor.rgb = directionalLightColor + pointLightColor;
	outColor.a = 1.f;
}