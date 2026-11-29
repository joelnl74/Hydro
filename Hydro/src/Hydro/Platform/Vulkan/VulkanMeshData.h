#pragma once
#include "Hydro/Core/Base.h"
#include "VulkanBuffer.h"
#include "VulkanVertexLayout.h"

namespace Hydro
{
	struct MeshBuffers
	{
		Scope<VulkanBuffer> Vertices;
		Scope<VulkanBuffer> Indices;
	};

	// In the order of mesh.vert's input locations.
	inline VertexBufferLayout GetMeshVertexLayout()
	{
		return VertexBufferLayout
		{
			{ "inPosition", ShaderDataType::Float3 },
			{ "inNormal", ShaderDataType::Float3 },
			{ "inUV", ShaderDataType::Float2 },
			{ "inColor", ShaderDataType::Float4 },
		};
	}
}
