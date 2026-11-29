#version 450

// TEMPORARY: the spike box.

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColor;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in float inTexIndex;

layout(binding = 0) uniform UniformBufferObject {
    mat4 mvp;
} ubo;

// Must match SpikeBoxPushConstants in Renderer2D.cpp (80 bytes).
layout(push_constant) uniform PushConstants {
    mat4 model;
    vec4 color;
} push;

layout(location = 0) out vec4 fragColor;

void main()
{
	gl_Position = ubo.mvp * push.model * vec4(inPosition, 1.0);
	fragColor = inColor * push.color;
}
