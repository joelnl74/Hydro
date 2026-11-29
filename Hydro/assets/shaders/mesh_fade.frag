#version 450

#extension GL_GOOGLE_include_directive : require

#include "lighting.glsl"
#include "normal_mapping.glsl"
#include "mesh_standard.glsl"
#include "fade_dither.glsl"

// Same block as mesh.vert's; only the opacity is read here.
layout(push_constant) uniform ObjectPushConstants {
    mat4 transform;
    int entityID;
    uint materialIndex;
    float opacity;
    uint padding;
} object;

void main()
{
	if (FadeDiscards(object.opacity, gl_FragCoord.xy))
	{
		discard;
	}
	ShadeStandardMesh();
}
