// Must match FrameLightingUniform in VulkanGPUData.h (std140, 224 bytes).
layout(set = 0, binding = 2) uniform FrameLighting {
    vec4 cameraPosition;
    // Xyz towards the sun (unit length), w = 1 when there is a sun
    vec4 sunDirection;
    // Rgb, times its intensity
    vec4 sunColor;
    // What surfaces facing up get
    vec4 skyAmbient;
    // And facing down
    vec4 groundAmbient;
    // w = 1 when fog is on
    vec4 fogColor;
    // x start, y end (metres from fogOrigin), z bands of the point lights' falloff
    vec4 fogParams;
    // x lights, y = 1 when the view is forward lit, z = 1 when it has a sun shadow map, w = 1 when lighting snaps to texel centres
    ivec4 counts;
    // xyz: what the camera looks at (its point on the ground); w: seconds (wraps every hour), set even when the view isn't forward lit
    // (animated materials)
    vec4 fogOrigin;
    // World -> the sun shadow map's clip space (xy -1..1, z 0..1)
    mat4 shadowMatrix;
    // x strength, y one texel in UV, z 1 = soft (3 x 3) / 0 = hard, w normal offset (metres)
    vec4 shadowParams;
} lighting;
