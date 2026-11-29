#pragma once
#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace Hydro
{
	struct RenderViewData;

	// Only the newest request's answer is kept; nothing waits.
	class EntityPicker
	{
	public:
		// Right after the view's pass, when its entity-ID image is readable.
		static void Record(VkCommandBuffer commandBuffer, RenderViewData& view, uint32_t frame);
		// After `frame`'s fence.
		static void Resolve(const std::vector<RenderViewData*>& views, uint32_t frame);
	};
}
