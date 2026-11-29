// d: distance / radius (0 at the light, 1 at the edge). bands: 0 = smooth, 2+ = visible steps. Exactly 0 at the radius.
float LightFalloff(float d, float bands)
{
	if (d >= 1.0)
	{
		return 0.0;
	}
	float d2 = d * d;
	float falloff = (1.0 - d2) * (1.0 - d2) / (1.0 + 6.0 * d2);
	if (bands >= 2.0)
	{
		falloff = floor(falloff * bands + 0.5) / bands;
	}
	return falloff;
}
