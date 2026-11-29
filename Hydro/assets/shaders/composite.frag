#version 450

// The pipeline multiplies by this twice (BlendMode::Multiply2x), so the light is halved: 1 leaves the scene as it is.
// Every array element is the light buffer; only the first is read.
layout(binding = 0) uniform sampler2D inLightBuffer[32];

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
	vec3 light = texture(inLightBuffer[0], fragUV).rgb;
	outColor = vec4(light * 0.5, 1.0);
}
