#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "Hydro/Core/Base.h"
#include "Hydro/Scene/SceneTransition.h"

namespace Hydro
{
	class Scene;

	// The top one updates and draws. Owned by the host, which calls ProcessTransition after each frame's update.
	class SceneStack
	{
	public:
		// `scene` is already Init'ed; a pending SceneTransition request is forgotten.
		void Start(const Ref<Scene>& scene);
		void Stop();

		// Returns what was done: None when there was no request or it failed, leaving the scenes as they were.
		SceneTransition::Type ProcessTransition(const std::filesystem::path& scenesDirectory, uint32_t viewportWidth,
			uint32_t viewportHeight);

		// Null when the game isn't running.
		const Ref<Scene>& GetActiveScene() const { return m_Active; }
		bool IsRunning() const { return m_Active != nullptr; }
		// Scenes below the running one.
		uint32_t GetDepth() const { return (uint32_t)m_Suspended.size(); }
		// Bottom first, the running one last.
		std::vector<Ref<Scene>> GetScenes() const;

	private:
		// Null (with a warning) when the file can't be read.
		static Ref<Scene> LoadScene(const std::filesystem::path& scenesDirectory, const std::string& name);
		void DropScenes();

		Ref<Scene> m_Active;
		// The scene the run started in (Restart's default)
		std::string m_FirstScene;
		// Bottom first
		std::vector<Ref<Scene>> m_Suspended;
	};
}
