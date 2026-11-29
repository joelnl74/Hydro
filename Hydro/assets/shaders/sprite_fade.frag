#version 450

#extension GL_GOOGLE_include_directive : require

#include "sprite_common.glsl"
#include "fade_dither.glsl"

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) flat in float texIndex;
layout(location = 3) flat in int entityID;
layout(location = 6) flat in vec3 fragEmission;

layout(location = 0) out vec4 outColor;
layout(location = 1) out int outEntityID;

void main()
{
	// The texture's alpha cuts out; the quad's alpha (the fade) dithers.
	vec4 texel = SampleTexture(int(texIndex), fragTexCoord);
	if (texel.a < 0.5 || FadeDiscards(fragColor.a, gl_FragCoord.xy))
	{
		discard;
	}
	vec4 color = vec4(texel.rgb * fragColor.rgb, 1.0);
	outColor = vec4(color.rgb + color.rgb * fragEmission, 1.0);
	outEntityID = entityID;
}
