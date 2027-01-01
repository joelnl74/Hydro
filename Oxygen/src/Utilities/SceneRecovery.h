#pragma once

#include <filesystem>

namespace Hydro
{
	class SceneRecovery
	{
	public:
		// Keep equal scene names in different folders separate. The sidecar is not a project asset.
		static std::filesystem::path PathFor(std::filesystem::path scene)
		{
			scene += ".autosave";
			return scene;
		}

		static bool IsNewer(const std::filesystem::path& scene)
		{
			std::error_code ec;
			const auto recovery = PathFor(scene);
			if (std::filesystem::is_regular_file(recovery, ec) == false)
			{
				return false;
			}
			const auto saved = std::filesystem::last_write_time(scene, ec);
			if (ec)
			{
				return false;
			}
			const auto autosaved = std::filesystem::last_write_time(recovery, ec);
			return ec.value() == 0 && autosaved > saved;
		}

		static bool FollowRename(const std::filesystem::path& from, const std::filesystem::path& to)
		{
			std::error_code ec;
			const auto source = PathFor(from);
			const auto target = PathFor(to);
			if (std::filesystem::is_regular_file(source, ec) == false)
			{
				return ec.value() == 0 || ec == std::errc::no_such_file_or_directory;
			}
			if (std::filesystem::exists(target, ec) || ec)
			{
				return false;
			}
			std::filesystem::rename(source, target, ec);
			return ec.value() == 0;
		}

		static bool Discard(const std::filesystem::path& scene)
		{
			std::error_code ec;
			const auto recovery = PathFor(scene);
			if (std::filesystem::is_regular_file(recovery, ec))
			{
				std::filesystem::remove(recovery, ec);
			}
			return ec.value() == 0 || ec == std::errc::no_such_file_or_directory;
		}
	};
}
