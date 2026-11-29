#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

#include <Hydro/Core/Base.h>
#include <Hydro/Utils/PlatformUtils.h>

namespace Hydro
{
	class BuildWindow
	{
	public:
		void OnImguiRender();

		bool& IsOpen() { return m_Open; }

		// The build packages what is on disk.
		std::function<void()> OnBeforeBuild;

	private:
		enum class BuildKind : uint8_t { Release, Distribution };
		enum class BuildState : uint8_t { Idle, Building, Succeeded, Failed, Cancelled };

		void StartBuild();
		void UpdateBuild();
		void RunGame();
		void OpenFolder();

		// The exe and the Builds folder are named after it.
		std::string GetProjectName() const;
		std::filesystem::path GetOutputDirectory() const;
		static const char* GetKindName(BuildKind kind);

	private:
		bool m_Open = false;
		BuildKind m_Kind = BuildKind::Release;
		BuildState m_State = BuildState::Idle;

		// Baked in by premake (HY_HYDRO_ROOT, HY_WORKSPACE_DIR), so nothing depends on the working directory.
		std::filesystem::path m_EngineRoot;
		std::filesystem::path m_WorkspaceRoot;
		bool m_RootsFound = false;

		Scope<Process> m_Process;
		std::string m_Log;
		bool m_ScrollToEnd = false;
		double m_StartTime = 0.0;
		double m_Duration = 0.0;
		int m_ExitCode = 0;
		// The kind can change after it finished.
		std::filesystem::path m_BuiltDirectory;
		std::string m_BuiltName;
	};
}
