#version 450

#extension GL_GOOGLE_include_directive : require

#include "dof_common.glsl"

// Gather blur at half size (Gustafsson 2018, single-pass bokeh): a sample counts where its own CoC reaches the pixel.
// Step 2: colour, alpha the signed CoC (full-size pixels)
layout(set = 0, binding = 0) uniform sampler2D halfColor;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

const float GoldenAngle = 2.39996323;
// The CPU picks texel.w so the spiral reaches texel.z within this many
const int MaxSamples = 128;

void main()
{
	vec4 center = texelFetch(halfColor, ivec2(gl_FragCoord.xy), 0);
	// In this pass's (half-size) pixels
	float centerCoc = center.a * 0.5;
	float centerSize = abs(centerCoc);

	vec3 color = center.rgb;
	float total = 1.0;
	float nearReach = 0.0;
	float radius = dof.texel.w;
	for (int i = 0; i < MaxSamples; i++)
	{
		if (radius > dof.texel.z)
		{
			break;
		}
		float angle = float(i) * GoldenAngle;
		vec4 s = textureLod(halfColor, fragUV + vec2(cos(angle), sin(angle)) * radius * dof.texel.xy, 0.0);
		float sampleCoc = s.a * 0.5;
		float sampleSize = abs(sampleCoc);
		if (sampleCoc > centerCoc)
		{
			sampleSize = min(sampleSize, centerSize * 2.0);
		}
		// 1 where the sample's blur covers this pixel, fading over a pixel at its edge.
		float covers = smoothstep(radius - 0.5, radius + 0.5, sampleSize);
		color += mix(color / total, s.rgb, covers);
		total += 1.0;
		if (sampleCoc < 0.0 && sampleCoc < centerCoc)
		{
			nearReach = max(nearReach, covers * sampleSize);
		}
		radius += dof.texel.w / radius;
	}
	outColor = vec4(color / total, nearReach * 2.0);
}
