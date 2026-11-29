#pragma once

#include "Hydro/Scene/Scene.h"
#include "Hydro/Scene/Entity.h"
#include "Hydro/Scene/Components/Components.h"
#include "Hydro/Renderer/EditorCamera.h"
#include "Hydro/Renderer/RenderView.h"
#include "Hydro/Renderer/SceneSpriteRenderer.h"
#include "Hydro/Renderer/SceneUIRenderer.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/Texture2D.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace Hydro
{
	class Gizmos;

	class SceneRenderer
	{
	public:
		struct EditorOverlay
		{
			Entity Selected;                 // outlined when SelectionOutline is on
			bool SelectionOutline = true;
			bool Colliders = false;          // every collider: sensor yellow, static green, dynamic blue, kinematic cyan
			bool TerrainBrush = false;
			glm::vec3 TerrainBrushCentre{ 0.0f };
			float TerrainBrushRadius = 1.0f;
			glm::vec4 TerrainBrushColor{ 1.0f, 1.0f, 1.0f, 0.9f };
			std::vector<glm::vec3> TerrainPath;
			// Off keeps the Editor view sharp; exposure and tonemap always stay.
			bool PostProcessing = false;
			bool Fog = false;
			// Not owned.
			const Gizmos* ScriptGizmos = nullptr;
		};

		SceneRenderer(const Ref<Scene>& scene)
			: m_Scene(scene) {
		}

		void SetScene(const Ref<Scene>& scene) { m_Scene = scene; }
		const Ref<Scene>& GetScene() const { return m_Scene; }

		void RenderEditor(RenderView& view, const EditorCamera& camera, const EditorOverlay& overlay);
		// An overload, not a default argument: g++ can't default a nested type with member initialisers.
		void RenderEditor(RenderView& view, const EditorCamera& camera);
		// Keep Scene::OnViewportResize in step with the view's size. Without a primary camera: only the UI, returns false.
		bool RenderRuntime(RenderView& view);

		RenderFeatureSettings GetEffectiveRenderFeatures() const;

		// Its full 3D rotation.
		static glm::vec3 GetForwardDirection(const WorldTransformComponent& transform);

	private:
		// Only the drawn view moves; the camera entity is left as it is.
		static void SnapCameraToPixels(glm::mat4& cameraTransform, const SceneCamera& camera, uint32_t viewHeight);

		// Warns once per scene when the features don't draw meshes.
		void SubmitMeshes(RenderView& renderView);
		// Called inside SubmitMeshes' Renderer3D scene.
		void SubmitTerrains();
		// A point light's Height moves it up along the camera's up, like a point on an Upright sprite.
		void SubmitLights();
		void SubmitForwardLighting();
		void SubmitShadows();

	private:
		Ref<Scene> m_Scene;
		SceneCameraBasis m_Camera;
		bool m_Fog = true; // the scene's fog in this frame (off in the Editor view unless EditorOverlay::Fog)
		SceneSpriteRenderer m_Sprites;
		SceneUIRenderer m_UI;
		bool m_MeshWarningShown = false;
	};
}
