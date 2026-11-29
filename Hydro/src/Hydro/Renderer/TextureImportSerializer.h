#pragma once
#include "Hydro/Renderer/TextureImport.h"

#include <filesystem>

namespace Hydro
{
	// Keeps the file's Handle and Type keys. TODO(assets): the import config becomes part of the texture's asset metadata.
	class TextureImportSerializer
	{
	public:
		static constexpr const char* FileExtension = ".hymeta";

		static bool Serialize(const std::filesystem::path& filepath, const TextureImportConfig& config);
		// Missing keys keep their defaults. False when the file can't be read or has no TextureImport section.
		static bool Deserialize(const std::filesystem::path& filepath, TextureImportConfig& config);
	};
}
