#pragma once
#include "Hydro/Core/UUID.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace Hydro
{
	// 0 = no asset. Components and saved files store handles, never paths.
	using AssetHandle = UUID;

	// Saved by name in .hymeta files: add new types at the end and keep the names stable.
	enum class AssetType : uint16_t
	{
		None = 0,
		Texture2D,
		Scene,
		Prefab,
		SpriteAnimation,
		Material,
		Mesh,
		RenderProfile,
		Font,
		Terrain,
		Definition,
		DataTable,
		// Only registered: Renderer3D compiles it from its file, never loaded through the AssetManager.
		Shader
	};

	const char* AssetTypeToString(AssetType type);
	AssetType AssetTypeFromString(const std::string& name);
	AssetType GetAssetTypeFromExtension(const std::filesystem::path& path);

	class Asset
	{
	public:
		virtual ~Asset() = default;

		AssetHandle GetHandle() const { return m_Handle; }
		virtual AssetType GetType() const = 0;

	private:
		AssetHandle m_Handle = 0;

		friend class AssetManager;
	};
}
