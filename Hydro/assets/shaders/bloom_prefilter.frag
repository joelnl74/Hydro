#version 450

#extension GL_GOOGLE_include_directive : require

#include "bloom_common.glsl"

// params.z = threshold, params.w = soft knee (absolute).

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
	// Huge values (a bad pixel, an infinity) would smear over the whole chain: clamp to half-float range first.
	vec3 color = min(Downsample13(fragUV, bloom.params.xy, true), vec3(65000.0));

	float threshold = bloom.params.z;
	float knee = bloom.params.w;
	float brightness = max(color.r, max(color.g, color.b));
	float soft = clamp(brightness - threshold + knee, 0.0, 2.0 * knee);
	soft = soft * soft / (4.0 * knee + 0.00001);
	float contribution = max(soft, brightness - threshold) / max(brightness, 0.00001);
	outColor = vec4(color * max(contribution, 0.0), 1.0);
}
