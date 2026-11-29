#pragma once
#include "Hydro/Platform/Vulkan/ViewRenderer/Passes/RenderPass.h"

#include <vulkan/vulkan.h>

namespace Hydro
{
	class VulkanRenderTarget;
	struct RenderViewData;

	// Skips itself without a shadow-casting sun.
	class ShadowMapPass : public RenderPass
	{
	public:
		static constexpr const char* PassName = "SunShadows";

		static void Init();
		static void Shutdown();
		// Before the uploads.
		static void Prepare(RenderViewData& view);
		static VkSampler GetSampler();
		static const VulkanRenderTarget& GetEmptyMap();

		const char* GetName() const override { return "SunShadows"; }
		void Validate(const RenderGraphContext& context, std::vector<RenderValidationMessage>& out) const override;
		void Setup(RenderGraphBuilder& builder) override;
		void Record(RenderPassContext& context) override;
	};
}
