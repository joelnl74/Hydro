#pragma once
#include "EditorContext.h"
#include "Viewports/GameViewport.h"

#include <Hydro/Core/Application.h>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace Hydro
{
	struct EditorLaunchOptions
	{
		std::filesystem::path Project;
		std::string Scene;
		bool Play = false;
		uint32_t Frames = 120;
		std::filesystem::path Capture;
		bool Validate = false;
		bool Exit = false;

		static EditorLaunchOptions Parse(const ApplicationCommandLine& commandLine);
		bool IsAutomated() const { return Capture.empty() == false || Validate || Exit; }
	};

	class EditorLaunch
	{
	public:
		std::function<void(const std::filesystem::path&)> OnOpenProject;
		std::function<void(const std::filesystem::path&)> OnOpenScene;
		std::function<void()> OnPlay;

		EditorLaunch(const EditorLaunchOptions& options, EditorContext& context, GameViewport& gameViewport);

		// After the startup project.
		void Apply();
		void Update();

		bool IsAutomated() const { return m_Options.IsAutomated(); }
		bool HasProject() const { return m_Options.Project.empty() == false; }

	private:
		// By name (in the project's Assets/Scenes) or path; empty when there is none.
		static std::filesystem::path FindScene(const std::string& nameOrPath);
		// True when none warned.
		static bool ValidateProject();

	private:
		enum class Step : uint8_t { None, Waiting, Capturing, Done };

		EditorLaunchOptions m_Options;
		EditorContext& m_Context;
		GameViewport& m_GameViewport;
		Step m_Step = Step::None;
		uint32_t m_FramesLeft = 0;
	};
}
