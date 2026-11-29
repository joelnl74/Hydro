#version 450

#extension GL_GOOGLE_include_directive : require

#include "dof_common.glsl"

// Signed CoC per pixel from depth, measured along the view direction from the focus point.

layout(set = 0, binding = 0) uniform sampler2D sceneDepth;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out float outCoc;

void main()
{
	float depth = texelFetch(sceneDepth, ivec2(gl_FragCoord.xy), 0).r;
	// The cleared depth (the sky) lands on the far plane: as blurred as can be.
	vec4 world = dof.inverseViewProjection * vec4(fragUV * 2.0 - 1.0, depth, 1.0);
	world.xyz /= world.w;

	float distanceToFocus = dot(world.xyz, dof.focus.xyz) - dof.focus.w;
	float start = distanceToFocus < 0.0 ? dof.band.x : dof.band.y;
	float amount = clamp((abs(distanceToFocus) - start) * dof.band.z, 0.0, 1.0);
	outCoc = (distanceToFocus < 0.0 ? -amount : amount) * dof.band.w;
}
