#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

namespace Hydro
{
	struct ThumbnailPixels
	{
		uint32_t Width = 0;
		uint32_t Height = 0;
		// RGBA8, first row = top
		std::vector<uint8_t> Pixels;
		// Draw a downscaled one with linear sampling; otherwise nearest keeps pixel art crisp.
		bool Downscaled = false;
		bool IsSheet = false;
	};

	// Pixels and files only: no GPU, no engine types.
	class ThumbnailBaker
	{
	public:
		static constexpr uint32_t MaxSize = 128;

		// A bigger image is averaged down to fit (colours weighted by alpha), keeping its aspect ratio.
		static ThumbnailPixels Downscale(const uint8_t* rgba, uint32_t width, uint32_t height);

		// With the version of the image it was made from.
		static bool Write(const std::filesystem::path& file, uint64_t sourceVersion, const ThumbnailPixels& thumbnail);
		// False when there is no file, it is damaged, or it was made from another version.
		static bool Read(const std::filesystem::path& file, uint64_t sourceVersion, ThumbnailPixels& thumbnail);
	};
}
