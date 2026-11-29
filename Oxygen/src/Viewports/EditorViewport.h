#pragma once
#include "EditorContext.h"

#include <Hydro/Core/Base.h>
#include <Hydro/Events/Event.h>
#include <Hydro/Renderer/EditorCamera.h>
#include <Hydro/Renderer/RenderView.h>
#include <Hydro/Renderer/SceneRenderer.h>
#include <Hydro/Scene/Scripting/Gizmos.h>

#include <imgui/imgui.h>

#include <cstdint>

namespace Hydro
{
	class EditorViewport
	{
	public:
		explicit EditorViewport(EditorContext& context);

		void Init();
		// While the GPU is idle (the application waits before detaching layers).
		void Shutdown();

		// The camera updates every frame so a drag never jumps, but only takes new input over the window.
		void OnUpdate(float deltaTime, SceneRenderer& renderer, bool covered);
		void OnImGuiRender();
		void OnEvent(Event& event);

		void FocusEntity(Entity entity);
		// Answers to earlier clicks are thrown away.
		void OnSceneChanged() { m_View->InvalidateEntityIDRequests(); }
		EditorCamera& GetCamera() { return m_Camera; }

	private:
		void DrawCameraMenu();
		void DrawCameraHint(const ImVec2& imageMin);
		void DrawScriptGizmoLabels(const ImVec2& imageMin, const ImVec2& imageSize);
		// Edit mode only. Holding Ctrl snaps to EditorSettings::Gizmo.
		void DrawTransformGizmo(const ImVec2& imageMin, const ImVec2& imageSize);
		void DrawGizmoMenu();
		// W move, E rotate, R scale, Q none, T local/world.
		void UpdateGizmoKeys();
		// The answer arrives a frame or two later.
		void UpdateClickSelection(const ImVec2& imageMin, const ImVec2& imageSize);
		// A pending capture is requested here.
		void Resize(uint32_t width, uint32_t height);

	private:
		enum class GizmoOperation : uint8_t { None, Translate, Rotate, Scale };

		EditorContext& m_Context;
		Scope<RenderView> m_View;
		EditorCamera m_Camera;
		bool m_Visible = false;
		bool m_Hovered = false;
		// This session only.
		bool m_ShowSelectionOutline = true;
		bool m_ShowColliders = false;
		bool m_ShowScriptGizmos = true;
		Gizmos m_ScriptGizmos;
		// F pressed last frame, so holding it focuses once
		bool m_FocusKeyDown = false;
		// This session only. None hides it.
		GizmoOperation m_GizmoOperation = GizmoOperation::Translate;
		// The entity's own axes instead of the world's (scaling always uses its own)
		bool m_GizmoLocal = false;
		// The mouse is over a handle or drags one: a click there doesn't select
		bool m_GizmoHovered = false;
		// a handle is being dragged: the camera takes no new drags
		bool m_GizmoUsing = false;
		// Painting a terrain: no click-to-select, no gizmo
		bool m_TerrainToolOwnsMouse = false;
		// A left press in the image, then a release without moving.
		bool m_ClickPending = false;
		ImVec2 m_ClickStart{ 0.0f, 0.0f };
	};
}
