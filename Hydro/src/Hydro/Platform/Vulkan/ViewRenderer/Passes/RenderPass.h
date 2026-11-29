#pragma once
#include "Hydro/Renderer/RenderGraph.h"

#include <string>
#include <vector>

namespace Hydro
{
	// One instance per view's graph, so a pass may keep per-view state between frames.
	class RenderPass : public RenderFeature
	{
	public:
		virtual void Record(RenderPassContext& context) = 0;

	protected:
		void AddRecordedPass(RenderGraphBuilder& builder, const char* name, RenderStage stage, std::vector<std::string> reads,
			std::vector<std::string> writes);
	};
}
