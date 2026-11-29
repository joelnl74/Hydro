#pragma once
#include "Hydro/Renderer/MeshImporter.h"

#include <filesystem>

namespace Hydro
{
	// Keeps the file's Handle and Type keys.
	class MeshImportSerializer
	{
	public:
		static bool Serialize(const std::filesystem::path& sidecar, const MeshImportConfig& config, const MeshImportMapping& mapping);
		// Missing keys keep their defaults.
		static bool Deserialize(const std::filesystem::path& sidecar, MeshImportConfig& config, MeshImportMapping& mapping);
	};
}
