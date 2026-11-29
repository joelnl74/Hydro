#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Hydro
{
	class Texture2D;

	// In the font's pixels.
	struct FontGlyph
	{
		// Top-left in its page, Y down
		glm::vec2 SourcePosition{ 0.0f, 0.0f };
		// 0 for a glyph without ink (space)
		glm::vec2 SourceSize{ 0.0f, 0.0f };
		// From the pen (at the line's top) to the glyph's top-left, Y down
		glm::vec2 Offset{ 0.0f, 0.0f };
		// How far the pen moves after it
		float Advance = 0.0f;
		uint32_t Page = 0;
	};

	struct FontData
	{
		std::string Face;
		// The size it was made at, in pixels
		float Size = 0.0f;
		// Anti-aliased glyphs (info smooth=1): a smooth font, filtered Linear; else a pixel font
		bool Smooth = false;
		// From one line's top to the next's
		float LineHeight = 0.0f;
		// From a line's top to its baseline
		float Base = 0.0f;
		glm::vec2 PageSize{ 1.0f, 1.0f };
		// Relative to the .fnt file
		std::vector<std::string> PageFiles;
		// By Unicode code point
		std::unordered_map<uint32_t, FontGlyph> Glyphs;
		// (first << 32) | second -> extra advance
		std::unordered_map<uint64_t, float> Kerning;

		const FontGlyph* FindGlyph(uint32_t codepoint) const
		{
			const auto found = Glyphs.find(codepoint);
			return found != Glyphs.end() ? &found->second : nullptr;
		}

		float GetKerning(uint32_t first, uint32_t second) const
		{
			const auto found = Kerning.find(((uint64_t)first << 32) | (uint64_t)second);
			return found != Kerning.end() ? found->second : 0.0f;
		}
	};

	// Pixel fonts want nearest-filtered pages, smooth ones linear; a mismatch is warned about once.
	class Font : public Asset
	{
	public:
		Font(const FontData& data, std::vector<Ref<Texture2D>> pages)
			: m_Data(data), m_Pages(std::move(pages)) {}

		Font(const Font&) = delete;
		Font& operator=(const Font&) = delete;

		// nullptr (logged) on failure.
		static Ref<Font> LoadUncached(const std::filesystem::path& path);
		// False (with `error`) without a "common" line, pages or characters.
		static bool Parse(const std::string& text, FontData& data, std::string& error);

		static AssetType GetStaticType() { return AssetType::Font; }
		AssetType GetType() const override { return GetStaticType(); }

		const FontData& GetData() const { return m_Data; }
		uint32_t GetPageCount() const { return (uint32_t)m_Pages.size(); }
		// Null for an index out of range.
		const Ref<Texture2D>& GetPage(uint32_t index) const;

		// True only the first time for `codepoint`, so a missing character is logged once per font.
		bool ShouldReportMissing(uint32_t codepoint) const;

	private:
		FontData m_Data;
		std::vector<Ref<Texture2D>> m_Pages;
		mutable std::unordered_set<uint32_t> m_ReportedMissing;
	};
}
