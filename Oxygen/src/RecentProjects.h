#pragma once
#include <Hydro/Project/Project.h>

#include <filesystem>
#include <string>
#include <vector>

namespace Hydro
{
	enum class ProjectCompatibility : uint8_t
	{
		// Made with this game
		Compatible,
		// No game types yet: any build can open it
		Generic,
		// Another game's project: this build can't edit it safely
		OtherGame
	};

	struct RecentProject
	{
		// The .hyproj, absolute
		std::filesystem::path Path;
		std::string Name;
		GameInfo Game;
		// Local time, "YYYY-MM-DD HH:MM"
		std::string LastOpened;
		// The Oxygen that last opened it (to launch another game's editor)
		std::filesystem::path Editor;

		ProjectCompatibility GetCompatibility() const;
	};

	// Most recent first, per user.
	class RecentProjects
	{
	public:
		static constexpr size_t MaxCount = 10;

		// Missing or unreadable file: an empty list (logged when unreadable).
		void Load(const std::filesystem::path& path);
		bool Save(const std::filesystem::path& path) const;

		// Replaces an entry with the same path.
		void Add(RecentProject project);
		void Remove(const std::filesystem::path& path);

		const std::vector<RecentProject>& GetEntries() const { return m_Entries; }

		// Local time, "YYYY-MM-DD HH:MM".
		static std::string Now();

	private:
		std::vector<RecentProject> m_Entries;
	};
}
