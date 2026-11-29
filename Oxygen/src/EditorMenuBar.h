#pragma once
#include "EditorContext.h"
#include "RecentProjects.h"

#include <functional>
#include <vector>

namespace Hydro
{
	// Opening, saving and playing are EditorLayer's: the menu reaches them through the callbacks.
	class EditorMenuBar
	{
	public:
		// The session remembers it by its name.
		struct ViewWindow
		{
			const char* Name;
			bool* Open;
		};

		std::function<void()> OnNewProject;
		std::function<void()> OnOpenProject;
		std::function<void(const std::filesystem::path&)> OnOpenRecentProject;
		std::function<void()> OnCloseProject;
		std::function<void()> OnProjectHub;
		std::function<void()> OnSaveProject;
		std::function<void()> OnBuild;
		std::function<void()> OnNewScene;
		std::function<void()> OnNewEmptyScene;
		std::function<void()> OnOpenScene;
		std::function<void()> OnSaveScene;
		std::function<void()> OnSaveSceneAs;
		std::function<void()> OnPlay;
		std::function<void()> OnStop;

		explicit EditorMenuBar(EditorContext& context);

		void SetRecentProjects(const RecentProjects* recent) { m_RecentProjects = recent; }

		// Inside a window with ImGuiWindowFlags_MenuBar.
		void Draw(const std::vector<ViewWindow>& viewWindows);
		// Edit mode only, not while typing.
		void UpdateKeys();

	private:
		void DrawFileMenu();
		void DrawEditMenu();
		void DrawCreateMenu();
		void DrawPlayControls();
		// A brush stroke in progress becomes a step first, so it is what is undone.
		void Undo();
		void Redo();
		void FollowSelection(const EditorCommand* command, bool afterEdit, UUID previous);
		void DrawSceneName();

	private:
		EditorContext& m_Context;
		const RecentProjects* m_RecentProjects = nullptr;
	};
}
