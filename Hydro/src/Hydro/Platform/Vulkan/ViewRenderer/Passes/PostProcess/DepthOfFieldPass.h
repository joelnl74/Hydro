#pragma once
#include "Hydro/Platform/Vulkan/ViewRenderer/Passes/RenderPass.h"

namespace Hydro
{
	struct RenderViewData;

	// Needs HDR and shared depth.
	class DepthOfFieldPass : public RenderPass
	{
	public:
		static constexpr const char* PassName = "DepthOfField";

		explicit DepthOfFieldPass(bool hdr) : m_HDR(hdr) {}

		static void Init();
		static void Shutdown();
		static void Release(RenderViewData& view);

		const char* GetName() const override { return "DepthOfField"; }
		void Validate(const RenderGraphContext& context, std::vector<RenderValidationMessage>& out) const override;
		void Setup(RenderGraphBuilder& builder) override;
		void Record(RenderPassContext& context) override;

	private:
		bool m_HDR;
	};
}
