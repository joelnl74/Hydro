#version 450

// Bloom is level 0 of the chain (half size, filtered up); the scene colour again, unread, without bloom.
layout(set = 0, binding = 0) uniform sampler2D sceneColor;
layout(set = 0, binding = 1) uniform sampler2D bloomColor;
// The CoC (R16F) and the half-size blur; alpha: how far a blurred foreground reaches over the pixel.
layout(set = 0, binding = 2) uniform sampler2D circleOfConfusion;
layout(set = 0, binding = 3) uniform sampler2D depthOfFieldColor;
// Read only for its alpha (each half-size texel's signed CoC), to filter the blur up by depth.
layout(set = 0, binding = 4) uniform sampler2D depthOfFieldHalf;

// Must match TonemapPushConstants in VulkanGPUData.h (std430, 96 bytes: six vec4s).
layout(push_constant) uniform TonemapPushConstants {
    vec4 params;       // x: 2^exposure, y: bloom intensity (0 = no bloom), z: 1 = mix in the depth of field, w: 1 = grade
    vec4 vignette;     // x: intensity (0 = no vignette), y: radius (where the darkening starts: 0 = the centre, 1 = the
                       // corners), z: softness (over how much further it reaches its full darkness)
    vec4 whiteBalance; // rgb: white balance multiplier, w: contrast
    vec4 lift;         // rgb: lift, w: saturation
    vec4 inverseGamma; // rgb: 1 / gamma
    vec4 gain;         // rgb: gain
} tonemap;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

// Khronos PBR Neutral highlight compression: identity below startCompression, so colours that aren't bright are unchanged.
vec3 NeutralHighlightRolloff(vec3 color)
{
	const float startCompression = 0.8 - 0.04;
	const float desaturation = 0.15;

	float peak = max(color.r, max(color.g, color.b));
	if (peak < startCompression)
	{
		return color;
	}

	const float d = 1.0 - startCompression;
	float newPeak = 1.0 - d * d / (peak + d - startCompression);
	color *= newPeak / peak;

	float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
	return mix(color, vec3(newPeak), g);
}

const vec3 Luma = vec3(0.2126, 0.7152, 0.0722); // Rec. 709, linear

// The blur filtered up from half size, weighting the four texels by how close their CoC is to the pixel's.
vec3 DepthAwareBlur(float pixelCoc)
{
	vec2 size = vec2(textureSize(depthOfFieldColor, 0));
	vec2 position = fragUV * size - 0.5;
	ivec2 base = ivec2(floor(position));
	vec2 f = position - vec2(base);
	ivec2 last = ivec2(size) - 1;

	vec3 color = vec3(0.0);
	float total = 0.0;
	for (int i = 0; i < 4; i++)
	{
		ivec2 offset = ivec2(i & 1, i >> 1);
		ivec2 texel = clamp(base + offset, ivec2(0), last);
		float bilinear = (offset.x == 1 ? f.x : 1.0 - f.x) * (offset.y == 1 ? f.y : 1.0 - f.y);
		float texelCoc = texelFetch(depthOfFieldHalf, texel, 0).a;
		float weight = bilinear * (exp2(-abs(texelCoc - pixelCoc)) + 1e-5);
		color += texelFetch(depthOfFieldColor, texel, 0).rgb * weight;
		total += weight;
	}
	return color / max(total, 1e-6);
}

// Contrast is a slope in stops around middle grey (0.18), so darks and lights spread without clipping.
vec3 GradeHdr(vec3 color)
{
	color *= tonemap.whiteBalance.rgb;
	float contrast = tonemap.whiteBalance.w;
	if (contrast != 1.0)
	{
		color = 0.18 * pow(max(color, vec3(1e-6)) / 0.18, vec3(contrast));
	}
	return color;
}

vec3 GradeDisplay(vec3 color)
{
	color = tonemap.gain.rgb * (color + tonemap.lift.rgb * (1.0 - color));
	color = pow(max(color, vec3(0.0)), tonemap.inverseGamma.rgb);
	float luma = dot(color, Luma);
	return max(mix(vec3(luma), color, tonemap.lift.w), vec3(0.0));
}

void main()
{
	vec3 hdr = texelFetch(sceneColor, ivec2(gl_FragCoord.xy), 0).rgb;
	// The blur first, so the glow and the tonemap treat it like the rest of the scene.
	if (tonemap.params.z > 0.5)
	{
		float coc = texelFetch(circleOfConfusion, ivec2(gl_FragCoord.xy), 0).r;
		vec4 plain = texture(depthOfFieldColor, fragUV);
		vec3 blurred = mix(DepthAwareBlur(coc), plain.rgb, smoothstep(1.0, 3.0, plain.a));
		hdr = mix(hdr, blurred, smoothstep(1.0, 3.0, max(abs(coc), plain.a)));
	}
	// Added in linear HDR before exposure and the tonemap, so it rolls off with the scene.
	if (tonemap.params.y > 0.0)
	{
		hdr += texture(bloomColor, fragUV).rgb * tonemap.params.y;
	}
	vec3 exposed = max(hdr * tonemap.params.x, vec3(0.0));
	bool grade = tonemap.params.w > 0.5;
	if (grade)
	{
		exposed = GradeHdr(exposed);
	}
	vec3 color = NeutralHighlightRolloff(exposed);
	if (grade)
	{
		color = GradeDisplay(color);
	}
	// After the roll-off so it darkens what is seen, glow included. Distance is measured in the frame's own shape.
	if (tonemap.vignette.x > 0.0)
	{
		float d = length((fragUV - 0.5) * 2.0) * 0.70710678;
		float darken = smoothstep(tonemap.vignette.y, tonemap.vignette.y + tonemap.vignette.z, d);
		color *= 1.0 - tonemap.vignette.x * darken;
	}
	outColor = vec4(color, 1.0);
}
