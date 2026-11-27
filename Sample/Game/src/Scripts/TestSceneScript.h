#pragma once

#include "Hydro.h"

#include <string>

namespace Hydro
{
	// On one entity of every feature test scene: Esc goes back to the test bed menu. Pushed from the menu it pops back;
	// played on its own (nothing below it) it opens MenuScene instead.
	HY_SCRIPT()
	class TestSceneScript : public ScriptableEntity
	{
	public:
		HY_PROPERTY(Tooltip("The menu's scene file name, opened when this scene was started on its own"))
		std::string MenuScene = "TestBed";

	protected:
		void OnCreate() override
		{
			// A key still held from the menu doesn't count.
			m_EscapeDown = true;
			HY_INFO("{}: Esc goes back to the test bed menu", GetEntity().GetScene()->GetName());
		}

		void OnUpdate([[maybe_unused]] float deltaTime) override
		{
			const bool down = Input::IsKeyPressed(KeyCode::Escape);
			const bool pressed = down && m_EscapeDown == false;
			m_EscapeDown = down;
			if (pressed == false || UI::CapturesInput(*GetEntity().GetScene()))
			{
				return;
			}

			if (SceneTransition::GetDepth() > 0)
			{
				SceneTransition::Pop();
			}
			else if (MenuScene.empty() == false)
			{
				SceneTransition::Replace(MenuScene);
			}
		}

	private:
		bool m_EscapeDown = false;
	};
}
