#pragma once
#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	struct FontData;
	class Font;

	enum class TextAlignH : uint8_t { Left = 0, Center, Right };
	enum class TextAlignV : uint8_t { Top = 0, Middle, Bottom };

	struct TextLayoutProperties
	{
		// Whole multiples of the font's pixels
		uint32_t Scale = 1;
		// The width lines are aligned in (and wrapped at); 0 = the widest line
		float BoxWidth = 0.0f;
		// Break lines at BoxWidth, on spaces (a word wider than the box breaks anywhere)
		bool Wrap = true;
		TextAlignH AlignH = TextAlignH::Left;
		// Times the font's line height
		float LineSpacing = 1.0f;
	};

	// In pixels from the text's top-left corner (Y down).
	struct TextGlyphQuad
	{
		// Top-left
		glm::vec2 Min{ 0.0f, 0.0f };
		// Bottom-right
		glm::vec2 Max{ 0.0f, 0.0f };
		// Page pixels, Y down
		glm::vec2 SourceMin{ 0.0f, 0.0f };
		glm::vec2 SourceMax{ 0.0f, 0.0f };
		uint32_t Page = 0;
		// How many visible characters come before it (UITextComponent::VisibleCharacters)
		uint32_t CharacterIndex = 0;
	};

	struct TextLayoutResult
	{
		std::vector<TextGlyphQuad> Glyphs;
		// The text's box: BoxWidth (or the widest line) by its lines' height
		glm::vec2 Size{ 0.0f, 0.0f };
		uint32_t LineCount = 0;
		// Characters that count for VisibleCharacters (not spaces or line breaks)
		uint32_t CharacterCount = 0;
	};

	// The layout never depends on how much is shown, so a typewriter reveal never moves anything.
	class TextLayout
	{
	public:
		// Missing characters draw as '?'; with `font`, each is logged once.
		static void Layout(const std::string& text, const FontData& data, const TextLayoutProperties& properties, TextLayoutResult& result,
			const Font* font = nullptr);
		// A malformed sequence gives U+FFFD and moves one byte.
		static uint32_t DecodeUTF8(const std::string& text, size_t& position);
	};
}
