#version 450

#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_nonuniform_qualifier : require 
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

#include "defines.glsl"

#pragma region Dependencies
#include "FragmentInputs/RegularFragmentIn.glsl"
#include "PipelineLayouts/DefaultPipelineLayout.glsl"
#pragma endregion

layout(location = 0) out uint outId;

void main()
{
	outId = 0;
	outId |= InstanceData.instances[instanceIndex].selected << 24u;
	outId |= instanceIndex + 1;
}