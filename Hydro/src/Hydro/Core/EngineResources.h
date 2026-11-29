#pragma once
#include <filesystem>
#include <vector>

namespace Hydro
{
	struct EngineResourcesSpecification
	{
		// Looked in before the copy next to the exe, so a development build edits the real files. Empty in packaged builds.
		std::vector<std::filesystem::path> DevelopmentDirectories;
	};

	class EngineResources
	{
	public:
		static void Init(const EngineResourcesSpecification& specification);
		static void Shutdown();

		// Absolute paths are returned as they are.
		static std::filesystem::path Resolve(const std::filesystem::path& relativePath);
		static std::filesystem::path GetStagedDirectory();
	};
}
