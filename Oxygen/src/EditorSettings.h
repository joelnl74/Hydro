#pragma once
#include "EditorWindows/EditorStyle.h"

#include <Hydro/Renderer/EditorCamera.h>

#include <filesystem>
#include <map>
#include <string>

namespace Hydro
{
	// Changes made while the game runs are thrown away on Stop: the windows take on this colour.
	struct PlayModeSettings
	{
		bool Tint = true;
		// ember
		ImVec4 TintColor = { 1.00f, 0.55f, 0.24f, 1.0f };
		// 0 = none, 1 = the tint colour itself
		float TintStrength = 0.12f;
		// Full screen also makes the editor's window cover the whole monitor, and leaves it when Play stops.
		bool FullscreenCoversMonitor = true;
		bool LeaveFullscreenOnStop = true;
	};

	// Used while Ctrl is held.
	struct GizmoSettings
	{
		// World units
		float TranslateSnap = 0.5f;
		// degrees
		float RotateSnap = 15.0f;
		float ScaleSnap = 0.1f;
	};

	struct ConsoleSettings
	{
		bool AutoScroll = true;
		bool ShowTimestamps = true;
		// "Hydro" / "APP"
		bool ShowSource = true;
	};

	struct EditorStartupSettings
	{
		bool ReopenLastProject = true;
		bool ReopenLastScene = true;
	};

	// Never while playing, only once the scene has a file.
	struct AutosaveSettings
	{
		bool Enabled = false;
		float IntervalMinutes = 5.0f;
	};

	// Written by the editor, not edited by hand.
	struct EditorSession
	{
		std::filesystem::path LastProject;
		// Absolute. Saved per project (EditorProjectState), not in the user's file.
		std::filesystem::path LastScene;
		// By menu name. A window that isn't listed keeps its own default.
		std::map<std::string, bool> OpenWindows;
	};

	// Per user, next to imgui.ini (not in the project).
	struct EditorSettings
	{
		EditorStyle Style = EditorStyle::FromTheme(EditorTheme::Hydro);
		// The atlas is built at startup, so a change applies after a restart.
		float FontSize = 17.0f;

		PlayModeSettings PlayMode;

		EditorCameraSettings Camera;
		bool CameraStartsIn2D = true;
		GizmoSettings Gizmo;
		// The Game view always shows it.
		// Depth of field, bloom and the vignette
		bool EditorViewPostProcessing = false;
		bool EditorViewFog = false;

		ConsoleSettings Console;
		EditorStartupSettings Startup;
		AutosaveSettings Autosave;

		EditorSession Session;
	};

	struct EditorProjectState
	{
		// Relative to the project folder
		std::filesystem::path LastScene;
	};

	// Missing keys keep their defaults.
	class EditorSettingsSerializer
	{
	public:
		// Version 2 added the themes and the accent colour; version 1 files keep their theme and font scale.
		static constexpr int Version = 2;

		static bool Save(const EditorSettings& settings, const std::filesystem::path& path);
		// False (settings unchanged) when the file is missing or unreadable.
		static bool Load(const std::filesystem::path& path, EditorSettings& settings);

		// Writes only the session, so unsaved Editor Settings edits aren't written.
		static bool SaveSession(const EditorSession& session, const std::filesystem::path& path);

		static bool SaveProjectState(const EditorProjectState& state, const std::filesystem::path& path);
		static bool LoadProjectState(const std::filesystem::path& path, EditorProjectState& state);

		// Safe before the log exists (CreateApplication): never logs.
		static bool ReadFontSize(const std::filesystem::path& path, float& fontSize);
	};
}
