#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/RendererSettings.h"

#include <string>
#include <filesystem>

namespace Hydro
{
	// Id is the stable compatibility key (never shown, never renamed). Empty Id: a generic project any Oxygen build can open.
	struct GameInfo
	{
		std::string Id;
		std::string Name;

		bool IsGeneric() const { return Id.empty(); }
	};

	struct ProjectConfig
	{
		std::string Name = "Untitled";
		GameInfo Game;

		// Relative to the project directory.
		std::filesystem::path AssetDirectory = "Assets";
		// 0 = the application decides.
		AssetHandle StartScene = 0;
		// An older file's start scene path; turned into `StartScene` once the registry exists.
		std::filesystem::path LegacyStartScene;
		// 0 = a new scene has only a camera.
		AssetHandle SceneTemplate = 0;

		RendererSettings Renderer;
	};

	// Data, not a subsystem: whoever opens it applies its settings.
	class Project
	{
	public:
		static constexpr const char* FileExtension = ".hyproj";

		ProjectConfig& GetConfig() { return m_Config; }
		const ProjectConfig& GetConfig() const { return m_Config; }

		const std::filesystem::path& GetProjectDirectory() const { return m_ProjectDirectory; }
		const std::filesystem::path& GetProjectFilePath() const { return m_ProjectFilePath; }
		std::filesystem::path GetAssetDirectory() const { return m_ProjectDirectory / m_Config.AssetDirectory; }

		static Ref<Project> GetActive() { return s_ActiveProject; }

		// Unsaved until SaveActive writes it to `projectFile`.
		static Ref<Project> New(const std::filesystem::path& projectFile);
		// On failure, returns nullptr and keeps the current project.
		static Ref<Project> Load(const std::filesystem::path& projectFile);
		static bool SaveActive();
		static void Close();

		// Opened by an editor built for another game: saving would drop the game's components it can't read. Every writer checks it.
		void SetReadOnly(bool readOnly) { m_ReadOnly = readOnly; }
		bool IsReadOnly() const { return m_ReadOnly; }
		// True (logged) when the active project is read-only.
		static bool RefusesWrite(const char* what, const std::filesystem::path& file);

		// A generic project that saves game types becomes the compiled game's (its .hyproj is saved).
		static void OnGameContentSaved();

		// Set by the game's RegisterGame; generic when there is none.
		static void SetCompiledGame(const GameInfo& game) { s_CompiledGame = game; }
		static const GameInfo& GetCompiledGame() { return s_CompiledGame; }

	private:
		ProjectConfig m_Config;
		std::filesystem::path m_ProjectDirectory;
		std::filesystem::path m_ProjectFilePath;
		bool m_ReadOnly = false;

		inline static Ref<Project> s_ActiveProject;
		inline static GameInfo s_CompiledGame;
	};
}
