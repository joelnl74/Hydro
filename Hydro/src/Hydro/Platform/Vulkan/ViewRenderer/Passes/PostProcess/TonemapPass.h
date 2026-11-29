#pragma once
#include "Hydro/Platform/Vulkan/ViewRenderer/Passes/RenderPass.h"

namespace Hydro
{
	class TonemapPass : public RenderPass
	{
	public:
		static constexpr const char* PassName = "Tonemap";

		TonemapPass(bool bloom, bool depthOfField) : m_Bloom(bloom), m_DepthOfField(depthOfField) {}

		const char* GetName() const override { return "HDR"; }
		void Setup(RenderGraphBuilder& builder) override;
		void Record(RenderPassContext& context) override;

	private:
		bool m_Bloom;
		bool m_DepthOfField;
	};
}
