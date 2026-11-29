#version 450

// fragTexCoord: -1..1 across the quad. fragColor.a: strength at the centre. Blended with BlendMode::Darken.

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) flat in float texIndex;

layout(location = 0) out vec4 outColor;

void main()
{
	float distanceToCentre = length(fragTexCoord);
	if (distanceToCentre >= 1.0)
	{
		discard;
	}

	// Darkest in the middle, exactly 0 at the edge: no hard outline.
	float softness = 1.0 - smoothstep(0.0, 1.0, distanceToCentre);

	outColor = vec4(0.0, 0.0, 0.0, fragColor.a * softness);
}
