#pragma once
#include "SceneEditCommand.h"

#include <Hydro/Scene/Scene.h>

#include <cstdint>
#include <string>

namespace Hydro
{
	struct EditorContext;

	// For edits no window records itself (inspector, gizmo, render settings): compared once the user stops interacting.
	class EditWatcher
	{
	public:
		// Once per frame, after every window drew. Off while playing.
		void Update(EditorContext& context);

		static std::string DescribeChange(const std::string& before, const std::string& after, const std::string& entityName);
		// "SpriteRendererComponent" -> "Sprite Renderer".
		static std::string GetComponentLabel(const std::string& key);

	private:
		void Resync(EditorContext& context);
		static bool HadInput();

	private:
		Ref<Scene> m_Scene;
		UUID m_Entity = UUID(0);
		std::string m_EntityComponents;
		std::string m_SceneSettings;
		uint64_t m_ChangeCount = 0;
		bool m_WasBusy = false;
		// A window may fill in values on its first draw.
		int m_SettleFrames = 0;
	};
}
