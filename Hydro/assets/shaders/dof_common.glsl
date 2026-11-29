// CoC is signed, in full-size pixels: negative in front of the focus point, positive behind, 0 in the sharp band.

// Must match DepthOfFieldPushConstants in VulkanGPUData.h (std430, 112 bytes).
layout(push_constant) uniform DepthOfFieldPushConstants {
	// Clip space -> world
	mat4 inverseViewProjection;
	// xyz: the view direction (unit length); w: dot(focus point, direction)
	vec4 focus;
	// x: near start, y: far start (metres), z: 1 / range, w: largest radius in full-size pixels
	vec4 band;
	// xy: one texel of the pass's source in UV; z: largest radius in this pass's pixels; w: the gather's step
	vec4 texel;
} dof;
