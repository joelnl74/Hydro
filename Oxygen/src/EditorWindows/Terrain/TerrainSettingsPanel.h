#pragma once
#include <Hydro/Asset/Asset.h>
#include <Hydro/Core/Base.h>
#include <Hydro/Terrain/Terrain.h>

#include <string>

namespace Hydro
{
	// Edited on a copy and applied when something changed.
	class TerrainSettingsPanel
	{
	public:
		static void Draw(const Ref<Terrain>& terrain);

		// The vendored ImGui has no SeparatorText.
		static void DrawSection(const char* title);
		// "none" or "missing" without a file name.
		static std::string GetAssetName(AssetHandle handle);
	};
}
