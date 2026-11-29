#pragma once
#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace Hydro
{
	struct RenderViewData;

	class ViewCapture
	{
	public:
		// Right after the view's pass, when its image is readable.
		static void Record(VkCommandBuffer commandBuffer, RenderViewData& view, uint32_t frame);
		// After `frame`'s fence.
		static void Resolve(const std::vector<RenderViewData*>& views, uint32_t frame);
	};
}
