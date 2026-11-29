#pragma once
#include "Hydro/Core/UUID.h"
#include "Components/Components.h"
#include "UI/UILayout.h"

#include <entt.hpp>
#include <glm/glm.hpp>

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Hydro
{
	class Scene;
	class SceneGraph;
	class SceneTransforms;

	class SceneUILayout
	{
	public:
		// Signals give every UIRectComponent its UIResolvedRectComponent, so a pass only writes values.
		SceneUILayout(Scene& scene, SceneGraph& graph, SceneTransforms& transforms);

		void Resolve();
		// False for a canvas the last pass didn't place (hidden, nested, off screen or without a camera).
		bool GetCanvasMetrics(UUID canvas, UICanvasMetrics& metrics) const;

	private:
		void ArrangeChildren(size_t index, const UIRectComponent& rect, const UILayoutGroupComponent& group, glm::vec2& min,
			glm::vec2& max);
		void ScrollView(size_t index);
		// False when the canvas isn't shown (a World canvas behind the camera).
		bool PlaceCanvas(size_t index, const UICanvasComponent& canvas, const glm::vec2& viewSize, UICanvasMetrics& metrics);

	private:
		struct Entry
		{
			glm::vec2 Min{ 0.0f, 0.0f };
			glm::vec2 Max{ 0.0f, 0.0f };
			bool Visible = false;
			// Below a canvas (even an ignored, nested one)
			bool InCanvas = false;
			// The canvas its UI children are drawn on (0 = none)
			UUID Canvas = 0;
		};
		struct DrivenRect
		{
			glm::vec2 Min{ 0.0f, 0.0f };
			glm::vec2 Max{ 0.0f, 0.0f };
			bool Driven = false;
		};

		Scene& m_Scene;
		SceneGraph& m_Graph;
		SceneTransforms& m_Transforms;
		// Kept between passes so a pass allocates nothing once warm.
		std::vector<Entry> m_Entries;
		std::vector<DrivenRect> m_Driven;
		std::vector<size_t> m_ChildIndices;
		std::vector<UILayoutItem> m_Items;
		std::vector<size_t> m_ItemIndices;
		std::unordered_map<uint64_t, UICanvasMetrics> m_CanvasMetrics;
		glm::mat4 m_WorldToView{ 1.0f };
		// 0 not worked out this pass, 1 ready, -1 no camera
		int m_WorldToViewState = 0;
		// Already warned about, so the log isn't flooded.
		std::unordered_set<entt::entity> m_NestedCanvasWarned;
	};
}
