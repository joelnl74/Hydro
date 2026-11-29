#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColor;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in float inTexIndex;
// -1 = none.
layout(location = 4) in int inEntityID;
layout(location = 5) in vec3 inShadowPosition;
layout(location = 6) in vec3 inEmission;

layout(binding = 0) uniform UniformBufferObject {
    mat4 mvp;
} ubo;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec2 fragTexCoord;
layout(location = 2) flat out float texIndex;
layout(location = 3) flat out int entityID;
// World space: the quads' vertices already are.
layout(location = 4) out vec3 fragWorldPos;
layout(location = 5) out vec3 fragShadowPos;
layout(location = 6) flat out vec3 fragEmission;

void main() {
    gl_Position = ubo.mvp * vec4(inPosition, 1.0);
    fragColor = inColor;
	fragTexCoord = inTexCoord;
	texIndex = inTexIndex;
	entityID = inEntityID;
	fragWorldPos = inPosition;
	fragShadowPos = inShadowPosition;
	fragEmission = inEmission;
}
