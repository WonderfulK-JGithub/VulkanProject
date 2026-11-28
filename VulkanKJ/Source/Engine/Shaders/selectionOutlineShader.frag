#version 450

#extension GL_EXT_nonuniform_qualifier : require 
#extension GL_GOOGLE_include_directive : require

#pragma region Dependencies
#include "FragmentInputs/FullscreenFragmentIn.glsl"
#include "PipelineLayouts/DefaultPipelineLayoutUintTextures.glsl"
#pragma endregion

#include "defines.glsl"

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Constants {
	RenderImageIndex imageIndex;
}push;

void main() {
	outColor.rgb = vec3(0.f);
	outColor.a = 0.f;

	vec2 texelSize = 1.0 / vec2(textureSize(textures[push.imageIndex], 0));
	
	outColor = texture(textures[push.imageIndex],uv);

	uint selection[3][3];
	bool hasDifference = false;

	uint highestSelection = 0;

	for (int x = 0; x < 3; x++)
	{
		for (int y = 0; y < 3; y++)
		{
			uint pixel = texture(textures[push.imageIndex], uv + vec2(texelSize.x * (x - 1), texelSize.y * (y - 1))).r;
			pixel = (pixel >> 24) << 24;
			selection[x][y] = pixel;
		}
	}
	
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 2; j++)
		{
			if (selection[i][j] != selection[i][j+1])
			hasDifference = true;
		}
	
	}
	
	for (int i = 0; i < 2; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			if (selection[i][j] != selection[i+1][j])
			hasDifference = true;
		}
	
	}
	
	if (!hasDifference)
	discard;
	
	vec4 color = vec4(0.f, 0.f, 0.f, 1.f);
	if(hasDifference)
	{
		if(highestSelection == 2)
		{
			color +=  vec4(1.f, 0.1f, 0.f, 1.f);
		}
		else
		{
			color +=  vec4(0.3f, 0.8f, 0.4f, 1.f);
		}
	}

	outColor = color;
}