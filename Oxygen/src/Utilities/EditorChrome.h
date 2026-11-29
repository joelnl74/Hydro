#pragma once
#include <imgui/imgui.h>

#include <cstdint>

namespace Hydro
{
	struct PlayModeSettings;

	enum class ToolbarIcon : uint8_t
	{
		Play,
		Stop,
		Pause,
		Step
	};

	// Colours come from the caller, so it follows the theme.
	class EditorChrome
	{
	public:
		// nullptr if the font file was missing.
		static ImFont* GetBoldFont();

		static void DrawBrand(const ImVec4& accent);
		// Call between BeginMenuBar and EndMenuBar.
		static void DrawMenuBarWaterline(const ImVec4& color);

		static bool IconButton(const char* id, ToolbarIcon icon, float size, bool highlighted, const ImVec4& highlightColor,
			const char* tooltip);
		static void OutlineLastItem(const ImVec4& color, float thickness);

		// Always pair it with PopPlayModeTint.
		static void PushPlayModeTint(const PlayModeSettings& settings, bool playing);
		static void PopPlayModeTint();

	private:
		static int s_PushedTintColors;
	};
}
