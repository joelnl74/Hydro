#pragma once
#include <filesystem>
#include <functional>

namespace Hydro
{
	class ProjectSettingsWindow
	{
	public:
		// currentScenePath: empty if unsaved.
		void OnImguiRender(const std::filesystem::path& currentScenePath);

		bool& IsOpen() { return m_Open; }

		std::function<void()> OnSaveProject;

	private:
		bool m_Open = false;
	};
}
