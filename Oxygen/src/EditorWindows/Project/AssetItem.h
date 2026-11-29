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
		// absolute
		std::filesystem::path Path;
		std::string DisplayName;
		AssetItemType Type = AssetItemType::Folder;
		// 0 for folders
		AssetHandle Handle = 0;
	};
}
