#version 450

#extension GL_GOOGLE_include_directive : require

#include "dof_common.glsl"

// Half-size colour with the CoC in alpha: the block's most negative CoC if any pixel is in front of focus, else its largest.

layout(set = 0, binding = 0) uniform sampler2D sceneColor;
layout(set = 0, binding = 1) uniform sampler2D circleOfConfusion;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
	ivec2 base = ivec2(gl_FragCoord.xy) * 2;
	ivec2 last = textureSize(sceneColor, 0) - 1;
	vec3 colors[4];
	float cocs[4];
	float nearest = 0.0;
	float farthest = 0.0;
	for (int i = 0; i < 4; i++)
	{
		ivec2 p = min(base + ivec2(i & 1, i >> 1), last);
		colors[i] = texelFetch(sceneColor, p, 0).rgb;
		cocs[i] = texelFetch(circleOfConfusion, p, 0).r;
		nearest = min(nearest, cocs[i]);
		farthest = max(farthest, cocs[i]);
	}
	// In front, or all about as sharp: the plain average. Behind: by CoC (the farthest pixel weighs 1, so total >= 1).
	bool weighted = nearest >= 0.0 && farthest > 0.5;
	vec3 color = vec3(0.0);
	float total = 0.0;
	for (int i = 0; i < 4; i++)
	{
		float weight = weighted ? clamp(cocs[i] / farthest, 0.0, 1.0) : 1.0;
		color += colors[i] * weight;
		total += weight;
	}
	outColor = vec4(color / total, nearest < 0.0 ? nearest : farthest);
}
