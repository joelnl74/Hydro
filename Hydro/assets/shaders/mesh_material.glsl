#ifndef MESH_MATERIAL_GLSL
#define MESH_MATERIAL_GLSL

layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) flat in int entityID;
layout(location = 4) in vec3 fragWorldPos;

// Must match MaterialUniform in Renderer3D.cpp (std140, 48 bytes).
layout(set = 1, binding = 0) uniform Material {
    vec4 tint;
    // rgb = colour * intensity
    vec4 emission;
    // Repeats per metre
    vec2 tiling;
    float alphaCutoff;
    // 0 = no normal map (binding 3 is the flat one)
    float normalStrength;
} material;
layout(set = 1, binding = 1) uniform sampler2D albedoTexture;
layout(set = 1, binding = 2) uniform sampler2D emissiveTexture;
// Tangent space, RGBA (linear), green up
layout(set = 1, binding = 3) uniform sampler2D normalTexture;

layout(location = 0) out vec4 outColor;
layout(location = 1) out int outEntityID;

#endif
