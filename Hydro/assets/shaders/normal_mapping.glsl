// Tangent frame from screen-space derivatives (Schueler 2013), so meshes need no tangents.
// Maps: red = +U, green = -V (up in the image), blue = out of the surface.

#include "surface_derivatives.glsl"

mat3 CotangentFrame(vec3 normal, SurfaceDerivatives d)
{
	vec3 dp2perp = cross(d.positionY, normal);
	vec3 dp1perp = cross(normal, d.positionX);
	vec3 tangent = dp2perp * d.uvX.x + dp1perp * d.uvY.x;
	vec3 bitangent = dp2perp * d.uvX.y + dp1perp * d.uvY.y;

	float scale = max(dot(tangent, tangent), dot(bitangent, bitangent));
	if (scale <= 1e-20)
	{
		// UVs that don't change across the pixel (a stretched single texel): no frame, keep the normal.
		return mat3(vec3(0.0), vec3(0.0), normal);
	}
	float inverseLength = inversesqrt(scale);
	return mat3(tangent * inverseLength, bitangent * inverseLength, normal);
}

// Not normalised: mix several, then ApplyTangentNormal.
vec3 DecodeTangentNormal(vec3 encoded, float strength)
{
	vec3 mapped = encoded * 2.0 - 1.0;
	mapped.y = -mapped.y; // green is up the image (-V); the frame's second column is +V
	mapped.xy *= strength;
	return mapped;
}

vec3 ApplyTangentNormal(vec3 normal, SurfaceDerivatives d, vec3 mapped)
{
	vec3 bent = CotangentFrame(normal, d) * mapped;
	float lengthSquared = dot(bent, bent);
	return lengthSquared > 1e-12 ? bent * inversesqrt(lengthSquared) : normal;
}

vec3 PerturbNormal(vec3 normal, SurfaceDerivatives d, vec3 encoded, float strength)
{
	return ApplyTangentNormal(normal, d, DecodeTangentNormal(encoded, strength));
}
