#version 450

#extension GL_GOOGLE_include_directive : require

#include "sprite_common.glsl"

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) flat in float texIndex;
layout(location = 3) flat in int entityID;
layout(location = 6) flat in vec3 fragEmission;

layout(location = 0) out vec4 outColor;
// Entity-ID attachment (R32_SINT) of the Editor view; other views ignore it.
layout(location = 1) out int outEntityID;

void main()
{
	vec4 color = SampleTexture(int(texIndex), fragTexCoord) * fragColor;
	// Alpha 0 adds nothing when blended; the discard only stops the entity ID, so clicks pass through empty parts.
	if (color.a == 0.0)
	{
		discard;
	}
	outColor = vec4(color.rgb + color.rgb * fragEmission, color.a);
	outEntityID = entityID;
}
