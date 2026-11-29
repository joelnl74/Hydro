#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

namespace Hydro
{
	class ImageWriter
	{
	public:
		// `rgba`: tightly packed RGBA8, rows top to bottom. False (logged) when the file can't be written.
		static bool WritePNG(const std::filesystem::path& path, uint32_t width, uint32_t height, const uint8_t* rgba);
		// Fixed settings, so the same pixels always give the same bytes.
		static bool EncodePNG(uint32_t width, uint32_t height, const uint8_t* rgba, std::vector<uint8_t>& out);
	};
}
