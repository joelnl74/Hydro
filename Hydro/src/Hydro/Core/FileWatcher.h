#pragma once

#include <filesystem>
#include <vector>

namespace Hydro
{
	// Compares last-write times on Poll; watches files, not directories.
	class FileWatcher
	{
	public:
		FileWatcher() = default;
		explicit FileWatcher(const std::vector<std::filesystem::path>& files);

		bool Poll();

		const std::vector<std::filesystem::path>& GetFiles() const { return m_Paths; }

	private:
		struct FileState
		{
			bool Exists = false;
			std::filesystem::file_time_type LastWrite{};

			bool operator==(const FileState& other) const { return Exists == other.Exists && LastWrite == other.LastWrite; }
		};

		static FileState ReadState(const std::filesystem::path& path);

	private:
		std::vector<std::filesystem::path> m_Paths;
		std::vector<FileState> m_States;
	};
}
