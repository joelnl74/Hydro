#pragma once
#include <cstdint>

namespace Hydro
{
	struct RenderViewData;

	class SceneLightingBuffer
	{
	public:
		// A view that isn't forward lit this frame uploads zeros, and the shaders draw it unlit.
		static void Upload(RenderViewData& view, uint32_t frame);
	};
}
