#ifndef SURFACE_DERIVATIVES_GLSL
#define SURFACE_DERIVATIVES_GLSL

// Take them at the top of main: derivatives are undefined after a discard or early return.
struct SurfaceDerivatives
{
	vec3 positionX;
	vec3 positionY;
	vec2 uvX;
	vec2 uvY;
};

SurfaceDerivatives GetSurfaceDerivatives(vec3 position, vec2 uv)
{
	SurfaceDerivatives d;
	d.positionX = dFdx(position);
	d.positionY = dFdy(position);
	d.uvX = dFdx(uv);
	d.uvY = dFdy(uv);
	return d;
}

// Offset from this pixel to the centre of the texel it samples; lighting taken there is constant across a texel.
// `texelsPerUv`: the texture's size in texels per unit of `uv`.
vec3 TexelCentreOffset(SurfaceDerivatives d, vec2 uv, vec2 texelsPerUv)
{
	vec2 texel = uv * texelsPerUv;
	// In UV
	vec2 toCentre = (floor(texel) + 0.5 - texel) / texelsPerUv;
	// The screen step (x, y) that moves the UV by toCentre: toCentre = uvX * x + uvY * y.
	float determinant = d.uvX.x * d.uvY.y - d.uvX.y * d.uvY.x;
	if (abs(determinant) < 1e-14)
	{
		return vec3(0.0);
	}
	float x = (toCentre.x * d.uvY.y - toCentre.y * d.uvY.x) / determinant;
	float y = (d.uvX.x * toCentre.y - d.uvX.y * toCentre.x) / determinant;
	return d.positionX * x + d.positionY * y;
}

#endif
