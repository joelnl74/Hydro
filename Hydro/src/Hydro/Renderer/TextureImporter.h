#pragma once
#include "Hydro/Renderer/Image.h"
#include "Hydro/Renderer/TextureImport.h"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace Hydro
{
	struct ImportedTexture
	{
		// Width, Height, Format, Usage = Texture
		ImageSpecification Specification;
		// Width * Height * 4 bytes (RGBA8, first row = top), colour key applied
		std::vector<uint8_t> Pixels;
		// What the file's .hymeta (or the fallback) asked for, sliced when needed
		TextureImportConfig Config;
	};

	// No Vulkan, so it can run anywhere.
	class TextureImporter
	{
	public:
		// `fallback` is used when the file has no .hymeta.
		static bool Import(const std::filesystem::path& absolutePath, const TextureImportConfig& fallback, ImportedTexture& imported);

		// 0 without one. Part of a texture's version, so new settings reload it.
		static int64_t GetImportConfigVersion(const std::filesystem::path& absolutePath);
	};
}
