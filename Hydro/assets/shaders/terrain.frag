#version 450

#extension GL_GOOGLE_include_directive : require

#include "lighting.glsl"
#include "normal_mapping.glsl"

// Per art pixel the layer with the highest painted weight + edge noise + texture height wins; near the border its
// colour mixes with the runner-up's in two steps. fragUV is in the terrain's own space, so the pattern stays put.

layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) flat in int entityID;
layout(location = 4) in vec3 fragWorldPos;

// Must match TerrainSurfaceUniform in Renderer3D.cpp (std140, 224 bytes).
layout(set = 1, binding = 0) uniform TerrainSurface {
    vec4 layerTint[4];
    vec4 layerTiling[4]; // xy: repeats per metre, z: normal strength (0 = no normal map)
    vec4 roughness;      // per layer, weight units
    vec4 blend;          // per layer: width of the mixed band, weight units
    vec4 heightBlend;    // per layer: how much the texture's brightness raises its score
    vec4 weightMap;      // xy: 1 / metres the weight map covers, z: layer count
    vec4 noise;          // x: cluster size (art pixels), y: share of per-pixel noise
    uvec4 seed;          // x
} surface;
layout(set = 1, binding = 1) uniform sampler2D weightMap; // RGBA: one layer per channel
layout(set = 1, binding = 2) uniform sampler2D layer0;
layout(set = 1, binding = 3) uniform sampler2D layer1;
layout(set = 1, binding = 4) uniform sampler2D layer2;
layout(set = 1, binding = 5) uniform sampler2D layer3;
layout(set = 1, binding = 6) uniform sampler2D layerNormal0;
layout(set = 1, binding = 7) uniform sampler2D layerNormal1;
layout(set = 1, binding = 8) uniform sampler2D layerNormal2;
layout(set = 1, binding = 9) uniform sampler2D layerNormal3;

layout(location = 0) out vec4 outColor;
layout(location = 1) out int outEntityID;

const float ArtPixelsPerMetre = 32.0;
const uint TagSplatCluster = 4u;
const uint TagSplatPixel = 5u;

uint HashStep(uint h, uint value)
{
	h ^= value;
	h *= 0x01000193u;
	h ^= h >> 15;
	h *= 0x2C1B3C6Du;
	h ^= h >> 12;
	h *= 0x297A2D39u;
	h ^= h >> 15;
	return h;
}

float Hash01(uint seed, int x, int y, int layer, uint tag)
{
	uint h = 0x811C9DC5u;
	h = HashStep(h, seed);
	h = HashStep(h, uint(x));
	h = HashStep(h, uint(y));
	h = HashStep(h, uint(layer));
	h = HashStep(h, tag);
	return float(h) / 4294967296.0;
}

// Value noise with a lattice every `cluster` art pixels plus a share of per-pixel noise. 0..1.
float EdgeNoise(ivec2 pixel, int layer)
{
	uint seed = surface.seed.x;
	float cluster = surface.noise.x;
	vec2 g = vec2(pixel) / cluster;
	vec2 cell = floor(g);
	vec2 f = g - cell;
	f = f * f * (3.0 - 2.0 * f);
	ivec2 c = ivec2(cell);
	float v00 = Hash01(seed, c.x, c.y, layer, TagSplatCluster);
	float v10 = Hash01(seed, c.x + 1, c.y, layer, TagSplatCluster);
	float v01 = Hash01(seed, c.x, c.y + 1, layer, TagSplatCluster);
	float v11 = Hash01(seed, c.x + 1, c.y + 1, layer, TagSplatCluster);
	float clustered = mix(mix(v00, v10, f.x), mix(v01, v11, f.x), f.y);
	float single = Hash01(seed, pixel.x, pixel.y, layer, TagSplatPixel);
	return mix(clustered, single, surface.noise.y);
}

vec4 SampleLayer(int layer, vec2 position)
{
	vec2 uv = position * surface.layerTiling[layer].xy;
	switch (layer)
	{
		case 0: return texture(layer0, uv) * surface.layerTint[0];
		case 1: return texture(layer1, uv) * surface.layerTint[1];
		case 2: return texture(layer2, uv) * surface.layerTint[2];
		default: return texture(layer3, uv) * surface.layerTint[3];
	}
}

vec3 SampleLayerNormal(int layer, vec2 position)
{
	float strength = surface.layerTiling[layer].z;
	if (strength <= 0.0)
	{
		return vec3(0.0, 0.0, 1.0);
	}
	vec2 uv = position * surface.layerTiling[layer].xy;
	vec3 encoded;
	switch (layer)
	{
		case 0: encoded = texture(layerNormal0, uv).rgb; break;
		case 1: encoded = texture(layerNormal1, uv).rgb; break;
		case 2: encoded = texture(layerNormal2, uv).rgb; break;
		default: encoded = texture(layerNormal3, uv).rgb; break;
	}
	return DecodeTangentNormal(encoded, strength);
}

// An albedo's brightness stands in for its height (HeightBlend).
float Luminance(vec3 colour)
{
	return dot(colour, vec3(0.299, 0.587, 0.114));
}

void main()
{
	// Taken before any return.
	SurfaceDerivatives derivatives = GetSurfaceDerivatives(fragWorldPos, fragUV);

	ivec2 pixel = ivec2(floor(fragUV * ArtPixelsPerMetre));
	vec2 centre = (vec2(pixel) + 0.5) / ArtPixelsPerMetre;

	// Filtered between texels: constant within an art pixel, smooth across the map.
	vec4 weights = texture(weightMap, centre * surface.weightMap.xy);

	// The highest score wins (the first on a tie); the second highest is the one it blends with.
	int layerCount = int(surface.weightMap.z + 0.5);
	int best = 0;
	int second = 0;
	float bestScore = -1.0e9;
	float secondScore = -1.0e9;
	vec4 albedos[4];
	for (int layer = 0; layer < 4; layer++)
	{
		if (layer >= layerCount)
		{
			break;
		}
		albedos[layer] = SampleLayer(layer, centre);
		// Height is the texture's own brightness, not the tint's, so a darker tinted copy of a layer has the same height.
		float height = Luminance(albedos[layer].rgb / max(surface.layerTint[layer].rgb, vec3(1.0e-3)));
		float score = weights[layer] + (EdgeNoise(pixel, layer) - 0.5) * surface.roughness[layer]
			+ (height - 0.5) * surface.heightBlend[layer];
		if (score > bestScore)
		{
			second = best;
			secondScore = bestScore;
			best = layer;
			bestScore = score;
		}
		else if (score > secondScore)
		{
			second = layer;
			secondScore = score;
		}
	}

	// Mixed with the runner-up inside the blend band: 50 % where the scores tie, 75 % halfway out.
	vec4 albedo = albedos[best];
	float band = 0.5 * (surface.blend[best] + surface.blend[second]);
	float share = 1.0;
	if (layerCount > 1 && band > 0.0)
	{
		share = clamp(0.5 + 0.5 * (bestScore - secondScore) / band, 0.5, 1.0);
		share = floor(share * 4.0 + 0.5) / 4.0;
		albedo = mix(albedos[second], albedos[best], share);
	}
	albedo *= fragColor;
	if (IsForwardLit() == false)
	{
		outColor = vec4(albedo.rgb, 1.0);
		outEntityID = entityID;
		return;
	}

	vec3 normal = normalize(fragNormal);
	if (gl_FrontFacing == false)
	{
		normal = -normal;
	}
	// Pixel snap: light, shadow and fog at the art pixel's centre, as the albedo already is.
	vec3 position = fragWorldPos;
	if (SnapsToTexels())
	{
		position += TexelCentreOffset(derivatives, fragUV, vec2(ArtPixelsPerMetre));
	}
	// The shadow lookup keeps the surface's own normal; the light uses the layers' normal maps, mixed as the albedos.
	float sun = SunShadowSurface(position, normal);
	vec3 mapped = SampleLayerNormal(best, centre);
	if (share < 1.0)
	{
		mapped = mix(SampleLayerNormal(second, centre), mapped, share);
	}
	normal = ApplyTangentNormal(normal, derivatives, mapped);
	vec3 lit = albedo.rgb * ComputeLighting(position, normal, 0.5, sun);
	outColor = vec4(ApplyFog(lit, position), 1.0);
	outEntityID = entityID;
}
