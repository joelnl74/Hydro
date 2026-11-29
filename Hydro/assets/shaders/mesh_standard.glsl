// Needs lighting.glsl and normal_mapping.glsl included first.

#include "mesh_material.glsl"

void ShadeStandardMesh()
{
	vec2 uv = fragUV * material.tiling;
	SurfaceDerivatives derivatives = GetSurfaceDerivatives(fragWorldPos, uv); // before the discard
	vec4 albedo = texture(albedoTexture, uv) * material.tint * fragColor;
	if (albedo.a < material.alphaCutoff)
	{
		discard;
	}
	vec3 emissive = texture(emissiveTexture, uv).rgb * material.emission.rgb;
	if (IsForwardLit() == false)
	{
		outColor = vec4(albedo.rgb + emissive, 1.0);
		outEntityID = entityID;
		return;
	}

	// A normal that faces away from the camera belongs to a back face seen through a cut-out: flip it.
	vec3 normal = normalize(fragNormal);
	if (gl_FrontFacing == false)
	{
		normal = -normal;
	}
	// Pixel snap: light, shadow and fog at the albedo texel's centre.
	vec3 position = fragWorldPos;
	if (SnapsToTexels())
	{
		position += TexelCentreOffset(derivatives, uv, vec2(textureSize(albedoTexture, 0)));
	}
	// The shadow lookup keeps the surface's own normal (its offset is about the geometry); the light uses the map's.
	float sun = SunShadowSurface(position, normal);
	if (material.normalStrength > 0.0)
	{
		normal = PerturbNormal(normal, derivatives, texture(normalTexture, uv).rgb, material.normalStrength);
	}
	vec3 lit = albedo.rgb * ComputeLighting(position, normal, 0.5, sun) + emissive;
	outColor = vec4(ApplyFog(lit, position), 1.0);
	outEntityID = entityID;
}
