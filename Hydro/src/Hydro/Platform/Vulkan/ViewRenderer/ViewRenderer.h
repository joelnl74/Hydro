#pragma once
#include "Hydro/Renderer/Renderer2D.h"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace Hydro
{
	struct RenderViewData;

	class ViewRenderer
	{
	public:
		static void Init();
		static void Shutdown();

		static void RegisterView(RenderViewData& view);
		static void UnregisterView(RenderViewData& view);
		static void QueueView(RenderViewData& view);

		static void Render(VkCommandBuffer commandBuffer);
		// The window is minimized.
		static void DiscardFrame();

		static Statistics& GetFrameStats();
		static const Statistics& GetLastFrameStats();

		static std::vector<RenderValidationMessage> ValidateRenderFeatures(const RenderFeatureSettings& settings, bool editorView);
		// Binding 0, combined image sampler: the layout ImGui_ImplVulkan_AddTexture uses.
		static void WriteImGuiTexture(VkDescriptorSet set, VkImageView view, VkSampler sampler);

	private:
		static void RecordView(VkCommandBuffer commandBuffer, RenderViewData& view, uint32_t frame);
		static void ExecuteStage(RenderStage stage, RenderPassContext& context);
		static void UpdateRenderGraph(RenderViewData& view);
		static void ApplyViewResize(RenderViewData& view);
		// Only after `frame`'s fence and before the present pass is recorded.
		static void UpdateImGuiTextures(uint32_t frame);
		static void UpdateImGuiTextures(RenderViewData& view, uint32_t frame);
	};
}
