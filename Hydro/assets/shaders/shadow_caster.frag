#version 450

#extension GL_GOOGLE_include_directive : require

#include "sprite_common.glsl"

// Depth only; pixels a cut-out sprite drops (alpha under 0.5) cast nothing.

layout(location = 0) in float fragAlpha;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) flat in float texIndex;

void main()
{
	if (SampleTexture(int(texIndex), fragTexCoord).a * fragAlpha < 0.5)
	{
		discard;
	}
}
