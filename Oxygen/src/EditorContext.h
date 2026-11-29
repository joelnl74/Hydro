#pragma once
#include "EditorCommands/EditorCommand.h"
#include "EditorCommands/SceneEditCommand.h"
#include "EditorSettings.h"
#include "EditorWindows/TerrainTool.h"

#include <Hydro/Core/Base.h>
#include <Hydro/Scene/Entity.h>
#include <Hydro/Scene/Scene.h>

#include <cstdint>
#include <filesystem>
#include <functional>

namespace Hydro
{
	// A request waits until its view is drawn.
	struct CaptureRequests
	{
		static constexpr uint32_t FixedWidth = 1280;
		static constexpr uint32_t FixedHeight = 720;

		bool Game = false;
		bool Editor = false;
		// Empty: a new file in the project's captures folder.
		std::filesystem::path GamePath;
		bool FixedSize = true;
		// F9 last frame, so holding it captures once
		bool KeyDown = false;
	};

	// EditorLayer owns it and does what changes the scenes; windows read it and edit through it.
	struct EditorContext
	{
		// What is edited and saved
		Ref<Scene> EditorScene;
		// The running scene while playing, else EditorScene
		Ref<Scene> ActiveScene;
		// Empty until the scene is saved or opened
		std::filesystem::path EditorScenePath;

		bool Playing = false;
		bool Paused = false;
		// Runtime frames still to run while paused (Step button)
		uint32_t StepFrames = 0;

		// In ActiveScene (the hierarchy drops it when it isn't in that scene any more).
		Entity Selection;
		// Shown by the inspector while no entity is selected.
		std::filesystem::path InspectedAsset;

		EditorSettings Settings;
		EditorCommandStack Commands;
		TerrainTool Terrain;
		CaptureRequests Captures;

		std::function<void(const std::filesystem::path&)> OnAssetDropped;

		// Makes the last ImGui item take those drops.
		void AcceptAssetDrop();

		// 0 when nothing (alive) is selected.
		UUID GetSelectedUUID();
		void Select(UUID id);

		// While playing nothing is recorded (the running copy isn't undone).
		SceneEditScope BeginSceneEdit(std::string name);
		void FinishSceneEdit(SceneEditScope& edit);
		// With its subtree, as one undo step.
		void DeleteEntity(Entity entity);
		Entity DuplicateEntity(Entity entity);
		// 1 delete, 2 duplicate, 0 neither (edit mode, not while typing).
		int GetEntityKey();
	};
}
