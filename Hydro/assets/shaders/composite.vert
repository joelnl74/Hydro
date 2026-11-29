#version 450

// Fullscreen triangle from the vertex index (no vertex buffer): vkCmdDraw(3).

layout(location = 0) out vec2 fragUV;

void main()
{
	vec2 position = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
	fragUV = position;
	gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
