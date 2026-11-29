#pragma once
#include "EditorContext.h"

#include <Hydro/Core/Base.h>
#include <Hydro/Renderer/RenderView.h>
#include <Hydro/Renderer/SceneRenderer.h>

#include <imgui/imgui.h>

#include <cstdint>

namespace Hydro
{
	class GameViewport
	{
	public:
		explicit GameViewport(EditorContext& context);

		void Init();
		// While the GPU is idle (the application waits before detaching layers).
		void Shutdown();

		// Full screen changes outside the ImGui frame.
		void OnUpdate(float deltaTime, SceneRenderer& renderer);
		void OnImGuiRender();
		// Over everything else, so call it last in the frame.
		void DrawFullscreen();
		// Not Escape: the game uses it for Back.
		void UpdateKeys();

		void SetFullscreen(bool fullscreen);
		bool IsFullscreen() const { return m_Fullscreen; }
		bool IsCapturePending() const { return m_View->IsCapturePending(); }
		uint32_t GetWidth() const { return m_View->GetWidth(); }
		uint32_t GetHeight() const { return m_View->GetHeight(); }

	private:
		// A pending capture is requested here, at the fixed capture size if that option is on.
		void Resize(uint32_t width, uint32_t height);
		// View pixels, Y up.
		void UpdatePointer(const ImVec2& imagePosition, const ImVec2& imageSize);
		void DrawStatus(const ImVec2& textPosition);

	private:
		EditorContext& m_Context;
		Scope<RenderView> m_View;
		bool m_Visible = false;
		// False when the view found no primary camera last frame
		bool m_SceneHasCamera = true;
		bool m_Fullscreen = false;
		// Bring the full screen view to the front on its first frame
		bool m_FocusFullscreen = false;
		// The editor's window went full screen for the game, and goes back with it
		bool m_WindowFullscreenByGame = false;
		// -1 nothing, 0 / 1: change the window in OnUpdate, outside the ImGui frame
		int m_PendingWindowFullscreen = -1;
		// F11 last frame, so holding it toggles once
		bool m_FullscreenKeyDown = false;
		// Seconds left to show how to leave full screen
		float m_FullscreenHintTime = 0.0f;
	};
}
