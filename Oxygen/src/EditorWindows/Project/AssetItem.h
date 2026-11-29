#pragma once
#include "Hydro/Asset/Asset.h"

#include <filesystem>
#include <string>

namespace Hydro
{
	enum class AssetItemType { Folder, Scene, Prefab, Texture, Animation, Material, Model, RenderProfile, Font, Terrain,
		Definition, DataTable, Shader };

	struct AssetItem
	{
		std::filesystem::path Path; // absolute
		std::string DisplayName;
		AssetItemType Type = AssetItemType::Folder;
		AssetHandle Handle = 0;     // 0 for folders
	};
}
