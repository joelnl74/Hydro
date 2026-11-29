#pragma once
#include <functional>

namespace Hydro
{
	class Scene;

	class RenderSettingsWindow
	{
	public:
		// `editorScene` is edited and saved; `activeScene` (the running copy) gets the same edits. Either may be null.
		void OnImguiRender(Scene* editorScene, Scene* activeScene);

		bool& IsOpen() { return m_Open; }

		std::function<void()> OnSaveProject;

	private:
		void DrawLook(Scene& editorScene, Scene* activeScene);

		bool m_Open = true;
	};
}
