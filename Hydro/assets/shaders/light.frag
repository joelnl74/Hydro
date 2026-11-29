#version 450

// fragTexCoord: -1..1 across the quad. fragColor: colour * intensity. texIndex: bands (0 = smooth, 2+ = visible steps).

#extension GL_GOOGLE_include_directive : require

#include "light_falloff.glsl"

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) flat in float texIndex;

layout(location = 0) out vec4 outColor;

void main()
{
	float distanceToLight = length(fragTexCoord);
	if (distanceToLight >= 1.0)
	{
		discard;
	}

	float falloff = LightFalloff(distanceToLight, texIndex);

	outColor = vec4(fragColor.rgb * falloff, 1.0);
}
