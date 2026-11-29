#pragma once

#include "Hydro/Scene/Components/Components.h"
#include "Hydro/Scene/Entity.h"
#include "Hydro/Scene/UI/UILayout.h"
#include "Hydro/Renderer/TextLayout.h"

#include <entt.hpp>
#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace Hydro
{
	class Scene;

	// Screen space, after the tonemap, in whole view pixels. Runtime only.
	class SceneUIRenderer
	{
	public:
		void Submit(Scene& scene);

	private:
		static void SubmitImage(const UIImageComponent& image, const glm::vec2& min, const glm::vec2& max, const UICanvasMetrics& metrics,
			const glm::vec4& tint, const glm::vec2& clipMin, const glm::vec2& clipMax);
		// Nothing without a font.
		void SubmitText(const UITextComponent& text, const glm::vec2& min, const glm::vec2& max, const UICanvasMetrics& metrics,
			const glm::vec4& tint, const glm::vec2& clipMin, const glm::vec2& clipMax);

		struct CanvasItem
		{
			int32_t SortOrder = 0;
			uint32_t Index = 0;
			entt::entity Entity = entt::null;
		};
		// A stack of the buttons above the element being drawn: their tint and whether the nearest is focused.
		struct ButtonFrame
		{
			uint32_t Depth = 0;
			glm::vec4 Tint{ 1.0f };
			bool Focused = false;
		};

		std::vector<CanvasItem> m_Canvases;
		// The canvas being drawn and its descendants, reused
		std::vector<Entity> m_Subtree;
		// reused
		std::vector<ButtonFrame> m_Buttons;
		// SubmitText's, reused
		TextLayoutResult m_TextLayout;
	};
}
