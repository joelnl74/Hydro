#pragma once
#include "Hydro/Scene/Entity.h"

#include <cstdint>
#include <string>

namespace Hydro
{
	enum class UIEventType : uint8_t
	{
		// Enter / Space / Z on the focused button, or on a capturing canvas with nothing focused
		Submit = 0,
		// Esc / Backspace / X: the focused button, else the topmost capturing canvas
		Cancel,
		// The target got the focus
		FocusEnter,
		// The target lost it
		FocusExit
	};

	// Delivered to the scripts on Target first, then on each ancestor, until one returns true.
	struct UIEvent
	{
		UIEventType Type = UIEventType::Submit;
		// The button, or the canvas when nothing is focused
		Entity Target;
		// Submit on a button: its UIButtonComponent::Event ("UseItem", "Attack"); else empty
		std::string Name;
	};
}
