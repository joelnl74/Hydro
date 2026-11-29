#pragma once
#include "../RecentProjects.h"

#include <filesystem>
#include <functional>

namespace Hydro
{
	// This Oxygen can't read that game's scripts, components and data, and saving would drop them.
	class GameMismatchDialog
	{
	public:
		std::function<void(const std::filesystem::path&)> OnOpenReadOnly;

		void Open(const std::filesystem::path& project, const GameInfo& game);
		// Before the hub and the dockspace.
		void OnImguiRender(const RecentProjects& recent);

	private:
		// Empty when none is known.
		std::filesystem::path FindEditor(const RecentProjects& recent) const;
		void Launch(const std::filesystem::path& editor) const;

	private:
		std::filesystem::path m_Project;
		GameInfo m_Game;
		bool m_OpenRequested = false;
	};
}
