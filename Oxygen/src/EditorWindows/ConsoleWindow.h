#pragma once
#include "../EditorSettings.h"

#include <Hydro/Core/Log.h>

#include <imgui/imgui.h>

#include <cstdint>
#include <deque>
#include <vector>

namespace Hydro
{
	// Includes messages from before it opened (the last Log::MaxKeptMessages).
	class ConsoleWindow
	{
	public:
		void OnImguiRender(ConsoleSettings& settings);

		bool& IsOpen() { return m_Open; }

		// This window only; the log files and terminal keep their messages.
		void Clear();

	private:
		void PullNewMessages();
		bool PassesFilter(const LogMessage& message) const;

	private:
		bool m_Open = true;

		std::deque<LogMessage> m_Messages;
		uint64_t m_LastSequence = 0;
		// Reused every frame
		std::vector<LogMessage> m_Incoming;

		// Text filter: "-word" excludes, "a,b" matches either.
		bool m_ShowLevel[5] = { true, true, true, true, true };
		ImGuiTextFilter m_TextFilter;
	};
}
