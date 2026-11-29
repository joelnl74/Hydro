#include "light_falloff.glsl"

#include "frame_lighting.glsl"

// Depth from the sun, compared in the sampler (1 = lit). Always bound; read only when counts.z = 1.
layout(set = 0, binding = 4) uniform sampler2DShadow sunShadowMap;

// Must match GPULight in VulkanGPUData.h (std430, 64 bytes).
struct Light {
    vec4 positionRange;     // xyz world position, w radius
    vec4 colorType;         // rgb colour times intensity, w 0 point / 1 spot
    vec4 directionCosInner; // xyz where a spot points, w cos(inner angle)
    vec4 params;            // x cos(outer angle)
};
layout(std430, set = 0, binding = 3) readonly buffer Lights {
    Light lights[];
} lightBuffer;

bool IsForwardLit()
{
	return lighting.counts.y == 1;
}

// Wraps every hour.
float FrameSeconds()
{
	return lighting.fogOrigin.w;
}

bool SnapsToTexels()
{
	return lighting.counts.w == 1;
}

// 1 = fully lit. Looked up `offset` metres along `pushDirection` so a surface doesn't shadow itself; outside the map: lit.
float SunShadow(vec3 position, vec3 pushDirection, float offset)
{
	if (lighting.counts.z == 0)
	{
		return 1.0;
	}
	vec4 clip = lighting.shadowMatrix * vec4(position + pushDirection * offset, 1.0);
	vec3 ndc = clip.xyz / clip.w;
	vec2 uv = ndc.xy * 0.5 + 0.5;
	if (uv.x <= 0.0 || uv.x >= 1.0 || uv.y <= 0.0 || uv.y >= 1.0 || ndc.z >= 1.0)
	{
		return 1.0;
	}

	float texel = lighting.shadowParams.y;
	float visibility = 0.0;
	if (lighting.shadowParams.z > 0.5)
	{
		// Soft: 3 x 3 taps, each blending 2 x 2 texels (linear comparison sampler).
		for (int y = -1; y <= 1; y++)
		{
			for (int x = -1; x <= 1; x++)
			{
				visibility += texture(sunShadowMap, vec3(uv + vec2(x, y) * texel, ndc.z));
			}
		}
		visibility /= 9.0;
	}
	else
	{
		// Hard: the texel's own result (sampled at its centre), so shadow edges are crisp texel steps.
		vec2 snapped = (floor(uv / texel) + 0.5) * texel;
		visibility = texture(sunShadowMap, vec3(snapped, ndc.z));
	}
	return mix(1.0, visibility, lighting.shadowParams.x);
}

float SunShadowSurface(vec3 position, vec3 normal)
{
	return SunShadow(position, normal, lighting.shadowParams.w);
}

// `shadowPosition`: the texel of the quad that casts the sprite's shadow; pushed towards the sun past its own entry.
float SunShadowSprite(vec3 shadowPosition)
{
	return SunShadow(shadowPosition, lighting.sunDirection.xyz, lighting.shadowParams.w * 1.5);
}

// `wrap`: 0 = Lambert, 1 = lit all round. `sunVisibility` scales the sun only; ambient and local lights reach into shadow.
vec3 ComputeLighting(vec3 position, vec3 normal, float wrap, float sunVisibility)
{
	// Hemisphere ambient: Z is up.
	vec3 light = mix(lighting.groundAmbient.rgb, lighting.skyAmbient.rgb, normal.z * 0.5 + 0.5);

	if (lighting.sunDirection.w > 0.5)
	{
		float ndl = dot(normal, lighting.sunDirection.xyz);
		light += lighting.sunColor.rgb * max((ndl + wrap) / (1.0 + wrap), 0.0) * sunVisibility;
	}

	float bands = lighting.fogParams.z;
	for (int i = 0; i < lighting.counts.x; i++)
	{
		Light source = lightBuffer.lights[i];
		vec3 toLight = source.positionRange.xyz - position;
		float distanceToLight = length(toLight);
		float range = max(source.positionRange.w, 0.001);
		if (distanceToLight >= range)
		{
			continue;
		}
		vec3 l = toLight / max(distanceToLight, 0.0001);
		float attenuation = LightFalloff(distanceToLight / range, bands);
		if (source.colorType.w > 0.5)
		{
			float cosAngle = dot(-l, source.directionCosInner.xyz);
			attenuation *= smoothstep(source.params.x, source.directionCosInner.w, cosAngle);
		}
		float ndl = dot(normal, l);
		light += source.colorType.rgb * attenuation * max((ndl + wrap) / (1.0 + wrap), 0.0);
	}
	return light;
}

// Fog by distance behind the camera's focus point along the view direction, so the foreground stays clear.
vec3 ApplyFog(vec3 color, vec3 position)
{
	if (lighting.fogColor.w < 0.5)
	{
		return color;
	}
	vec3 toFocus = lighting.fogOrigin.xyz - lighting.cameraPosition.xyz;
	float focusDistance = length(toFocus);
	float distanceToFocus = length(position - lighting.fogOrigin.xyz);
	if (focusDistance > 0.001)
	{
		distanceToFocus = max(dot(position - lighting.fogOrigin.xyz, toFocus / focusDistance), 0.0);
	}
	float range = max(lighting.fogParams.y - lighting.fogParams.x, 0.001);
	float amount = clamp((distanceToFocus - lighting.fogParams.x) / range, 0.0, 1.0);
	return mix(color, lighting.fogColor.rgb, amount);
}

// From world-position derivatives, turned to face the camera (a sprite has no back).
vec3 QuadNormal(vec3 position)
{
	vec3 normal = normalize(cross(dFdx(position), dFdy(position)));
	if (dot(normal, lighting.cameraPosition.xyz - position) < 0.0)
	{
		normal = -normal;
	}
	return normal;
}
