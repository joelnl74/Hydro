#pragma once
#include "Hydro/Renderer/TextureImport.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Hydro
{
	class SpriteSlicer
	{
	public:
		// Row by row from the top-left. Names are "<RowName>_<column>" for named rows, else "<baseName>_<index>".
		static std::vector<SpriteRegion> SliceGrid(uint32_t width, uint32_t height, const SpriteSlicingConfig& slicing,
			const std::string& baseName);
		// Writes only the grid fields of `slicing`. False when the image is empty or holds a single sprite.
		static bool DetectGrid(const uint8_t* rgba, uint32_t width, uint32_t height, const TextureImportConfig& config,
			SpriteSlicingConfig& slicing);
		static bool DetectGrid(const std::filesystem::path& imagePath, const TextureImportConfig& config, SpriteSlicingConfig& slicing);
	};
}
