#pragma once
#include "Hydro/Scene/Entity.h"

#include <string>

namespace Hydro
{
	class Scene;

	// Focus only works while the game runs.
	class UI
	{
	public:
		static void SetText(Entity entity, const std::string& text);
		// Hiding a canvas or an element drops the focus from a button inside it.
		static void SetVisible(Entity entity, bool visible);
		static bool IsVisible(Entity entity);
		static void SetInteractable(Entity button, bool interactable);

		// FocusExit / FocusEnter go out at the next UI update (stage 0).
		static void Focus(Entity button);
		static void ClearFocus(Scene& scene);
		static Entity GetFocused(Scene& scene);

		// True while a visible canvas has BlocksGameplayInput: gameplay scripts ignore the keyboard then.
		static bool CapturesInput(Scene& scene);

		// `nested` when that canvas is inside another.
		static Entity FindCanvas(Entity entity, bool& nested);
	};
}
