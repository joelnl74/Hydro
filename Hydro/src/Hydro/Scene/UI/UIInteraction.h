#pragma once
#include "Hydro/Core/UUID.h"
#include "Hydro/Scene/UI/UIEvent.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <unordered_set>
#include <vector>

namespace Hydro
{
	class Scene;
	struct SystemContext;

	enum class UIInteractionState : uint8_t { Normal = 0, Focused, Pressed, Disabled };
	// Hover moves the focus only in Pointer modality, so a resting mouse never takes the focus back from the keyboard.
	enum class UIInputModality : uint8_t { Keyboard = 0, Pointer };

	// Exists while the game runs. Scripts use the UI facade (UI.h).
	class UIInteraction
	{
	public:
		static constexpr float RepeatDelay = 0.35f;
		static constexpr float RepeatInterval = 0.1f;

		// Releasing over the pressed button sends Submit; releasing elsewhere aborts with no event.

		// Stage 0. Uses the layout of the last ResolveUILayout.
		void Update(Scene& scene, const SystemContext& context, std::vector<UIEvent>& events);

		// Anything without a UIButtonComponent is ignored with a warning.
		void Focus(Scene& scene, Entity button);
		void ClearFocus(Scene& scene);
		Entity GetFocused(Scene& scene) const;
		UIInteractionState GetState(Scene& scene, Entity button) const;
		UIInputModality GetModality() const { return m_Modality; }

		// `viewPosition`: view pixels, Y up. Only the capturing canvas's buttons while one is shown.
		Entity HitTest(Scene& scene, const glm::vec2& viewPosition) const;

	private:
		enum Action : uint32_t { ActionUp = 0, ActionDown, ActionLeft, ActionRight, ActionSubmit, ActionCancel, ActionCount };

		Entity FindNext(Scene& scene, Entity from, Action action) const;
		// Must have been visible at the last update too.
		Entity FindTopCapturingCanvas(Scene& scene) const;
		void SetFocus(Scene& scene, Entity button, std::vector<UIEvent>& events);
		// True while a press is held (keyboard Submit is ignored then).
		bool UpdatePointer(Scene& scene, std::vector<UIEvent>& events);

		UUID m_Focused = 0;
		UIInputModality m_Modality = UIInputModality::Keyboard;
		bool m_Down[ActionCount] = {};
		int32_t m_RepeatAction = -1;
		float m_RepeatTime = 0.0f;
		std::vector<UIEvent> m_Pending;            // from Focus / ClearFocus, sent at the next update
		glm::vec2 m_PointerPosition{ 0.0f, 0.0f };
		bool m_PointerKnown = false;
		bool m_PointerDown = false;
		UUID m_Pressed = 0;
		UUID m_Hovered = 0;
		std::unordered_set<uint64_t> m_ShownCanvases; // canvases (UUIDs) visible at the last update
	};
}
