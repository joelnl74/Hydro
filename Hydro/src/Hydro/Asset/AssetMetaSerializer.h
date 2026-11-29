#pragma once
#include "Hydro/Asset/Asset.h"

#include <filesystem>

namespace Hydro
{
	// Files Hydro writes keep the handle in a "Handle:" first line; other files (images) in a "<file>.hymeta" sidecar.
	class AssetMetaSerializer
	{
	public:
		static constexpr const char* FileExtension = ".hymeta";
		static constexpr const char* HandleKey = "Handle";

		static bool StoresHandleInFile(AssetType type);
		static std::filesystem::path GetSidecarPath(const std::filesystem::path& file);
		static bool IsSidecar(const std::filesystem::path& path);

		// 0 when the file has none or can't be read.
		static AssetHandle ReadHandle(const std::filesystem::path& file, AssetType type);
		static bool WriteHandle(const std::filesystem::path& file, AssetType type, AssetHandle handle);
	};
}
