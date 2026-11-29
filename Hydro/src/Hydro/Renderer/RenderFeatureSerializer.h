#pragma once
#include "Hydro/Renderer/RenderFeatures.h"

#include <yaml-cpp/yaml.h>

namespace Hydro
{
	class RenderFeatureSerializer
	{
	public:
		static void Serialize(YAML::Emitter& out, const RenderFeatureSettings& settings);
		// Missing keys and unknown names keep `settings`' current values.
		static void Deserialize(const YAML::Node& node, RenderFeatureSettings& settings);
	};
}
