#pragma once
#include "Hydro/Renderer/Renderer2D.h"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	enum class TimerPhase : uint32_t
	{
		// The whole light buffer pass, shadows included
		LightBuffer = 0,
		Shadows = 1,
		Composite = 2
	};

	// Results are read a couple of frames late, once the frame's fence has signalled; nothing waits.
	class PassTimers
	{
	public:
		static void Init();
		static void Shutdown();

		// After the frame's fence.
		static void BeginFrame(VkCommandBuffer commandBuffer, uint32_t frame);
		static void EndFrame(VkCommandBuffer commandBuffer, uint32_t frame);
		static void FillStats(Statistics& stats);

		// Only when VK_EXT_debug_utils is on.
		static void BeginLabel(VkCommandBuffer commandBuffer, const char* name);
		static void EndLabel(VkCommandBuffer commandBuffer);

		// BeginPass returns the timer for EndPass.
		static uint32_t BeginPass(VkCommandBuffer commandBuffer, uint32_t frame, const std::string& name);
		static void EndPass(VkCommandBuffer commandBuffer, uint32_t frame, uint32_t timer);
		static const std::vector<PassTiming>& GetPassTimings();

		// Only the first few lit views are timed.
		static void BeginLitView();
		// Allowed inside a render pass.
		static void WritePhase(VkCommandBuffer commandBuffer, uint32_t frame, TimerPhase phase, bool end);
	};
}
