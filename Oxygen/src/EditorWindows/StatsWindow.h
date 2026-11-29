#pragma once
#include "RendererStatsWindow.h"

#include <Hydro/Core/Base.h>
#include <array>

namespace Hydro
{
	class Scene;

	class StatsWindow
	{
	public:
		void OnImguiRender(const Ref<Scene>& scene);

		bool& IsOpen() { return m_Open; }

	private:
		void RecordFrame(float frameMs);
		void DrawSummary();
		void DrawFrameTab();
		void DrawSceneTab(const Ref<Scene>& scene);

	private:
		// ~4 seconds at 60 fps
		static constexpr int HistorySize = 240;

		// Ms, ring buffer
		std::array<float, HistorySize> m_FrameTimes{};
		int m_HistoryOffset = 0;
		int m_HistoryCount = 0;

		float m_AvgMs = 0.0f, m_MinMs = 0.0f, m_MaxMs = 0.0f, m_OnePercentLowFps = 0.0f;

		bool m_Open = true;
		bool m_Paused = false;

		RendererStatsPanel m_RendererPanel;
	};
}
