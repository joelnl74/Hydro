#pragma once
#include "Hydro.h"

#include <cstdlib>
#include <filesystem>
#include <string>

namespace Hydro
{
	// Nothing depends on the working directory. Without a project the project paths fall back to the user folder.
	class EditorPaths
	{
	public:
		// _dupenv_s: getenv is deprecated on Windows.
		static std::string ReadEnvironment(const char* name)
		{
#if defined(_WIN32)
			char* value = nullptr;
			size_t size = 0;
			if (_dupenv_s(&value, &size, name) != 0 || value == nullptr)
			{
				return std::string();
			}
			const std::string result = value;
			std::free(value);
			return result;
#else
			const char* value = std::getenv(name);
			return value != nullptr ? std::string(value) : std::string();
#endif
		}

		// %APPDATA%/Hydro/Oxygen: per user, not per repository or project.
		static std::filesystem::path GetUserDirectory()
		{
			if (const std::string appData = ReadEnvironment("APPDATA"); appData.empty() == false)
			{
				return std::filesystem::path(appData) / "Hydro" / "Oxygen";
			}
			if (const std::string home = ReadEnvironment("HOME"); home.empty() == false)
			{
				return std::filesystem::path(home) / ".config" / "Hydro" / "Oxygen";
			}
			return std::filesystem::current_path() / ".hydro-user";
		}

		static std::filesystem::path GetEditorSettingsPath() { return GetUserDirectory() / "EditorSettings.yaml"; }
		static std::filesystem::path GetImGuiIniPath() { return GetUserDirectory() / "imgui.ini"; }
		static std::filesystem::path GetRecentProjectsPath() { return GetUserDirectory() / "RecentProjects.yaml"; }

		// Runs in CreateApplication, before the log exists: never logs.
		static void PrepareUserDirectory(const std::filesystem::path& legacyDirectory)
		{
			std::error_code ec;
			std::filesystem::create_directories(GetUserDirectory(), ec);
			for (const std::filesystem::path& target : { GetEditorSettingsPath(), GetImGuiIniPath() })
			{
				const std::filesystem::path legacy = legacyDirectory / target.filename();
				if (std::filesystem::exists(target, ec) == false && std::filesystem::exists(legacy, ec))
				{
					std::filesystem::copy_file(legacy, target, ec);
				}
			}
		}

		// <project>/.hydro/Editor.yaml, not in git.
		static std::filesystem::path GetProjectEditorStatePath() { return GetProjectDirectory() / ".hydro" / "Editor.yaml"; }

		static std::filesystem::path GetProjectDirectory()
		{
			if (auto project = Project::GetActive(); project != nullptr && project->GetProjectDirectory().empty() == false)
			{
				return project->GetProjectDirectory();
			}

			return GetUserDirectory();
		}

		static std::filesystem::path GetAssetsDirectory()
		{
			if (auto project = Project::GetActive(); project != nullptr && project->GetProjectDirectory().empty() == false)
			{
				return project->GetAssetDirectory();
			}

			return GetUserDirectory() / "Assets";
		}

		static std::filesystem::path GetScenesDirectory() { return GetAssetsDirectory() / "Scenes"; }

		// <project>/.hydro/captures: a cache folder, not in git.
		static std::filesystem::path GetCapturesDirectory() { return GetProjectDirectory() / ".hydro" / "captures"; }
		static std::filesystem::path GetPrefabsDirectory() { return GetAssetsDirectory() / "Prefabs"; }

		static std::string ToFileName(const std::string& name)
		{
			std::string result;
			for (char c : name)
			{
				const bool invalid = c == '<' || c == '>' || c == ':' || c == '"' || c == '/' ||
					c == '\\' || c == '|' || c == '?' || c == '*' || (unsigned char)c < 32;
				result += invalid ? '_' : c;
			}

			return result.empty() ? "Untitled" : result;
		}

		// <project>/Assets/Prefabs/<name>.hyprefab
		static std::filesystem::path GetPrefabPath(const std::string& name)
		{
			return GetPrefabsDirectory() / (ToFileName(name) + PrefabSerializer::FileExtension);
		}
	};
}
