#pragma once
#include "Project.h"

namespace Hydro
{
	// Missing keys keep their defaults, so older project files still load.
	class ProjectSerializer
	{
	public:
		ProjectSerializer(const Ref<Project>& project);

		bool Serialize(const std::filesystem::path& filepath);
		bool Deserialize(const std::filesystem::path& filepath);

		// Without opening it. False when the file can't be read.
		static bool ReadGame(const std::filesystem::path& filepath, GameInfo& game);

	private:
		Ref<Project> m_Project;
	};
}
