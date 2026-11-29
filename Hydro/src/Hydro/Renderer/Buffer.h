#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace Hydro
{
	enum class BufferUsage : uint8_t
	{
		Vertex = 0,
		// uint32_t indices
		Index,
		Uniform,
		Storage,
		// The CPU side of an upload to a GpuOnly buffer
		Staging
	};

	enum class BufferMemory : uint8_t
	{
		// Fastest for the GPU; filled once, from a staging buffer, at load time
		GpuOnly = 0,
		// Written by the CPU through a persistent mapping (per-frame data)
		HostVisible
	};

	struct BufferSpecification
	{
		BufferUsage Usage = BufferUsage::Vertex;
		BufferMemory Memory = BufferMemory::HostVisible;
		// bytes
		size_t Size = 0;
		std::string DebugName = "Buffer";
	};
}
