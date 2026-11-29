#pragma once
#include "Hydro/Scene/Components/Components.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace Hydro
{
	struct UICanvasMetrics
	{
		float Scale = 1.0f;              // view pixels per canvas pixel
		glm::vec2 Size{ 0.0f, 0.0f };    // the canvas in canvas pixels: the rect its direct children resolve against
		glm::vec2 Offset{ 0.0f, 0.0f };  // view pixels from the view's bottom-left to the canvas's (negative: cropped)
	};

	struct UINineSliceCell
	{
		glm::vec2 DestinationMin{ 0.0f, 0.0f };   // canvas pixels, Y up
		glm::vec2 DestinationMax{ 0.0f, 0.0f };
		// Texture pixels, Y down. A mirrored cell has Min and Max swapped.
		glm::vec2 SourceMin{ 0.0f, 0.0f };
		glm::vec2 SourceMax{ 0.0f, 0.0f };
	};

	struct UILayoutItem
	{
		glm::vec2 Size{ 0.0f, 0.0f };
		glm::vec2 Min{ 0.0f, 0.0f };
		glm::vec2 Max{ 0.0f, 0.0f };
	};

	class UILayout
	{
	public:
		static UICanvasMetrics GetCanvasMetrics(const UICanvasComponent& canvas, const glm::vec2& viewSize);

		// Snapped to whole canvas pixels so pixel art never lands between pixels; never inside out.
		static void ResolveRect(const UIRectComponent& rect, const glm::vec2& parentMin, const glm::vec2& parentMax, glm::vec2& outMin,
			glm::vec2& outMax);

		// Destination: canvas pixels, Y up; source: texture pixels, Y down. Borders (l, b, r, t) draw 1:1 and shrink to fit.
		static uint32_t BuildNineSlice(const glm::vec2& destinationMin, const glm::vec2& destinationMax,
			const glm::vec2& sourcePosition, const glm::vec2& sourceSize, const glm::vec4& borders, bool flipX, bool flipY,
			UINineSliceCell (&cells)[9]);

		// With FitContent the group's rect first takes the stack's length, its pivot staying put.
		static void ArrangeGroup(const UILayoutGroupComponent& group, const glm::vec2& pivot, glm::vec2& groupMin, glm::vec2& groupMax,
			std::vector<UILayoutItem>& items);

		static bool IsNineSliced(const UIImageComponent& image)
		{
			return image.NineSlice.x > 0.0f || image.NineSlice.y > 0.0f || image.NineSlice.z > 0.0f || image.NineSlice.w > 0.0f;
		}
	};
}
