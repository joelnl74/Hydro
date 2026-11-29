#pragma once
#include <Hydro/Asset/Asset.h>
#include <Hydro/Renderer/EditorCamera.h>
#include <Hydro/Renderer/SceneRenderer.h>
#include <Hydro/Scene/Components/Components.h>
#include <Hydro/Scene/Entity.h>
#include <Hydro/Scene/Scene.h>
#include <Hydro/Terrain/Terrain.h>

#include "Terrain/TerrainBrushes.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace Hydro
{
	class EditorCommandStack;
	struct TerrainSnapshot;

	enum class TerrainBrush : uint8_t
	{
		Paint = 0, // raise one layer's weight; Shift lowers it
		Raise,     // corners under the brush up one level, once per stroke; Shift lowers
		Lower,     // corners down one level, once per stroke; Shift raises
		Flatten,   // corners to the level under the first click
		Wall,      // the wall layer (or Hidden) of the cells under the brush
		Ramp,      // drag from the low side to the high side: the cells' ramp direction; Shift clears
		Path       // click points, Enter paints a layer along the curve through them with wandering edges
	};

	// Each stroke is one undo step. The brush finds the ground by raycasting the terrain's triangles.
	class TerrainTool
	{
	public:
		TerrainTool();
		~TerrainTool();

		void DrawInspector(Entity entity, TerrainComponent& component, bool playing);

		// True while the tool owns the mouse, so the caller skips click-to-select and the gizmo.
		bool UpdateViewport(Entity selected, const EditorCamera& camera, const glm::vec2& imageMin, const glm::vec2& imageSize,
			bool hovered, bool playing, float deltaTime, EditorCommandStack& commands);
		// Pushes its undo step.
		void EndStroke(EditorCommandStack& commands);

		void FillOverlay(SceneRenderer::EditorOverlay& overlay) const;

		void SetCommands(EditorCommandStack* commands) { m_Commands = commands; }

		bool IsPainting() const { return m_Editing; }
		void SetPainting(bool editing) { m_Editing = editing; }

		// Those that changed since they were loaded or saved.
		static void SaveModifiedTerrains(Scene& scene);

	private:
		void BeginStroke(const Ref<Terrain>& terrain, AssetHandle handle);
		void ApplyPath(const Ref<Terrain>& terrain, AssetHandle handle, EditorCommandStack& commands);
		// In Assets/Terrains, named after the entity.
		void CreateTerrainAsset(Entity entity, TerrainComponent& component);

		void DrawBrush(const Ref<Terrain>& terrain);
		// One TerrainSettingsCommand per interaction.
		void RecordSettingsEdit(AssetHandle terrain, const TerrainSettings& before, const TerrainSettings& now);

	private:
		bool m_Editing = false;
		TerrainBrush m_Brush = TerrainBrush::Paint;
		TerrainBrushSettings m_BrushSettings;
		EditorCommandStack* m_Commands = nullptr;
		bool m_SettingsEditing = false;
		AssetHandle m_SettingsTerrain = 0;
		TerrainSettings m_SettingsBefore;
		glm::vec2 m_NewTerrainSize{ 32.0f, 32.0f }; // metres, for Create Terrain

		bool m_HasHit = false;
		glm::vec3 m_HitWorld{ 0.0f };
		glm::vec3 m_Origin{ 0.0f }; // the selected terrain entity's position
		bool m_Shift = false;       // Shift held: the circle shows it

		std::vector<glm::vec3> m_PathPoints;
		AssetHandle m_PathTerrain = 0;

		bool m_Stroking = false;
		AssetHandle m_StrokeTerrain = 0;
		TerrainBrush m_StrokeBrush = TerrainBrush::Paint;
		Scope<TerrainSnapshot> m_StrokeBefore;
		std::vector<float> m_StrokeWeights;  // Paint: the weights as the stroke builds them (bytes would lose small dabs)
		std::vector<uint8_t> m_StrokeTouched; // Raise / Lower: corners already moved this stroke
		int8_t m_FlattenLevel = 0;
		glm::vec2 m_StrokeStart{ 0.0f };
	};
}
