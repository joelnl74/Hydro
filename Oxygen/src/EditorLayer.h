#pragma once
#include "Hydro.h"
#include "EditorContext.h"
#include "EditorLaunch.h"
#include "EditorMenuBar.h"
#include "EditorCommands/EditWatcher.h"
#include "Viewports/EditorViewport.h"
#include "Viewports/GameViewport.h"
#include "EditorWindows/HierarchyWindow.h"
#include "EditorWindows/StatsWindow.h"
#include "EditorWindows/ConsoleWindow.h"
#include "EditorWindows/InspectorWindow.h"
#include "EditorWindows/ProjectWindow.h"
#include "EditorWindows/RenderSettingsWindow.h"
#include "EditorWindows/ProjectSettingsWindow.h"
#include "EditorWindows/BuildWindow.h"
#include "EditorWindows/EditorSettingsWindow.h"
#include "EditorWindows/SpriteEditorWindow.h"
#include "EditorWindows/SpriteAnimationWindow.h"
#include "EditorWindows/ProjectHubWindow.h"
#include "EditorWindows/GameMismatchDialog.h"
#include "RecentProjects.h"

namespace Hydro
{
	class EditorLayer : public Layer
	{
	public:
		EditorLayer()
			: EditorLayer(EditorLaunchOptions{})
		{
		}
		explicit EditorLayer(const EditorLaunchOptions& launch)
			: m_Launch(launch, m_Context, m_GameViewport)
		{
		}
		virtual ~EditorLayer() {};

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnUpdate(float deltaTime) override;
		virtual void OnImGuiRender() override;
		virtual void OnEvent(Event& e) override;

	private:
		// Opening applies its render settings and opens its start scene.
		void NewProject(const std::string& name, const std::filesystem::path& location);
		bool OpenProject();
		// Another game's project asks first (GameMismatchDialog); unattended runs open it read-only.
		void OpenProject(const std::filesystem::path& path, bool readOnly = false);
		// Copies the live render settings into the project first.
		void SaveProject();
		void CloseProject();
		void RememberProject();
		// Without a last project the hub shows.
		void OpenStartupProject();

		void LoadEditorSettings();
		void SaveEditorSettings();
		void SaveSession();
		// Reload the file, but keep what is open now.
		void RevertEditorSettings();
		void UpdateAutosave(float deltaTime);

		// The menu, the session and the restore all use this one list.
		std::vector<EditorMenuBar::ViewWindow> GetViewWindows();
		void RestoreOpenWindows();
		// True when it changed.
		bool StoreOpenWindows();

		// These stop play mode first. New Scene copies the project's scene template when it has one.
		void NewScene();
		void NewEmptyScene();
		void OpenScene();
		void OpenScene(const std::filesystem::path& path);
		void SaveScene();
		void SaveSceneAs();
		void SetEditorScene(const Ref<Scene>& scene);

		// Play runs a copy of the editor scene, so playing never changes it.
		void PlayScene();
		void StopScene();
		// Called after the frame's update.
		void ProcessSceneTransition();
		// Keeps the selection across Play/Stop.
		void SelectSameEntity(Entity previous, Scene& scene);
		bool IsPlaying() const { return m_Context.Playing; }

		void OnAssetDropped(const std::filesystem::path& path);
		// Selected, as one undo step.
		Entity InstantiatePrefab(const std::filesystem::path& path);
		// The open scene, the session scene, the inspected asset and the sprite windows' files follow it.
		void OnPathRenamed(const std::filesystem::path& from, const std::filesystem::path& to);
		void OnPathDeleted(const std::filesystem::path& path);

		// Images open in the Sprite Editor, .hyanim files in the Animation window.
		void OpenAsset(const std::filesystem::path& path);
		// Called before the saving window reads the image again.
		void OnTextureReimported(const std::filesystem::path& imagePath);
		void OnAnimationSetSaved(const std::filesystem::path& path);

		void CreateDefaultCamera();

	private:
		EditorContext m_Context;
		EditorViewport m_EditorViewport{ m_Context };
		GameViewport m_GameViewport{ m_Context };
		EditorMenuBar m_MenuBar{ m_Context };
		EditWatcher m_EditWatcher;
		EditorLaunch m_Launch;
		// The scenes that run while playing (a copy of the editor scene at the bottom); empty in Edit
		SceneStack m_GameScenes;
		Scope<SceneRenderer> m_SceneRenderer;

		Hydro::Ref<HierarchyWindow> m_HierarchyWindow;
		Hydro::Ref<StatsWindow> m_StatsWindow;
		Hydro::Ref<ConsoleWindow> m_ConsoleWindow;
		Hydro::Ref<InspectorWindow> m_InspectorWindow;
		Hydro::Ref<ProjectWindow> m_ProjectWindow;
		Hydro::Ref<RenderSettingsWindow> m_RenderSettingsWindow;
		Hydro::Ref<ProjectSettingsWindow> m_ProjectSettingsWindow;
		Hydro::Ref<BuildWindow> m_BuildWindow;
		Hydro::Ref<EditorSettingsWindow> m_EditorSettingsWindow;
		Hydro::Ref<SpriteEditorWindow> m_SpriteEditorWindow;
		Hydro::Ref<SpriteAnimationWindow> m_SpriteAnimationWindow;
		Hydro::Ref<ProjectHubWindow> m_ProjectHub;
		Hydro::Ref<GameMismatchDialog> m_GameMismatch;
		RecentProjects m_RecentProjects;
		entt::entity m_LastSelectedEntity = entt::null;
		// Seconds since the last save
		float m_AutosaveTimer = 0.0f;
	};
}

